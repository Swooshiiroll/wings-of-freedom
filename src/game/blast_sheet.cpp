#include "game/blast_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/blast_model.hpp"
#include "core/bomb_flight.hpp"
#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_spec.hpp"
#include "core/gun_voice.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"
#include "core/weapons.hpp"
#include "core/world.hpp"
#include "game/asset_path.hpp"
#include "game/audio.hpp"
#include "game/sheet_files.hpp"

namespace wof::game {
namespace {

using Samples = std::vector<std::int16_t>;

constexpr int kRate = kSampleRate;
constexpr int kTick = kGunTickSamples;
constexpr int kSecond = kTicksPerSecond;
constexpr float kFeetPerU = BombFlight::kFeetPerU;
constexpr float kNearU = 1000.0f / kFeetPerU;
constexpr float kFarU = 5000.0f / kFeetPerU;
constexpr float kCruise = BombFlight::kCruise;
constexpr int kTimings = 3; // each cost timed this often, the fastest kept
// The guards: a blast may step this much between two samples, as a share of its peak, and this much
// from 0.2 s on; and over 6 kHz it's this far under the whole (the hits' limits, #408 decided 47).
constexpr double kMaxStep = 0.90;
constexpr double kMaxLateStep = 0.35;
constexpr std::size_t kLateSamples = kBlastRate / 5;
constexpr double kMostTopDb = -12.0;
constexpr double kMaxHeldDb = 8.0;  // a line over those round it, through the tail
constexpr double kMaxStartDb = 1.5; // a 500 lb bomb 1,000 ft below against your guns
constexpr double kMaxPercent = 1.0; // of a core, everything new here at its busiest

std::string mode_word(HearMode m) {
    return m == HearMode::Simulation ? "SIMULATION" : "ARCADE";
}
std::string suffix(HearMode m) {
    return m == HearMode::Simulation ? "-sim" : "";
}
constexpr std::array<HearMode, 2> kModes{HearMode::Arcade, HearMode::Simulation};

std::size_t samples_at(double seconds) noexcept {
    return static_cast<std::size_t>(seconds * kRate);
}

// What every render plays from: the blasts, the rush, a Hurricane I's Brownings and its engine.
struct Kit {
    BlastTables blasts;
    Samples rush; // empty: its recipe is missing, bad or a loop
    GunTableSet guns;
    std::optional<EngineSpec> engine;
    Rules rules;
};

Kit make_kit(const std::string& base, const SoundParams& p) {
    Kit kit;
    const GunSoundParams gun = gun_params_of(p);
    kit.blasts = build_blast_tables(gun.level_spread);
    if (const auto text = read_text(asset_file(base, "sound", "bomb-rush.txt"))) {
        const RecipeParse parse = parse_recipe(*text);
        if (parse.ok() && !parse.recipe.loop) {
            kit.rush = render(parse.recipe);
        }
    }
    const std::array<GunSpecEntry, kGunTypes> specs = read_gun_specs(base, false);
    std::array<const GunSoundSpec*, kGunTypes> good{};
    for (std::size_t t = 0; t < specs.size(); ++t) {
        good[t] = specs[t].ok() ? &specs[t].parse.spec : nullptr;
    }
    kit.guns = build_gun_table_set(good, gun_table_keys(), gun);
    const EngineSpecSource source = [&base](std::string_view family) {
        return read_text(asset_file(base, "sound/engines", std::string(family) + ".txt"));
    };
    const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
    if (const auto text = source(family_id(e.family))) {
        const EngineSpecParse parse = parse_engine_spec(*text, source);
        if (parse.ok()) {
            kit.engine = parse.spec;
        }
    }
    return kit;
}

// How a flight's mix is kept: each voice hard left, or placed as in flight (its left side); and
// through the final limiter, as the device plays it, or cut flat at full scale without it.
struct Take {
    bool placed = false;
    bool limited = false;
};

// A flight as main.cpp has it: each tick BlastListen takes its blasts and plans the voices, played
// here on the game's mixer.
class Flight {
  public:
    Flight(const Kit& kit, const SoundParams& p, HearMode mode, float height_u, float speed,
           Take take = {})
        : kit_(kit), p_(p), mode_(mode), take_(take), mixer_(48, 8), flight_(height_u, speed) {}

