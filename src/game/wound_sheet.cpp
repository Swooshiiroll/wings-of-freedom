#include "game/wound_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/mixer.hpp"
#include "core/sound_sheet.hpp"
#include "core/tuning.hpp"
#include "core/wound_flight.hpp"
#include "core/wound_listen.hpp"
#include "game/sheet_engines.hpp"
#include "game/sheet_files.hpp"
#include "game/sheet_flight.hpp"

namespace wof::game {
namespace {

constexpr int kTimings = 3;
// The guards.
constexpr double kMostDb = -0.1;
constexpr double kMaxStep = 0.90;
constexpr double kMostPercent = 1.0; // of a core: the hearing and the ringing

// What the scenes play from, beside the bombs' kit: the engines, the hits and the ringing.
struct Tables {
    Kit kit;
    Engines engines;
    HitTables hits;
    std::optional<Recipe> ringing;
};

// The little flight heard as main.cpp hears the game, tick by tick, every planner of it.
class Scene {
  public:
    Scene(const Tables& t, const SoundParams& p, WoundScene scene, HearMode mode,
          bool wounds = true)
        : t_(t), p_(p), mode_(mode), wounds_on_(wounds), flight_(t.kit.rules, scene),
          mixer_(48, 8) {}

    [[nodiscard]] bool over() const noexcept { return flight_.seconds() >= flight_.length_s(p_); }
    void tick() {
        flight_.tick();
        const World& w = flight_.world();
        const Rules& rules = flight_.rules();
        const GunClocks clocks = GunClocks::world(flight_.clock());
        const Listener l = flight_.listener(mode_);
        const LookParams look;
        hits_.collect(w, rules, 0, 0, clocks);
        blasts_.collect(
            w, flight_.before(), clocks,
            {0, rules.weapon.blast_radius_u, look.wreck_steep_deg, look.wreck_shallow_deg, {}});
        const int room = 48 - mixer_.active();
        const WoundHearing now =
            wounds_on_ ? wounds_.plan(w.bodies, l, p_, clocks) : WoundHearing{};
        mixer_.set_hearing(now.ears);
        ring(now.ringing);
        const SoundParams p = wounds_on_ ? wounds_.heard_with(p_, mode_) : p_;
        engine_out_.clear();
        engine_.plan(w.bodies, rules, l, t_.engines.recipes, p, engine_out_,
                     RevsClocks::world(flight_.clock()), RevsParams{}, room);
        for (const EngineAction& a : engine_out_) {
            run(a);
        }
        gun_out_.clear();
        const GunScene scene{w.bodies, w.bodies, w.rounds};
        guns_.plan(w.bodies, rules, l, p, clocks, true, gun_out_);
        others_.plan(scene, rules, l, p, clocks, true, room, false, gun_out_);
        for (const GunVoiceAction& a : gun_out_) {
            run(a);
        }
        hit_out_.clear();
        hits_.plan(w.bodies, l, p, clocks, true, room, false, hit_out_);
        for (const HitStreamAction& a : hit_out_) {
            run(a);
        }
        blast_out_.clear();
        blasts_.plan(w.bodies, w.bombs, clocks, l, p,
                     {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u},
                     true, room, false, blast_out_);
        for (const BlastAction& a : blast_out_) {
            run(a);
        }
        most_voices_ = std::max(most_voices_, mixer_.active());
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        mixer_.play_out(stereo.data(), kTick);
        took_ += SDL_GetPerformanceCounter() - t0;
        cut_ = std::max(cut_, mixer_.engines_cut());
        for (std::size_t i = 0; i < stereo.size(); i += 2) {
            most_ = std::max({most_, std::abs(static_cast<int>(stereo[i])),
                              std::abs(static_cast<int>(stereo[i + 1]))});
            // (mono: the two sides together, as loud as a sound in the middle is on each)
            out_.push_back(static_cast<std::int16_t>((stereo[i] + stereo[i + 1]) / 2));
        }
    }
    [[nodiscard]] Samples all() {
        while (!over()) {
            tick();
        }
        return std::move(out_);
    }
    [[nodiscard]] int most() const noexcept { return most_; }
    [[nodiscard]] std::int64_t cut() const noexcept { return cut_; }
    [[nodiscard]] int voices() const noexcept { return most_voices_; }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return mixer_.limiter(); }
    // A share of a core so far, the mixing alone.
    [[nodiscard]] double percent() const noexcept {
        return 100.0 * static_cast<double>(took_) /
               static_cast<double>(SDL_GetPerformanceFrequency()) / flight_.seconds();
    }