    [[nodiscard]] BombFlight& bombs() noexcept { return flight_; }

    // Your engine at full throttle.
    void engine() {
        if (!kit_.engine) {
            return;
        }
        const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
        const EngineRow row = engine_row(e);
        VoiceParams v;
        v.gain = own_engine_gain(mode_, p_);
        v.muffle_hz = own_engine_muffle(mode_, cockpit_of(PlaneId::Hurricane1), p_).hz;
        v.model[0] = {e.rpm * kUnity, kUnity, 0, 150, true, highcut_q16(p_.engine_highcut)};
        const char* id = family_id(e.family);
        (void)mixer_.play_engine(build_engine(*kit_.engine, row), row, 1,
                                 {engine_seed(id, 0, 0), engine_seed(id, 1, 0)}, placed(v));
    }

    // Your eight Brownings, firing on each tick that says so.
    void guns() {
        fit_ = gun_fit_of(plane_type(PlaneId::Hurricane1));
        std::array<GunSlotPlay, kMaxGunSlots> slots = own_slots(fit_, mode_, p_);
        std::array<std::uint32_t, kMaxGunSlots> seeds{};
        for (int s = 0; s < fit_.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const int at = find_gun_table(kit_.guns.keys, fit_.slot[i].type, fit_.slot[i].rpm);
            slots[i].tables = at >= 0 ? &kit_.guns.tables[static_cast<std::size_t>(at)] : nullptr;
            seeds[i] = gun_seed(0, s);
        }
        guns_ = mixer_.play_guns(slots, fit_.count, seeds, gun_params_of(p_),
                                 placed(own_guns_heard(mode_, Cockpit::Closed, p_)));
    }

    void tick(bool fire = false) {
        flight_.tick(kit_.rules);
        const float radius = kit_.rules.weapon.blast_radius_u;
        listen_.collect(flight_.world(), flight_.clocks(), radius);
        actions_.clear();
        listen_.plan(flight_.world().bodies, flight_.world().bombs, flight_.listener(mode_), p_,
                     {kit_.rules.flight.gravity, kit_.rules.scale.u_per_mph, radius}, true, 40,
                     false, actions_);
        for (const BlastAction& a : actions_) {
            run(a);
        }
        held_ = fire ? held_ + 1 : 0;
        if (fire) {
            std::array<int, kMaxGunSlots> rounds{};
            for (int s = 0; s < fit_.count; ++s) {
                const GunFitSlot& g = fit_.slot[static_cast<std::size_t>(s)];
                rounds[static_cast<std::size_t>(s)] =
                    static_cast<int>(rounds_by_tick(g.rpm * g.guns, held_ - 1) -
                                     rounds_by_tick(g.rpm * g.guns, held_ - 2));
            }
            mixer_.fire(guns_, rounds);
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        if (take_.limited) {
            mixer_.play_out(stereo.data(), kTick);
        } else {
            mixer_.mix(stereo.data(), kTick);
        }
        for (std::size_t i = 0; i < stereo.size(); i += 2) {
            out_.push_back(stereo[i]);
        }
        for (const std::int16_t v : stereo) {
            most_ = std::max(most_, std::abs(static_cast<int>(v)));
            cut_ += v == 32767 || v == -32768 ? 1 : 0;
        }
    }
    void run_for(double seconds) {
        for (int t = 0; t < static_cast<int>(std::lround(seconds * kSecond)); ++t) {
            tick();
        }
    }
    // Each blast from here on in this variant, not the one the game would pick.
    void in_variant(int variant) noexcept { variant_ = variant; }
    // On until every bomb has burst and died away.
    void run_out() {
        while (!quiet()) {
            tick();
        }
    }

    [[nodiscard]] bool quiet() const noexcept {
        return listen_.waiting() == 0 && listen_.blasts_playing() == 0 &&
               flight_.world().bombs.empty();
    }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return mixer_.limiter(); }
    [[nodiscard]] int most() const noexcept { return most_; } // the highest sample, both sides
    [[nodiscard]] std::int64_t cut() const noexcept { return cut_; } // samples at full scale
    [[nodiscard]] Samples take() { return std::move(out_); }

  private:
    [[nodiscard]] VoiceParams placed(VoiceParams v) const noexcept {
        v.pan = take_.placed ? v.pan : -1.0f;
        return v;
    }
    void run(const BlastAction& a) {
        VoiceId& id = voices_[static_cast<std::size_t>(a.slot)];
        PlayOptions how;
        how.from = a.from;
        how.kind = SoundKind::Explosions;
        switch (a.kind) {
        case BlastAction::Kind::Blast:
            if (const BlastTables::Sound* s =
                    kit_.blasts.find(a.size, variant_ >= 0 ? variant_ : a.variant)) {
                id = mixer_.play(kit_.blasts.at(*s), s->length, placed(a.params), how);
            }
            break;
        case BlastAction::Kind::Rush:
            id = mixer_.play(kit_.rush.data(), static_cast<int>(kit_.rush.size()), placed(a.params),
                             how);
            break;
        case BlastAction::Kind::Set:
            mixer_.set(id, placed(a.params));
            break;
        case BlastAction::Kind::Stop:
            mixer_.stop(id);
            break;
        }
    }

    const Kit& kit_;
    const SoundParams& p_;
    HearMode mode_;
    Take take_;
    Mixer mixer_;
    BombFlight flight_;
    BlastListen listen_;
    std::vector<BlastAction> actions_;
    std::array<VoiceId, kBlastSlots> voices_{};
    GunFit fit_;
    VoiceId guns_;
    int held_ = 0;
    int variant_ = -1;
    Samples out_;
    int most_ = 0;
    std::int64_t cut_ = 0;
};

// ---- One size ----

// A weight's blast that far below you, its variants in turn, each once the last has died away: you
// hang still over it, so only the distance changes it. `starts`: where each is first heard.
Samples render_size(const Kit& kit, const SoundParams& p, float weight_lb, float height_u,
                    HearMode mode, std::vector<std::size_t>* starts = nullptr) {
    Flight f(kit, p, mode, height_u, 0.0f);
    int ticks = kSecond / 10;
    for (int t = 0; t < ticks; ++t) {
        f.tick();
    }
    const float away = heard_distance(0.0f, 0.0f, height_u, p);
    const int late = mode == HearMode::Simulation
                         ? static_cast<int>(std::ceil(away / p.sound_speed_u_s * kSecond))
                         : 0;
    for (int v = 0; v < kBlastVariants; ++v) {
        f.in_variant(v);
        f.bombs().burst(kit.rules, weight_lb);
        if (starts != nullptr) {
            starts->push_back(static_cast<std::size_t>((ticks + late) * kTick));
        }
        do {
            f.tick();
            ++ticks;
        } while (!f.quiet());
    }
    return f.take();
}

// The loudest 125 ms of samples [from, to), dBFS: how loud a blast seems (a sound meter's "fast").
double loudest_125(const Samples& s, std::size_t from, std::size_t to) {
    const std::size_t window = samples_at(0.125);
    double most = kSilentDb;
    for (std::size_t i = from; i + window <= std::min(to, s.size()); i += window / 8) {
        most = std::max(most, rms_db(s, i, i + window));
    }
    return most;
}

// How long until the energy still to come is `db` under the whole, s.
double falls_by(const Samples& s, double db) {
    double left = 0.0;
    for (const std::int16_t v : s) {
        left += static_cast<double>(v) * v;
    }
    const double until = left * std::pow(10.0, -db / 10.0);
    for (std::size_t i = 0; i < s.size(); ++i) {
        left -= static_cast<double>(s[i]) * s[i];
        if (left <= until) {
            return static_cast<double>(i) / kRate;
        }
    }
    return static_cast<double>(s.size()) / kRate;
}

std::string weight_word(float lb) {
    return fixed(lb, 0) + "lb";
}

// The weights rendered on their own: one for each table, each a bomb the roster drops.
constexpr std::array<float, kBlastSizes> kShown{20.0f,  66.1f,   100.0f,  220.5f,
                                                500.0f, 1000.0f, 2205.0f, 3968.0f};

// ---- The scenes ----

Samples render_stick(const Kit& kit, const SoundParams& p, float height_u, HearMode mode) {
    Flight f(kit, p, mode, height_u, kCruise);
    f.engine();
    f.run_for(1.0);
    for (int b = 0; b < 6; ++b) {
        f.bombs().drop(kit.rules, 250.0f);
        f.run_for(kit.rules.weapon.bomb_interval_s);
    }
    f.run_out();
    f.run_for(0.3);
    return f.take();
}

// You're at 500 ft; a plane 4,000 ft over you, on your course, drops a 500 lb bomb that comes down
// past you, 60 u to the side, and bursts a little behind.
Samples render_near_you(const Kit& kit, const SoundParams& p, HearMode mode) {
    Flight f(kit, p, mode, 500.0f / kFeetPerU, kCruise);
    f.engine();
    f.run_for(0.5);
    f.bombs().drop_past(kit.rules, 500.0f, 4000.0f);
    f.run_out();
    f.run_for(0.3);
    return f.take();
}

// A bomb falling past on its own, you still.
Samples render_rush(const Kit& kit, const SoundParams& p, float weight_lb) {
    Flight f(kit, p, HearMode::Arcade, 300.0f / kFeetPerU, 0.0f);
    f.run_for(0.2);
    f.bombs().drop_past(kit.rules, weight_lb, 5000.0f);
    f.run_out();
    return f.take();
}

struct Busy {
    Samples samples;
    double lowest_db = 0.0;     // the limiter at its deepest
    double limited_share = 0.0; // of the time
    double most_db = kSilentDb; // the highest sample, both sides
    std::int64_t cut = 0;       // samples at full scale
};
// Your eight Brownings, held for 4 s, over a stick of six bombs from `height_u`; `planes` of you
// (a co-op flight, up to 8), the others beside and behind you, each dropping the same stick a
// moment after the last.
Busy render_guns_over(const Kit& kit, const SoundParams& p, float weight_lb, float height_u,
                      HearMode mode, bool limited, int planes = 1) {
    Flight f(kit, p, mode, height_u, kCruise, {true, limited});
    f.engine();
    f.guns();
    f.run_for(0.4);
    const int interval = static_cast<int>(std::lround(kit.rules.weapon.bomb_interval_s * kSecond));
    for (int t = 0; t < 4 * kSecond; ++t) {
        for (int plane = 0; plane < planes; ++plane) {
            const int into = t - kSecond / 2 - 2 * plane;
            if (into >= 0 && into % interval == 0 && into / interval < 6) {
                // (two abreast, 60 u apart, each pair 60 u behind the last)
                const auto row = static_cast<float>((plane + 1) / 2);
                const float across = plane % 2 == 0 ? 60.0f * row : -60.0f * row;
                f.bombs().drop(kit.rules, weight_lb, -60.0f * row, across, plane);
            }
        }
        f.tick(true);
    }
    f.run_out();
    Busy b;
    b.lowest_db = 20.0 * std::log10(f.limiter().lowest_q24() / 16'777'216.0);
    b.most_db = 20.0 * std::log10(std::max(1, f.most()) / 32768.0);
    b.cut = f.cut();
    const auto limited_frames = static_cast<double>(f.limiter().limited());
    b.samples = f.take();
    b.limited_share = limited_frames / static_cast<double>(b.samples.size());
    return b;
}

// ---- What it costs ----

// `blasts` blasts and `rushes` rushes at once, out through the final limiter or not, as a share of
// a core, the fastest of kTimings.
double cost_percent(const Kit& kit, int blasts, int rushes, bool limited) {
    constexpr int kTicks = 120;
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        const BlastTables::Sound& s = *kit.blasts.find(kBlastSizes - 1, 0);
        VoiceParams v;
        v.muffle_hz = 900.0f;
        for (int r = 0; r < rushes; ++r) {
            PlayOptions how;
            how.from = r * kRate / 4;
            (void)mixer.play(kit.rush.data(), static_cast<int>(kit.rush.size()), v, how);
        }
        v.pitch = kBlastStep;
        for (int b = 0; b < blasts; ++b) {
            (void)mixer.play(kit.blasts.at(s), s.length, v, {});
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
            if (limited) {
                mixer.play_out(stereo.data(), kTick);
            } else {
                mixer.mix(stereo.data(), kTick);
            }
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()));
    }
    return 100.0 * best / (static_cast<double>(kTicks) / kSecond);
}

} // namespace