  private:
    void ring(float gain) {
        VoiceParams heard;
        heard.gain = gain;
        if (gain <= 0.0f) {
            mixer_.stop(ringing_);
            ringing_ = VoiceId{};
        } else if (ringing_.valid()) {
            mixer_.set(ringing_, heard);
        } else if (t_.ringing) {
            PlayOptions how;
            how.kind = SoundKind::WindCues;
            how.ears = true;
            ringing_ = mixer_.play_continuous(*t_.ringing, heard, how);
        }
    }
    void run(const EngineAction& a) {
        VoiceId& v = engine_voice_[static_cast<std::size_t>(a.slot)];
        if (a.kind == EngineAction::Kind::Set) {
            mixer_.set(v, a.params);
            return;
        }
        mixer_.stop(v);
        v = VoiceId{};
        const auto family = static_cast<std::size_t>(a.family);
        if (a.kind == EngineAction::Kind::Stop) {
            return;
        }
        PlayOptions how;
        how.seed = a.seed;
        how.keep = a.keep;
        how.kind = SoundKind::Engines;
        if (a.model && t_.engines.specs[family]) {
            v = mixer_.play_engine(build_engine(*t_.engines.specs[family], a.row), a.row, a.engines,
                                   a.seeds, a.params, how);
        } else if (!a.model && a.recipe >= 0) {
            v = mixer_.play_continuous(
                *t_.engines.recipes.recipe[static_cast<std::size_t>(a.recipe)], a.params, how);
        }
    }
    void run(const GunVoiceAction& a) {
        VoiceId& v = gun_voice_[static_cast<std::size_t>(a.voice)];
        switch (a.kind) {
        case GunVoiceAction::Kind::Start: {
            std::array<GunSlotPlay, kMaxGunSlots> slots = a.slots;
            for (int s = 0; s < a.fit.count; ++s) {
                const auto i = static_cast<std::size_t>(s);
                const int at =
                    find_gun_table(t_.kit.guns.keys, a.fit.slot[i].type, a.fit.slot[i].rpm);
                slots[i].tables =
                    at >= 0 ? &t_.kit.guns.tables[static_cast<std::size_t>(at)] : nullptr;
            }
            PlayOptions how;
            how.keep = a.keep;
            how.kind = SoundKind::Guns;
            v = mixer_.play_guns(slots, a.fit.count, a.seeds, a.gun, a.params, how);
            break;
        }
        case GunVoiceAction::Kind::Fire:
            mixer_.fire(v, a.rounds);
            break;
        case GunVoiceAction::Kind::Set:
            mixer_.set(v, a.params);
            break;
        case GunVoiceAction::Kind::Stop:
            mixer_.stop(v);
            break;
        }
    }
    void run(const HitStreamAction& a) {
        VoiceId& v = hit_voice_[static_cast<std::size_t>(a.stream)];
        switch (a.kind) {
        case HitStreamAction::Kind::Start: {
            PlayOptions how;
            how.keep = a.keep;
            how.kind = SoundKind::Guns;
            v = mixer_.play_hits(&t_.hits, a.gun, a.under, a.wide, a.params, how);
            break;
        }
        case HitStreamAction::Kind::Hits:
            for (int k = 0; k < a.count; ++k) {
                mixer_.hit(v, a.shots[static_cast<std::size_t>(k)]);
            }
            break;
        case HitStreamAction::Kind::Set:
            mixer_.set(v, a.params);
            break;
        case HitStreamAction::Kind::Stop:
            mixer_.stop(v);
            break;
        }
    }
    void run(const BlastAction& a) {
        VoiceId& v = blast_voice_[static_cast<std::size_t>(a.slot)];
        PlayOptions how;
        how.kind = SoundKind::Explosions;
        how.level = a.level;
        how.full = a.full;
        how.length = a.length;
        if (a.kind == BlastAction::Kind::Set) {
            mixer_.set(v, a.params);
        } else if (a.kind == BlastAction::Kind::Stop) {
            mixer_.stop(v);
        } else if (a.kind == BlastAction::Kind::Blast) {
            if (const BlastTables::Sound* s = t_.kit.blasts.find(a.size, a.variant)) {
                v = mixer_.play(t_.kit.blasts.at(*s), s->length, a.params, how);
            }
        } else if (a.kind == BlastAction::Kind::Crash) {
            how.keep = a.slot == kOwnCrashSlot;
            how.rings = how.keep;
            v = mixer_.play_crash(&t_.kit.crashes, a.plan, a.params, how);
        }
    }