int save_blast_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const SoundParams p;
    const Kit kit = make_kit(base, p);
    const Uint64 from = SDL_GetTicksNS();
    const BlastTables timed = build_blast_tables(gun_params_of(p).level_spread);
    numbers += "\nblast tables (the game's, #409 step 1): " + std::to_string(timed.sounds.size()) +
               " blasts, " + fixed(static_cast<double>(timed.samples.size()) * 2.0 / 1e6, 1) +
               " MB, built in " + fixed(static_cast<double>(SDL_GetTicksNS() - from) / 1e6, 0) +
               " ms\n";
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, const Samples& samples,
                          const std::string& more = {}) {
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        result |= save_sound(folder, name, title, samples, n) ? 0 : 1;
    };

    // ---- Each size, near and far, and its rush ----
    struct Row {
        float weight = 0.0f;
        double near_db = 0.0;
        double far_db = 0.0;
    };
    std::vector<Row> rows;
    for (const float lb : kShown) {
        Row row;
        row.weight = lb;
        for (const HearMode mode : kModes) {
            for (const float height : {kNearU, kFarU}) {
                const bool close = height == kNearU;
                std::vector<std::size_t> starts;
                const Samples s = render_size(kit, p, lb, height, mode, &starts);
                if (mode == HearMode::Arcade) {
                    double all = 0.0;
                    for (std::size_t v = 0; v < starts.size(); ++v) {
                        const std::size_t to = v + 1 < starts.size() ? starts[v + 1] : s.size();
                        all += loudest_125(s, starts[v], to);
                    }
                    (close ? row.near_db : row.far_db) = all / static_cast<double>(starts.size());
                }
                const std::string feet = close ? "1,000" : "5,000";
                keep("blast-" + weight_word(lb) + (close ? "-near" : "-far") + suffix(mode),
                     fixed(lb, 0) + " LB BOMB, " + feet + " FT BELOW  (" + mode_word(mode) + ")",
                     mode_word(mode) + ": " + fixed(bomb_charge_g(lb) / 1000.0, 1) +
                         " kg of TNT, " + feet + " ft below you, four variants in turn",
                     s);
            }
        }
        rows.push_back(row);
    }
    for (const float lb : {20.0f, 500.0f, 3968.0f}) {
        keep("rush-" + weight_word(lb), "A FALLING " + fixed(lb, 0) + " LB BOMB  (ARCADE)",
             "ARCADE: from 5,000 ft over you, past you 60 u to the side, and its blast",
             render_rush(kit, p, lb));
    }

    // ---- In flight ----
    for (const HearMode mode : kModes) {
        const std::string word = mode_word(mode);
        keep("bombs-stick-1000ft" + suffix(mode), "SIX 250 LB BOMBS FROM 1,000 FT  (" + word + ")",
             word + ": your engine at full throttle; from 1 s six 250 lb bombs, one every 0.3 s, "
                    "from 1,000 ft",
             render_stick(kit, p, kNearU, mode));
        keep("bombs-stick-5000ft" + suffix(mode), "SIX 250 LB BOMBS FROM 5,000 FT  (" + word + ")",
             word + ": the same from 5,000 ft", render_stick(kit, p, kFarU, mode));
        keep("bomb-near-you" + suffix(mode), "A 500 LB BOMB FALLING BY YOU  (" + word + ")",
             word + ": you're at 500 ft; another plane's 500 lb bomb from 4,000 ft over you falls "
                    "past 60 u to the side and bursts",
             render_near_you(kit, p, mode));
    }
    double most_db = kSilentDb;
    for (const HearMode mode : kModes) {
        const std::string word = mode_word(mode);
        const std::string yours = word +
                                  ": your engine, your eight Brownings held for 4 s, and six "
                                  "1,000 lb bombs from 500 ft";
        for (const int planes : {1, 8}) {
            const float feet = planes == 1 ? 500.0f : 250.0f;
            const Busy with =
                render_guns_over(kit, p, 1000.0f, feet / kFeetPerU, mode, true, planes);
            const Busy without =
                render_guns_over(kit, p, 1000.0f, feet / kFeetPerU, mode, false, planes);
            most_db = std::max(most_db, with.most_db);
            const std::string name = planes == 1 ? "bombs-guns" : "bombs-guns-eight";
            const std::string title = planes == 1 ? "EIGHT BROWNINGS OVER SIX 1,000 LB BOMBS"
                                                  : "THE SAME, EIGHT PLANES BOMBING AT 250 FT";
            const std::string what =
                planes == 1 ? yours : yours + ", but eight of you from 250 ft, all at once";
            keep(name + suffix(mode), title + "  (" + word + ", LIMITED)",
                 what + ", through the final limiter", with.samples,
                 "  turned down " + fixed(100.0 * with.limited_share, 1) + "% of the time, by " +
                     fixed(std::abs(with.lowest_db), 1) + " dB at most");
            keep(name + "-unlimited" + suffix(mode), title + "  (" + word + ", CUT FLAT)",
                 what + ", without it", without.samples,
                 "  samples cut flat " + std::to_string(without.cut));
        }
    }

    // ---- Each size's measures ----
    numbers += "\nblast measures (each table's plain variant, as built, at full loudness): how "
               "soon the energy left falls 10, 20 and 40 dB, and where it lies\n  " +
               pad_to("bomb", 9) + pad_to("TNT", 11) + pad_to("length", 9) + pad_to("peak", 13) +
               pad_to("loudest 125 ms", 16) + pad_to("-10 dB", 9) + pad_to("-20 dB", 9) +
               pad_to("-40 dB", 9) + pad_to("centre", 9) + pad_to("under 60", 10) +
               pad_to("60-250", 9) + pad_to("250-1k", 9) + pad_to("1-6k", 9) +
               pad_to("over 6 kHz", 12) + "a held note\n";
    double most_step = 0.0;
    double late_step = 0.0;
    double top_db = kSilentDb;
    double held_db = 0.0;
    bool ends_ok = true;
    for (int size = 0; size < kBlastSizes; ++size) {
        for (int v = 0; v < kBlastVariants; ++v) {
            const BlastTables::Sound& t = *kit.blasts.find(size, v);
            const Samples own(kit.blasts.at(t), kit.blasts.at(t) + t.length);
            most_step = std::max(most_step, biggest_step(own));
            late_step = std::max(late_step, biggest_step(own, kLateSamples));
            ends_ok = ends_ok && own.front() == 0 && own.back() == 0;
            // As played, at the mixer's rate, with quiet before it.
            Mixer mixer(1, 1);
            VoiceParams one;
            one.pan = -1.0f;
            one.pitch = kBlastStep;
            (void)mixer.play(kit.blasts.at(t), t.length, one, {});
            Samples stereo(4 * static_cast<std::size_t>(t.length));
            mixer.mix(stereo.data(), 2 * t.length);
            Samples s;
            for (std::size_t i = 0; i < stereo.size(); i += 2) {
                s.push_back(stereo[i]);
            }
            Samples led(4096, 0);
            led.insert(led.end(), s.begin(), s.end());
            const double over = band_share_db(led, 6000.0, kRate / 2.0 + 1.0);
            top_db = std::max(top_db, over);
            const double held = held_note_db(s, 0.02);
            held_db = std::max(held_db, held);
            if (v > 0) {
                continue;
            }
            const SoundNumbers n = sound_numbers(s);
            const auto seconds = [&s](double db) {
                return pad_to(fixed(falls_by(s, db), 2) + " s", 9);
            };
            const auto band = [&led](double low, double high, std::size_t width) {
                return pad_to(fixed(band_share_db(led, low, high), 1) + " dB", width);
            };
            numbers += "  " + pad_to(weight_word(kShown[static_cast<std::size_t>(size)]), 9) +
                       pad_to(fixed(blast_size_g(size) / 1000.0, 1) + " kg", 11) +
                       pad_to(fixed(static_cast<double>(t.length) / kBlastRate, 2) + " s", 9) +
                       pad_to(fixed(n.peak_db, 1) + " dBFS", 13) +
                       pad_to(fixed(loudest_125(s, 0, s.size()), 1) + " dBFS", 16) + seconds(10.0) +
                       seconds(20.0) + seconds(40.0) + pad_to(fixed(n.centre_hz, 0) + " Hz", 9) +
                       band(0.0, 60.0, 10) + band(60.0, 250.0, 9) + band(250.0, 1000.0, 9) +
                       band(1000.0, 6000.0, 9) + pad_to(fixed(over, 1) + " dB", 12) +
                       fixed(held, 1) + " dB\n";
        }
    }

    // ---- How loud, against your guns ----
    Flight firing(kit, p, HearMode::Arcade, kNearU, kCruise);
    firing.guns();
    for (int t = 0; t < 2 * kSecond; ++t) {
        firing.tick(true);
    }
    const double guns_db = rms_db(firing.take(), samples_at(0.5), samples_at(1.5));
    numbers += "\nblasts' loudness in ARCADE (sound.blasts " + fixed(p.blasts, 2) +
               "): the loudest 125 ms, the four variants' mean, against your eight Brownings "
               "firing, " +
               fixed(guns_db, 1) + " dBFS RMS\n";
    bool order_ok = true;
    double level_500 = 0.0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const Row& r = rows[i];
        order_ok = order_ok && (i == 0 || r.near_db > rows[i - 1].near_db);
        level_500 = r.weight == 500.0f ? r.near_db - guns_db : level_500;
        numbers += "  " + pad_to(weight_word(r.weight), 9) + "1,000 ft below " +
                   pad_to(fixed(r.near_db, 1) + " dBFS", 12) +
                   pad_to(signed_db(r.near_db - guns_db), 10) + "5,000 ft below " +
                   pad_to(fixed(r.far_db, 1) + " dBFS", 12) + signed_db(r.far_db - guns_db) + "\n";
    }

    // ---- The final limiter, in the busiest mixes ----
    numbers += "\nthe final limiter (ceiling " +
               fixed(20.0 * std::log10(kFinalCeiling / 32768.0), 1) + " dBFS, " +
               fixed(1000.0 * kFinalLook / kRate, 1) +
               " ms ahead): your engine, your eight Brownings held and six bombs dropped, placed "
               "as in flight\n";
    for (const HearMode mode : kModes) {
        for (const int planes : {1, 8}) {
            for (const float lb : {250.0f, 1000.0f, 3968.0f}) {
                const Busy b = render_guns_over(kit, p, lb, 250.0f / kFeetPerU, mode, true, planes);
                const Busy raw =
                    render_guns_over(kit, p, lb, 250.0f / kFeetPerU, mode, false, planes);
                most_db = std::max(most_db, b.most_db);
                numbers += "  " + pad_to(mode_word(mode), 12) +
                           pad_to(planes == 1 ? "you alone" : "eight planes", 14) +
                           pad_to(weight_word(lb), 8) + "from 250 ft  the highest sample " +
                           pad_to(fixed(raw.most_db, 1) + " dBFS without it,", 24) +
                           "turned down " +
                           pad_to(fixed(100.0 * b.limited_share, 2) + "% of the time,", 22) +
                           "by " + fixed(std::abs(b.lowest_db), 1) + " dB at most; " +
                           std::to_string(raw.cut) + " samples cut flat without it\n";
            }
        }
    }

    // ---- What they cost ----
    const double idle = cost_percent(kit, 0, 0, false);
    const double limiter = cost_percent(kit, 0, 0, true) - idle;
    const double blasts = cost_percent(kit, p.blast_voices, 0, false) - idle;
    const double rushes = cost_percent(kit, 0, p.whistle_voices, false) - idle;
    const double loud = cost_percent(kit, p.blast_voices, p.whistle_voices, true) - idle;
    numbers += "\nbombs' cost (timed, this machine; less the mixer's own " + fixed(idle, 3) +
               "%): " + std::to_string(p.blast_voices) + " blasts " + fixed(blasts, 3) + "%, " +
               std::to_string(p.whistle_voices) + " rushes " + fixed(rushes, 3) +
               "%, the final limiter with nothing to do " + fixed(limiter, 3) +
               "%; all of it at once, the limiter working, " + fixed(loud, 3) + "%\n";

    // ---- The guards ----
    const auto pass = [](bool ok) { return std::string(ok ? "pass" : "FAIL"); };
    const bool tick_ok =
        most_step <= kMaxStep && late_step <= kMaxLateStep && top_db <= kMostTopDb && ends_ok;
    const bool dry_ok = held_db <= kMaxHeldDb;
    const double ceiling_db = 20.0 * std::log10(kFinalCeiling / 32768.0);
    const bool mix_ok = most_db <= ceiling_db + 0.001;
    const bool start_ok = std::abs(level_500) <= kMaxStartDb;
    numbers += "blasts' guards (#409 step 1)\n";
    numbers +=
        "  the rush's recipe is there, good, and a one-shot: " + pass(!kit.rush.empty()) + "\n";
    numbers += "  a bigger charge is louder: " + pass(order_ok) + "\n";
    numbers += "  a 500 lb bomb 1,000 ft below you within " + fixed(kMaxStartDb, 1) +
               " dB of your guns: " + pass(start_ok) + " (" + signed_db(level_500) + ")\n";
    numbers += "  no blast ticks: none steps more than " + fixed(100.0 * kMaxStep, 0) +
               "% of its peak between two samples, or " + fixed(100.0 * kMaxLateStep, 0) +
               "% from 0.2 s on, over 6 kHz each is at least " + fixed(-kMostTopDb, 0) +
               " dB under the whole, and each starts and ends at nothing: " + pass(tick_ok) +
               " (the most " + fixed(100.0 * most_step, 0) + "%; " + fixed(100.0 * late_step, 0) +
               "%; " + fixed(-top_db, 1) + " dB)\n";
    numbers += "  dry, no note held: no line stands more than " + fixed(kMaxHeldDb, 0) +
               " dB over those round it through a blast's tail (recorded explosions 2.5 to 5): " +
               pass(dry_ok) + " (the most " + fixed(held_db, 1) + " dB)\n";
    numbers += "  the mix through the final limiter never passes its ceiling: " + pass(mix_ok) +
               " (the most " + fixed(most_db, 2) + " dBFS)\n";
    numbers += "  bombs at their busiest under " + fixed(kMaxPercent, 0) +
               "% of a core (timed, this machine): " + (loud < kMaxPercent ? "pass" : "OVER") +
               " (" + fixed(loud, 3) + "%)\n";
    if (!(!kit.rush.empty() && order_ok && start_ok && tick_ok && dry_ok && mix_ok)) {
        result = 1;
    }
    SDL_Log("blast sheet: order %s, 500 lb %+.1f dB, ticks %s, final mix %.2f dBFS %s; %.3f%% of a "
            "core",
            order_ok ? "pass" : "FAIL", level_500, tick_ok ? "pass" : "FAIL", most_db,
            mix_ok ? "pass" : "FAIL", loud);
    return result;
}

} // namespace wof::game