    const Tables& t_;
    SoundParams p_;
    HearMode mode_;
    bool wounds_on_;
    WoundFlight flight_;
    Mixer mixer_;
    WoundListen wounds_;
    EngineListen engine_;
    GunListen guns_;
    OtherGuns others_;
    HitListen hits_;
    BlastListen blasts_;
    std::vector<EngineAction> engine_out_;
    std::vector<GunVoiceAction> gun_out_;
    std::vector<HitStreamAction> hit_out_;
    std::vector<BlastAction> blast_out_;
    VoiceId ringing_;
    std::array<VoiceId, kEngineSlots> engine_voice_{};
    std::array<VoiceId, kGunVoicesHeard> gun_voice_{};
    std::array<VoiceId, kHitStreams> hit_voice_{};
    std::array<VoiceId, kBlastSlots> blast_voice_{};
    Samples out_;
    int most_ = 0;
    int most_voices_ = 0;
    std::int64_t cut_ = 0;
    std::uint64_t took_ = 0;
};

// The ends of a render faded over 20 ms: it starts and stops with an engine running.
void fade_ends(Samples& s) {
    const std::size_t n = std::min(s.size() / 2, samples_at(0.02));
    for (std::size_t i = 0; i < n; ++i) {
        const double share = static_cast<double>(i) / static_cast<double>(n);
        s[i] = static_cast<std::int16_t>(s[i] * share);
        std::int16_t& last = s[s.size() - 1 - i];
        last = static_cast<std::int16_t>(last * share);
    }
}

// The ringing by itself, as `wound`'s shock fades it.
Samples ringing_alone(const Tables& t, const SoundParams& p, HearMode mode, int wound) {
    WoundListen listen;
    Mixer mixer(4, 1);
    WoundFlight f(t.kit.rules, wound == 1 ? WoundScene::First : WoundScene::Second);
    VoiceId v;
    Samples out;
    while (f.seconds() < WoundFlight::kWoundAt + p.wound_second_s + 0.5f) {
        f.tick();
        VoiceParams heard;
        heard.gain =
            listen.plan(f.world().bodies, f.listener(mode), p, GunClocks::world(f.clock())).ringing;
        if (heard.gain > 0.0f && !v.valid() && t.ringing) {
            PlayOptions how;
            how.ears = true;
            v = mixer.play_continuous(*t.ringing, heard, how);
        } else if (heard.gain > 0.0f) {
            mixer.set(v, heard);
        } else {
            mixer.stop(v);
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        mixer.mix(stereo.data(), kTick);
        for (std::size_t i = 0; i < stereo.size() && f.seconds() > WoundFlight::kWoundAt - 0.3f;
             i += 2) {
            out.push_back(stereo[i]);
        }
    }
    return out;
}

// The hearing's own cost, on a mix of four engines: with it less without, a share of a core.
double hearing_percent(const Tables& t) {
    double best[2] = {1e30, 1e30};
    for (int run = 0; run < 2 * kTimings; ++run) {
        Mixer mixer(48, 8);
        VoiceParams v;
        v.gain = 0.3f;
        for (int k = 0; k < 4; ++k) {
            (void)mixer.play_continuous(t.engines.kept[0], v);
        }
        if (run % 2 == 1) {
            mixer.set_hearing({500.0f, 0.4f});
            PlayOptions how;
            how.ears = true;
            if (t.ringing) {
                (void)mixer.play_continuous(*t.ringing, v, how);
            }
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int k = 0; k < 4 * kSecond; ++k) {
            if (run % 2 == 1) { // clearing, a step a tick, as in the game
                mixer.set_hearing({500.0f + 20.0f * static_cast<float>(k), 0.4f});
            }
            mixer.play_out(stereo.data(), kTick);
        }
        double& b = best[run % 2];
        b = std::min(b, 100.0 * static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                            static_cast<double>(SDL_GetPerformanceFrequency()) / 4.0);
    }
    return best[1] - best[0];
}

} // namespace

int save_wound_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    Tables t{make_kit(base, p),
             {},
             build_hit_tables(gun_params_of(p).level_spread),
             loop_of(base, "wound-ringing")};
    load_engines(base, t.engines);
    if (!t.ringing) {
        numbers += "\nwound-*  NOT RENDERED: wound-ringing is missing or bad\n";
        return 1;
    }
    numbers += "\nwounds (#410 step 5), as the game hears them, by the final mix\n";
    double step = 0.0;
    int most = 0;
    std::int64_t cut = 0;
    int busiest = 0;
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, Samples samples, const std::string& more = {}) {
        fade_ends(samples);
        step = std::max(step, biggest_step(samples));
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };
    std::string turned;
    const auto play = [&](WoundScene scene, HearMode mode, bool wounds = true) {
        Scene s(t, p, scene, mode, wounds);
        Samples out = s.all();
        most = std::max(most, s.most());
        cut += s.cut();
        busiest = std::max(busiest, s.voices());
        turned = "  turned down by " +
                 fixed(std::abs(20.0 * std::log10(s.limiter().lowest_q24() / 16'777'216.0)), 1) +
                 " dB at most, " + std::to_string(s.voices()) + " voices at most";
        return out;
    };
    const auto word = [](HearMode m) { return "  (" + mode_word(m) + ")"; };
    std::array<double, 2> drop{}; // dB: how far the first shock brings the scene down,
    std::array<double, 2> left{}; // and what's left of that a second after it has cleared
    for (const HearMode mode : kModes) {
        const auto m = static_cast<std::size_t>(mode == HearMode::Simulation ? 1 : 0);
        const std::string at = mode_word(mode) + ": ";
        const Samples first = play(WoundScene::First, mode);
        const Samples clear = play(WoundScene::First, mode, false); // the same, never wounded
        const auto under = [&](double from, double to) {
            return rms_db(clear, samples_at(from), samples_at(to)) -
                   rms_db(first, samples_at(from), samples_at(to));
        };
        drop[m] = under(2.1, 2.6);
        left[m] = under(7.0, 7.9);
        keep("wound-first" + suffix(mode), "YOUR FIRST WOUND" + word(mode),
             at +
                 "your engine and guns, a Bf 109E past you firing every 6 s; the wound at 2 s, "
                 "clearing over " +
                 fixed(p.wound_first_s, 0) + " s",
             first);
        keep("wound-second" + suffix(mode), "YOUR SECOND WOUND" + word(mode),
             at + "the same, wounded once already; the second at 2 s, clearing over " +
                 fixed(p.wound_second_s, 0) + " s",
             play(WoundScene::Second, mode));
        keep("wound-on-you" + suffix(mode), "WOUNDED UNDER FIRE" + word(mode),
             at + "the first wound at 2 s, hits landing on you from 1 s to the end",
             play(WoundScene::OnYou, mode));
        Samples dull;
        for (const WoundScene s :
             {WoundScene::Unhurt, WoundScene::AfterOne, WoundScene::AfterTwo}) {
            Samples part = play(s, mode);
            fade_ends(part);
            dull.insert(dull.end(), part.begin(), part.end());
        }
        keep("wound-dull" + suffix(mode), "WHAT STAYS: UNHURT, ONE WOUND, TWO" + word(mode),
             at + "the same 6 s three times: unhurt, after one wound, after two", dull);
        keep("wound-busy" + suffix(mode), "WOUNDED IN THE THICK OF IT" + word(mode),
             at + "eight planes firing round you, hits on you and bombs bursting; the wound at 2 s",
             play(WoundScene::Busy, mode), turned);
    }
    keep("wound-fatal", "YOUR LAST WOUND  (ARCADE, THEN THE CAMERA)",
         "wounded twice already; the third at 2 s, and your plane howls down into the ground",
         play(WoundScene::Fatal, HearMode::Arcade), turned);
    Samples ring;
    for (const HearMode mode : kModes) {
        for (const int wound : {1, 2}) {
            const Samples s = ringing_alone(t, p, mode, wound);
            ring.insert(ring.end(), s.begin(), s.end());
        }
    }
    keep("wound-ringing-fading", "THE RINGING ALONE, AS IT FADES",
         "a first wound's and a second's in ARCADE, then both in SIMULATION, where it's louder as "
         "everything is",
         ring);

    // ---- Measures ----
    const double most_db = 20.0 * std::log10(std::max(1, most) / 32768.0);
    // Unhurt, the scene with the wounds' planner and without it: the same samples.
    bool same = true;
    for (const HearMode mode : kModes) {
        same = same && play(WoundScene::Unhurt, mode) == play(WoundScene::Unhurt, mode, false);
    }
    const double cost = hearing_percent(t);
    numbers += "  the first shock brings the scene down " + fixed(drop[0], 1) +
               " dB in ARCADE and " + fixed(drop[1], 1) +
               " dB in SIMULATION; a second after it has cleared " + fixed(left[0], 1) + " and " +
               fixed(left[1], 1) + " dB of that are left\n" +
               "  the hearing and the ringing cost " + fixed(cost, 2) + "% of a core; " +
               std::to_string(busiest) +
               " voices at most, the ringing one of them, in a place of its "
               "own\n";
    const auto guard = [&](const std::string& what, bool held) {
        numbers += "  " + std::string(held ? "ok    " : "FAIL  ") + what + "\n";
        if (!held) {
            SDL_Log("sound sheet: the wounds' guard failed: %s", what.c_str());
            result = 1;
        }
    };
    guard("nothing passes full scale: " + fixed(most_db, 1) + " dBFS at most", most_db <= kMostDb);
    guard("no sample is cut flat inside an engine: " + std::to_string(cut), cut == 0);
    guard("no click: the biggest step " + fixed(100.0 * step, 0) + "% of a peak", step <= kMaxStep);
    guard("unhurt, sample for sample as with no wounds at all", same);
    guard("the shock is a murmur, and clears",
          drop[0] > 8.0 && drop[1] > 8.0 && left[0] < 1.5 && left[1] < 1.5);
    guard("under " + fixed(kMostPercent, 1) + "% of a core: " + fixed(cost, 2) + "%",
          cost <= kMostPercent);
    return result;
}

} // namespace wof::game
