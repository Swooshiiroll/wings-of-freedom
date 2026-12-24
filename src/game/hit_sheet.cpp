#include "game/hit_sheet.hpp"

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

#include "core/damage.hpp"
#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_spec.hpp"
#include "core/gun_voice.hpp"
#include "core/hash.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/hit_sound.hpp"
#include "core/hit_voice.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "core/sound_space.hpp"
#include "core/upgrades.hpp"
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
// Quiet before a render's first hit (3 ticks, 50 ms).
constexpr int kLeadTicks = 3;
constexpr int kTimings = 3; // each cost timed this often, the fastest kept
// The guards (design/sound_guns.md, Build plan, D).
constexpr double kMaxPeakDb = -1.0;
// Energies this close may fall either way: at the half spread they're within 0.7 dB, which the
// stream's limiter takes more of from a hit that's all at once than from one that's drawn out.
constexpr double kOrderTie = 0.40;
// Dry and real, not a cartoon's clang (decided 47): the most of a hit's power over 300 Hz its five
// strongest lines may hold, on metal and on armour. The middle one of a kind's five hits, as
// played.
constexpr double kMaxLinesMetal = 0.50;
constexpr double kMaxLinesArmour = 0.65;
// No ticks (decided 47): the most a hit may step between two samples, as a share of its peak, and
// from 30 ms on, where it has died away; and how far under the whole its power over 6 kHz must be,
// dB.
constexpr double kMaxStep = 0.90;
constexpr double kMaxLateStep = 0.35;
constexpr std::size_t kLateSamples = kRate * 30 / 1000;
constexpr double kMostTopDb = -12.0;
constexpr double kMaxStreamPercent = 0.2;
constexpr double kMaxFightPercent = 3.0;
// Your engine at full throttle, dBFS RMS, as the guns' sheet has it (game/gun_sheet.cpp).
constexpr double kBedDb = -27.5;
constexpr double kSimEngineDb = -19.5;

// What a scene is made of, each part on its own when it's measured.
constexpr unsigned kEngine = 1;
constexpr unsigned kGuns = 2;
constexpr unsigned kHits = 4;

std::size_t samples_at(int tick) noexcept {
    return static_cast<std::size_t>(tick) * static_cast<std::size_t>(kTick);
}

// What every render plays from: the game's gun and hit tables, and its engines.
struct Kit {
    GunTableSet guns;
    HitTables hits;
    std::array<std::optional<EngineSpec>, kEngineFamilies> engines;
    Rules rules;
};

Kit make_kit(const std::string& base, const SoundParams& p) {
    Kit kit;
    const GunSoundParams gun = gun_params_of(p);
    const std::array<GunSpecEntry, kGunTypes> specs = read_gun_specs(base, false);
    std::array<const GunSoundSpec*, kGunTypes> good{};
    for (std::size_t t = 0; t < specs.size(); ++t) {
        good[t] = specs[t].ok() ? &specs[t].parse.spec : nullptr;
    }
    kit.guns = build_gun_table_set(good, gun_table_keys(), gun);
    kit.hits = build_hit_tables(gun.level_spread);
    const EngineSpecSource source = [&base](std::string_view family) {
        return read_text(asset_file(base, "sound/engines", std::string(family) + ".txt"));
    };
    for (std::size_t f = 0; f < kit.engines.size(); ++f) {
        if (const auto text = source(family_id(static_cast<EngineFamily>(f)))) {
            const EngineSpecParse parse = parse_engine_spec(*text, source);
            if (parse.ok()) {
                kit.engines[f] = parse.spec;
            }
        }
    }
    return kit;
}

const GunTables* tables_for(const Kit& kit, const GunFitSlot& g) {
    const int at = g.gunner ? -1 : find_gun_table(kit.guns.keys, g.type, g.rpm);
    return at >= 0 ? &kit.guns.tables[static_cast<std::size_t>(at)] : nullptr;
}

// The rounds each of a fit's own guns (not a gunner's) fires `held` ticks into a press.
std::array<int, kMaxGunSlots> rounds_at(const GunFit& fit, int held) noexcept {
    std::array<int, kMaxGunSlots> rounds{};
    for (int s = 0; s < fit.count; ++s) {
        const GunFitSlot& g = fit.slot[static_cast<std::size_t>(s)];
        rounds[static_cast<std::size_t>(s)] =
            g.gunner ? 0
                     : static_cast<int>(rounds_by_tick(g.rpm * g.guns, held) -
                                        rounds_by_tick(g.rpm * g.guns, held - 1));
    }
    return rounds;
}

// The game's mixer, a tick at a time, into a mono render: every voice panned hard left, so the left
// side is each at its gain, as the levels here are reckoned.
class Scene {
  public:
    Scene(const Kit& kit, const SoundParams& p) : kit_(kit), p_(p), mixer_(48, 8) {}

    // Your engine at full throttle.
    void engine(PlaneId plane, HearMode mode) {
        const EngineSound e = engine_sound(plane, Outfit{});
        const std::optional<EngineSpec>& spec = kit_.engines[static_cast<std::size_t>(e.family)];
        if (!spec) {
            return;
        }
        const EngineRow row = engine_row(e);
        VoiceParams v;
        v.gain = own_engine_gain(mode, p_);
        v.muffle_hz = own_engine_muffle(mode, cockpit_of(plane), p_).hz;
        const int engines = std::clamp(e.engines, 1, 2);
        for (int k = 0; k < engines; ++k) {
            const float rpm = static_cast<float>(e.rpm) * (k == 1 ? 1.0f + p_.twin_detune : 1.0f);
            v.model[static_cast<std::size_t>(k)] = {
                static_cast<std::int32_t>(rpm * kUnity), kUnity, 0, 150, true,
                highcut_q16(p_.engine_highcut)};
        }
        v.trim = model_balance(e, 1.0f, 1.0f, 150.0f, 150.0f).trim; // (#455: at its top speed)
        const char* id = family_id(e.family);
        (void)mixer_.play_engine(build_engine(*spec, row), row, engines,
                                 {engine_seed(id, 0, 0), engine_seed(id, 1, 0)}, left(v));
    }

    // A plane's guns: yours in `mode`, or another's heard as `outside`; `who` seeds them.
    VoiceId guns(const GunFit& fit, HearMode mode, const VoiceParams* outside, int who) {
        std::array<GunSlotPlay, kMaxGunSlots> slots =
            outside != nullptr ? outside_slots(fit) : own_slots(fit, mode, p_);
        std::array<std::uint32_t, kMaxGunSlots> seeds{};
        for (int s = 0; s < fit.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            slots[i].tables = tables_for(kit_, fit.slot[i]);
            seeds[i] = gun_seed(who, s);
        }
        const VoiceParams heard =
            outside != nullptr ? *outside : own_guns_heard(mode, Cockpit::Closed, p_);
        return mixer_.play_guns(slots, fit.count, seeds,
                                outside != nullptr ? outside_gun_params(p_) : gun_params_of(p_),
                                left(heard));
    }
    // Its rounds `held` ticks into a press; how many. (No voice: they're fired unheard.)
    int fire(VoiceId id, const GunFit& fit, int held) {
        const std::array<int, kMaxGunSlots> rounds = rounds_at(fit, held);
        mixer_.fire(id, rounds);
        int all = 0;
        for (const int r : rounds) {
            all += r;
        }
        return all;
    }

    // A hit stream over `under`, heard as `v`.
    VoiceId stream(HitBody under, const VoiceParams& v) {
        return mixer_.play_hits(&kit_.hits, gun_params_of(p_), under, false, left(v));
    }
    // The `k`th of `n` hits this tick, as core/hit_listen sends them, in this variant.
    void hit(VoiceId id, Calibre c, HitSurface s, bool armour, int variant, int k = 0, int n = 1) {
        std::array<HitShot, 2> shots{};
        const int gap = kTick / std::max(1, n);
        const int layers = hit_shots(c, s, armour, variant, 0, k * gap, gap, shots);
        for (int l = 0; l < layers; ++l) {
            mixer_.hit(id, shots[static_cast<std::size_t>(l)]);
        }
    }

    void tick() {
        std::array<std::int16_t, 2 * kTick> stereo{};
        mixer_.mix(stereo.data(), kTick);
        for (int i = 0; i < kTick; ++i) {
            out_.push_back(stereo[static_cast<std::size_t>(2 * i)]);
        }
    }
    [[nodiscard]] HitVoiceStats stats(VoiceId id) const {
        const HitVoice* v = mixer_.hit_voice(id);
        return v != nullptr ? v->stats() : HitVoiceStats{};
    }
    [[nodiscard]] Samples take() { return std::move(out_); }

  private:
    static VoiceParams left(VoiceParams v) {
        v.pan = -1.0f;
        return v;
    }

    const Kit& kit_;
    const SoundParams& p_;
    Mixer mixer_;
    Samples out_;
};

// ---- One calibre on one surface ----

constexpr int kVariantTicks = kSecond / 2;
constexpr int kRunTick = kLeadTicks + kHitVariants * kVariantTicks + kSecond / 5;
constexpr int kHitTicks = kRunTick + kSecond + kSecond * 7 / 10;

struct OneHit {
    Samples samples;
    HitVoiceStats stats;
};
// `alone`: armour's plate without its skin, and no run after.
OneHit render_hit(const Kit& kit, const SoundParams& p, Calibre c, HitSurface s, bool alone) {
    Scene scene(kit, p);
    const VoiceId id =
        scene.stream(hits_on_you_body(HearMode::Arcade), hits_on_you_heard(HearMode::Arcade, p));
    const bool plated = s == HitSurface::Armour && !alone; // the plate behind a metal skin
    const HitSurface skin = plated ? HitSurface::Metal : s;
    const std::int32_t rpm = gun_sheet_rpm(usual_gun(c));
    int fired = 0;
    int last = -1;
    for (int t = 0; t < (alone ? kRunTick : kHitTicks); ++t) {
        const int into = t - kLeadTicks;
        if (into >= 0 && into < kHitVariants * kVariantTicks && into % kVariantTicks == 0) {
            scene.hit(id, c, skin, plated, into / kVariantTicks);
        }
        const int run = t - kRunTick;
        if (run >= 0 && run < kSecond && !alone) {
            const auto n =
                static_cast<int>(rounds_by_tick(rpm, run) - rounds_by_tick(rpm, run - 1));
            for (int k = 0; k < n; ++k) {
                last = next_variant(0, 0, fired++, last);
                scene.hit(id, c, skin, plated, last, k, n);
            }
        }
        scene.tick();
    }
    OneHit o;
    o.stats = scene.stats(id);
    o.samples = scene.take();
    return o;
}

// One variant's, up to where the next begins.
Samples one_hit(const Samples& s, int variant) {
    const auto from =
        s.begin() + static_cast<std::ptrdiff_t>(samples_at(kLeadTicks + variant * kVariantTicks));
    return {from, from + static_cast<std::ptrdiff_t>(samples_at(kVariantTicks))};
}
// The five's energy together, as an RMS over 10 ms each, dBFS.
double hit_level(const Samples& s) {
    const double rms =
        rms_db(s, samples_at(kLeadTicks), samples_at(kLeadTicks + kHitVariants * kVariantTicks));
    return rms + 10.0 * std::log10(kVariantTicks * kTick / (kRate / 100.0));
}

// How long until it has fallen 40 dB under its loudest 5 ms, ms.
double fallen_ms(const Samples& s) {
    constexpr std::size_t kBlock = kRate / 200;
    std::vector<double> level;
    double top = kSilentDb;
    for (std::size_t i = 0; i + kBlock <= s.size(); i += kBlock) {
        level.push_back(rms_db(s, i, i + kBlock));
        top = std::max(top, level.back());
    }
    std::size_t last = 0;
    for (std::size_t i = 0; i < level.size(); ++i) {
        last = level[i] > top - 40.0 ? i : last;
    }
    return static_cast<double>(last + 1) * 5.0;
}

struct HitRow {
    Calibre calibre = Calibre::Rifle;
    HitSurface surface = HitSurface::Fabric;
    double energy_kj = 0.0;
    double peak = 0.0;
    double rms = 0.0;
    double level = 0.0; // the five variants' energy (hit_level)
    double fallen = 0.0;
    double low = 0.0; // the shares under 200 Hz, from 200 to 800, and over 1 kHz
    double body = 0.0;
    double high = 0.0;
    Ringing ring;
    double lines = 0.0;   // the middle one of the five's: its five lines' share (lines_share)
    double dies = 0.0;    // and how soon it's 40 dB down, ms
    double run_rms = 0.0; // over the second of hits
};
// The middle one of a kind's five hits, by `what`.
template <typename F> double middle(const Samples& s, F what) {
    std::array<double, kHitVariants> all{};
    for (int v = 0; v < kHitVariants; ++v) {
        all[static_cast<std::size_t>(v)] = what(one_hit(s, v));
    }
    std::sort(all.begin(), all.end());
    return all[all.size() / 2];
}
HitRow measure(const Samples& one) {
    HitRow r;
    const SoundNumbers n = sound_numbers(one);
    r.peak = n.peak_db;
    r.rms = n.rms_db;
    r.fallen = fallen_ms(one);
    // (quiet before it, as the frames' windows would hide its very start)
    Samples led(4096, 0);
    led.insert(led.end(), one.begin(), one.end());
    r.low = band_share_db(led, 0.0, 200.0);
    r.body = band_share_db(led, 200.0, 800.0);
    r.high = band_share_db(led, 1000.0, kRate / 2.0 + 1.0);
    r.ring = ringing(one, 0.01);
    return r;
}

// ---- The scenes ----

// Your guns' bursts in a scene, from 0.4 s in: on for 1.2 s, off for 0.9. How far into one, or -1.
int burst_tick(int t) noexcept {
    const int into = t - 24;
    return into >= 0 && into % 126 < 72 ? into % 126 : -1;
}

// Rounds on your plane: rifle calibre, then 20 mm, on each part in turn.
struct OnYou {
    PlaneId plane = PlaneId::Hurricane1;
    std::vector<Part> parts{Part::Fuselage, Part::Engine, Part::LeftWing, Part::Tail,
                            Part::Cockpit}; // the pilot armoured
    int group = kSecond;                    // ticks each
    bool guns = false;                      // yours firing in bursts too
};
constexpr int kOnYouFirst = kSecond / 2;
constexpr int kOnYouHeld = 42; // ticks of hits in each group

int on_you_ticks(const OnYou& o) noexcept {
    return kOnYouFirst + 2 * static_cast<int>(o.parts.size()) * o.group + kSecond / 3;
}

Samples render_on_you(const Kit& kit, const SoundParams& p, const OnYou& o, HearMode mode,
                      unsigned stems) {
    Scene scene(kit, p);
    if ((stems & kEngine) != 0) {
        scene.engine(o.plane, mode);
    }
    const GunFit fit = gun_fit_of(plane_type(o.plane));
    VoiceId guns;
    if (o.guns && (stems & kGuns) != 0) {
        guns = scene.guns(fit, mode, nullptr, 0);
    }
    const VoiceId id = scene.stream(hits_on_you_body(mode), hits_on_you_heard(mode, p));
    const auto parts = static_cast<int>(o.parts.size());
    int count = 0;
    int last = -1;
    for (int t = 0; t < on_you_ticks(o); ++t) {
        if (burst_tick(t) >= 0) {
            (void)scene.fire(guns, fit, burst_tick(t));
        }
        const int into = t - kOnYouFirst;
        const int g = into >= 0 ? into / o.group : -1;
        const int at = into >= 0 ? into % o.group : 0;
        const bool cannon = g >= parts;
        // About 12 rifle rounds a second landing, or 5 20 mm.
        if ((stems & kHits) != 0 && g >= 0 && g < 2 * parts && at < kOnYouHeld &&
            at % (cannon ? 12 : 5) == 0) {
            const Part part = o.parts[static_cast<std::size_t>(g % parts)];
            last = next_variant(0, static_cast<int>(part), count++, last);
            scene.hit(id, cannon ? Calibre::Cannon20 : Calibre::Rifle,
                      struck_surface(o.plane, part), part == Part::Cockpit, last);
        }
        scene.tick();
    }
    return scene.take();
}

// A plane firing in bursts at another ahead of it, two rounds in five hitting it a flight later.
struct Shooting {
    PlaneId from = PlaneId::Hurricane1;
    PlaneId at = PlaneId::Bf109E3;
    float range_u = 300.0f;
};

// Where the `round`th that hits lands on a plane from astern: a wing for three in ten, else by the
// game's odds along the body.
Part struck_from_astern(const DamageParams& d, int round) noexcept {
    const auto r = static_cast<int>(hash2(0x68697473ull, round, 0, 5) % 1000);
    if (r < 300) {
        return r < 150 ? Part::LeftWing : Part::RightWing;
    }
    int at = (r - 300) * 100 / 700;
    constexpr std::array<Part, 4> kAlong{Part::Engine, Part::Cockpit, Part::Fuselage, Part::Tail};
    for (std::size_t k = 0; k < kAlong.size(); ++k) {
        at -= d.astern[k];
        if (at < 0) {
            return kAlong[k];
        }
    }
    return Part::Fuselage;
}

// The hits on their way: each tick's rounds, two in five of them landing `delay` ticks on.
class Flight {
  public:
    explicit Flight(int delay) : due_(static_cast<std::size_t>(std::max(1, delay)), 0) {}
    // `fired` more; how many land now.
    int step(int fired) {
        int& slot = due_[at_];
        at_ = (at_ + 1) % due_.size();
        const int land = slot;
        slot = 0;
        for (int k = 0; k < fired; ++k) {
            slot += (rounds_++ * 2) % 5 < 2 ? 1 : 0;
        }
        return land;
    }

  private:
    std::vector<int> due_;
    std::size_t at_ = 0;
    int rounds_ = 0;
};

// The ticks a round takes from one plane to the other, both at one speed.
int flight_ticks(const Kit& kit, const Shooting& s) {
    const auto calibre = static_cast<std::size_t>(plane_type(s.from).guns[0].calibre);
    return static_cast<int>(
        std::lround(s.range_u / kit.rules.weapon.calibres[calibre].speed_u_s * 60.0f));
}

// The hits of a Shooting, on its stream.
struct Landing {
    int round = 0;
    int wings = 0;
    int last = -1;
};
void land(const Kit& kit, Scene& scene, VoiceId id, const Shooting& s, int hits, Landing& l) {
    const PlaneType& from = plane_type(s.from);
    const DamageParams& d = kit.rules.planes[static_cast<std::size_t>(s.at)].damage;
    for (int k = 0; k < hits; ++k) {
        const Part part = struck_from_astern(d, l.round);
        const GunSpec& g = from.guns[static_cast<std::size_t>(l.round % from.gun_count)];
        l.last = next_variant(1, static_cast<int>(part), l.round++, l.last);
        scene.hit(id, g.calibre, struck_surface(s.at, part, l.wings), armour_share(part, d) < 1.0f,
                  l.last, k, hits);
        l.wings += part == Part::LeftWing || part == Part::RightWing ? 1 : 0;
    }
}

Samples render_yours(const Kit& kit, const SoundParams& p, const Shooting& s, HearMode mode,
                     unsigned stems, int ticks) {
    Scene scene(kit, p);
    if ((stems & kEngine) != 0) {
        scene.engine(s.from, mode);
    }
    const GunFit fit = gun_fit_of(plane_type(s.from));
    VoiceId guns; // (none: they fire unheard, their hits landing all the same)
    if ((stems & kGuns) != 0) {
        guns = scene.guns(fit, mode, nullptr, 0);
    }
    const Muffle outside = outside_muffle(mode, true, cockpit_of(s.from), p);
    const VoiceId id =
        scene.stream(HitBody::Air, outside_hits_heard(HitsBy::You, s.range_u, outside, p));
    Flight flight(flight_ticks(kit, s));
    Landing landing;
    for (int t = 0; t < ticks; ++t) {
        const int held = burst_tick(t);
        const int hits = flight.step(held >= 0 ? scene.fire(guns, fit, held) : 0);
        if ((stems & kHits) != 0) {
            land(kit, scene, id, s, hits, landing);
        }
        scene.tick();
    }
    return scene.take();
}

// Two pairs in turn, 400 u off, then 1,200 u.
constexpr std::array<float, 2> kOthersAt{400.0f, 1200.0f};
constexpr int kOthersTurn = 4 * kSecond;
constexpr std::array<Shooting, 2> kOthers{{{PlaneId::Spitfire1, PlaneId::Bf109E3, 150.0f},
                                           {PlaneId::Bf109E3, PlaneId::Hurricane1, 150.0f}}};
Samples render_others(const Kit& kit, const SoundParams& p, HearMode mode, unsigned stems) {
    Scene scene(kit, p);
    const Muffle outside = outside_muffle(mode, true, Cockpit::Closed, p);
    int who = 1;
    for (const float away : kOthersAt) {
        struct Pair {
            Shooting s;
            GunFit fit;
            VoiceId guns;
            VoiceId hits;
            Flight flight;
            Landing landing;
        };
        std::vector<Pair> pairs;
        for (const Shooting& s : kOthers) {
            const VoiceParams guns = outside_guns_heard(away, outside, p);
            const VoiceParams hits = outside_hits_heard(HitsBy::Others, away, outside, p);
            const GunFit fit = gun_fit_of(plane_type(s.from));
            const VoiceId gun =
                (stems & kGuns) != 0 ? scene.guns(fit, mode, &guns, who++) : VoiceId{};
            pairs.push_back({s, fit, gun, scene.stream(HitBody::Air, hits),
                             Flight(flight_ticks(kit, s)), Landing{}});
        }
        for (int t = 0; t < kOthersTurn; ++t) {
            int from = 20; // one fires, then the other
            for (Pair& x : pairs) {
                const int held = t >= from && t < from + 80 ? t - from : -1;
                const int hits = x.flight.step(held >= 0 ? scene.fire(x.guns, x.fit, held) : 0);
                if ((stems & kHits) != 0) {
                    land(kit, scene, x.hits, x.s, hits, x.landing);
                }
                from += 110;
            }
            scene.tick();
        }
    }
    return scene.take();
}

// ---- What it costs ----

// Hits on you and on `streams` - 1 other planes, every stream's playheads all busy; with your guns
// and 8 others' at the busiest fit (as the guns' sheet has it), and your engine, or not. As a share
// of a core, the fastest of kTimings.
double cost_percent(const Kit& kit, const SoundParams& p, bool engine, bool guns, int streams) {
    constexpr int kTicks = 180;
    constexpr HearMode kSim = HearMode::Simulation;
    const GunFit busy = gun_fit_of(fitted_type(PlaneId::Ju87D, outfit_with(FitPart::Guns, 1)));
    const Muffle canopy = cockpit_muffle(Cockpit::Closed, p);
    double best = 1e30;
    for (int run = 0; run < kTimings; ++run) {
        Mixer mixer(48, 8);
        if (engine) {
            const EngineSound e = engine_sound(PlaneId::Hurricane1, Outfit{});
            const auto& spec = kit.engines[static_cast<std::size_t>(e.family)];
            if (spec) {
                VoiceParams v;
                v.muffle_hz = p.sim_own_canopy_hz;
                v.model[0] = {e.rpm * kUnity, kUnity, 0, 150, true};
                const EngineRow row = engine_row(e);
                (void)mixer.play_engine(build_engine(*spec, row), row, 1, {1, 2}, v);
            }
        }
        std::vector<VoiceId> firing;
        for (int g = 0; guns && g < 9; ++g) {
            const auto n = static_cast<float>(g);
            VoiceParams v = g == 0 ? own_guns_heard(kSim, Cockpit::Closed, p)
                                   : outside_guns_heard(100.0f + 60.0f * n, canopy, p);
            v.pitch = g == 0 ? 1.0f : 0.8f + 0.05f * n;
            std::array<GunSlotPlay, kMaxGunSlots> slots =
                g == 0 ? own_slots(busy, kSim, p) : outside_slots(busy);
            std::array<std::uint32_t, kMaxGunSlots> seeds{};
            for (int s = 0; s < busy.count; ++s) {
                const auto i = static_cast<std::size_t>(s);
                slots[i].tables = tables_for(kit, busy.slot[i]);
                seeds[i] = gun_seed(g, s);
            }
            firing.push_back(mixer.play_guns(slots, busy.count, seeds,
                                             g == 0 ? gun_params_of(p) : outside_gun_params(p), v));
        }
        std::vector<VoiceId> struck;
        for (int h = 0; h < streams; ++h) {
            const auto n = static_cast<float>(h);
            VoiceParams v = h == 0
                                ? hits_on_you_heard(kSim, p)
                                : outside_hits_heard(HitsBy::Others, 100.0f + 60.0f * n, canopy, p);
            v.pitch = h == 0 ? 1.0f : 0.8f + 0.05f * n;
            struck.push_back(mixer.play_hits(&kit.hits, gun_params_of(p),
                                             h == 0 ? hits_on_you_body(kSim) : HitBody::Air, h == 0,
                                             v));
        }
        std::array<std::int16_t, 2 * kTick> stereo{};
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        for (int t = 0; t < kTicks; ++t) {
            for (const VoiceId id : firing) {
                mixer.fire(id, rounds_at(busy, t));
            }
            for (const VoiceId id : struck) {
                // 60 armoured hits a second, two sounds each: every playhead busy.
                std::array<HitShot, 2> shots{};
                const int n = hit_shots(Calibre::Rifle, HitSurface::Metal, true, t % kHitVariants,
                                        t % 2 == 0 ? kUnity / 2 : -kUnity / 2, 0, kTick, shots);
                for (int l = 0; l < n; ++l) {
                    mixer.hit(id, shots[static_cast<std::size_t>(l)]);
                }
            }
            mixer.mix(stereo.data(), kTick);
        }
        best = std::min(best, static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                  static_cast<double>(SDL_GetPerformanceFrequency()));
    }
    return 100.0 * best / (kTicks / 60.0);
}

// A hit's table against its own rise (decided 45): the most any sample of its first 0.6 ms x s
// stands at, as a share of what's allowed there, twice a smooth rise to its peak (what's rising
// under it may be louder than what follows). Far past 1 if it doesn't start and end at nothing.
double over_its_rise(const std::int16_t* s, int length, Calibre c) {
    int peak = 1;
    for (int i = 0; i < length; ++i) {
        peak = std::max(peak, std::abs(static_cast<int>(s[i])));
    }
    const double up = 0.0006 * kRate * std::cbrt(hit_round(c).blow_j() / 3000.0);
    double most = 0.0;
    for (int i = 0; i < std::min(length, static_cast<int>(up)); ++i) {
        const double w = i / up;
        const double allowed = 2.0 * peak * (3.0 * w * w - 2.0 * w * w * w) + 1.0;
        most = std::max(most, std::abs(static_cast<double>(s[i])) / allowed);
    }
    return s[0] == 0 && s[length - 1] == 0 ? most : 1e9;
}

// Fired by a cannon: a shell, or solid shot.
bool is_shell(Calibre c) noexcept {
    return c != Calibre::Rifle && c != Calibre::Heavy;
}

std::string mode_word(HearMode m) {
    return m == HearMode::Simulation ? "SIMULATION" : "ARCADE";
}
std::string suffix(HearMode m) {
    return m == HearMode::Simulation ? "-sim" : "";
}
constexpr std::array<HearMode, 2> kModes{HearMode::Arcade, HearMode::Simulation};
constexpr int kYoursTicks = 7 * kSecond;

} // namespace

int save_hit_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const auto saved = [&result](bool ok) { result |= ok ? 0 : 1; };
    const SoundParams p;
    const Kit kit = make_kit(base, p);
    const Uint64 from = SDL_GetTicksNS();
    const HitTables timed = build_hit_tables(gun_params_of(p).level_spread);
    numbers +=
        "\nhit tables (the game's, #408 build plan D): " + std::to_string(timed.sounds.size()) +
        " hits, " + fixed(static_cast<double>(timed.samples.size()) * 2.0 / 1e6, 1) +
        " MB, built in " + fixed(static_cast<double>(SDL_GetTicksNS() - from) / 1e6, 0) + " ms\n";

    double loudest = kSilentDb;
    std::string loudest_id;
    // One render: its line, its picture and its WAV.
    const auto keep = [&](const std::string& name, const std::string& title,
                          const std::string& what, const Samples& samples,
                          const std::string& more = {}) {
        const SoundNumbers n = sound_numbers(samples);
        numbers += numbers_line(name, n, what) + more + "\n";
        saved(save_sound(folder, name, title, samples, n));
        if (n.peak_db > loudest) {
            loudest = n.peak_db;
            loudest_id = name;
        }
    };

    // ---- Every calibre on every surface, on you in ARCADE ----
    std::vector<HitRow> rows;
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            const auto calibre = static_cast<Calibre>(c);
            const auto surface = static_cast<HitSurface>(s);
            const OneHit o = render_hit(kit, p, calibre, surface, false);
            HitRow r = measure(one_hit(o.samples, 0));
            r.level = hit_level(o.samples);
            r.lines = middle(o.samples, [](const Samples& h) { return lines_share(h, 0.01); });
            r.dies = middle(o.samples, fallen_ms);
            r.calibre = calibre;
            r.surface = surface;
            r.energy_kj = hit_round(calibre).energy_j() / 1000.0;
            r.run_rms = rms_db(o.samples, samples_at(kRunTick), samples_at(kRunTick + kSecond));
            rows.push_back(r);
            const GunType gun = usual_gun(calibre);
            keep(std::string("hit-") + calibre_word(calibre) + "-" + surface_word(surface),
                 upper(std::string(calibre_word(calibre)) + " on " + surface_word(surface)) +
                     "  (HITS ON YOU, ARCADE)",
                 std::string("on you, ARCADE: ") +
                     (surface == HitSurface::Armour ? "armour under metal skin, " : "") +
                     "five variants, then a second of a " + gun_type_id(gun) + ", " +
                     std::to_string(gun_sheet_rpm(gun)) + " a minute",
                 o.samples,
                 "  hits " + std::to_string(o.stats.landed) + ", faded for a newer one " +
                     std::to_string(o.stats.cut));
        }
    }
    const OneHit plate = render_hit(kit, p, Calibre::Cannon20, HitSurface::Armour, true);
    const double trace_hz = ringing(one_hit(plate.samples, 0), 0.05).hz;
    keep("hit-armour-ping", "20 MM ON ARMOUR PLATE ALONE",
         "on you, ARCADE: a 20 mm on the plate alone, five variants", plate.samples,
         "  its trace of ring " + fixed(trace_hz, 0) + " Hz");

    // ---- Hits in flight ----
    for (const PlaneId plane : {PlaneId::Hurricane1, PlaneId::Spitfire9, PlaneId::Mosquito6}) {
        for (const HearMode mode : kModes) {
            OnYou o;
            o.plane = plane;
            keep("hits-on-you-" + std::string(plane_type(plane).id) + suffix(mode),
                 upper(std::string(plane_type(plane).name)) + "  (HITS ON YOU, " + mode_word(mode) +
                     ")",
                 mode_word(mode) +
                     ": your engine at full throttle; rifle rounds from 0.5 s, 20 mm from 5.5 s, a "
                     "second each on the fuselage, engine, left wing, tail and armoured pilot",
                 render_on_you(kit, p, o, mode, kEngine | kHits));
        }
    }
    constexpr Shooting kBrownings{PlaneId::Hurricane1, PlaneId::Bf109E3, 300.0f};
    constexpr Shooting kHispanos{PlaneId::Tempest5, PlaneId::Bf109E3, 300.0f};
    for (const HearMode mode : kModes) {
        keep("hits-yours" + suffix(mode),
             "EIGHT BROWNINGS ON A BF 109E  (YOUR HITS, " + mode_word(mode) + ")",
             mode_word(mode) +
                 ": your eight Brownings in bursts at a Bf 109E 300 u ahead, two in five hitting",
             render_yours(kit, p, kBrownings, mode, kGuns | kHits, kYoursTicks));
        keep("hits-yours-cannon" + suffix(mode),
             "FOUR HISPANOS ON A BF 109E  (YOUR HITS, " + mode_word(mode) + ")",
             mode_word(mode) + ": a Tempest V's four Hispanos the same way, two in five hitting",
             render_yours(kit, p, kHispanos, mode, kGuns | kHits, kYoursTicks));
        keep("hits-others" + suffix(mode),
             "A FIGHT 400 U OFF, THEN 1,200  (" + mode_word(mode) + ")",
             mode_word(mode) + ": others' guns and hits 400 u off, from 4 s 1,200 u: a Spitfire I "
                               "on a Bf 109E, then a Bf 109E on a Hurricane I",
             render_others(kit, p, mode, kGuns | kHits));
    }

    // ---- Each hit's measures ----
    std::vector<HitRow> by_energy = rows;
    std::stable_sort(by_energy.begin(), by_energy.end(), [](const HitRow& a, const HitRow& b) {
        return a.surface != b.surface ? a.surface < b.surface : a.energy_kj < b.energy_kj;
    });
    numbers +=
        "\nhit measures (each surface by the round's energy, its burst's included; as "
        "played on you in ARCADE, the first variant alone, but its level all five's energy and its "
        "five lines' share, over 300 Hz, the middle one's; armour under metal skin)\n";
    numbers += "  " + pad_to("surface", 9) + pad_to("calibre", 11) + pad_to("energy", 11) +
               pad_to("peak", 12) + pad_to("rms", 12) + pad_to("level", 12) +
               pad_to("down 40 dB", 12) + pad_to("under 200 Hz", 14) + pad_to("200-800", 10) +
               pad_to("over 1 kHz", 12) + pad_to("ringing", 9) + pad_to("ring", 9) +
               pad_to("five lines", 12) + "a second of hits\n";
    for (const HitRow& r : by_energy) {
        numbers += "  " + pad_to(surface_word(r.surface), 9) + pad_to(calibre_word(r.calibre), 11) +
                   pad_to(fixed(r.energy_kj, 1) + " kJ", 11) +
                   pad_to(fixed(r.peak, 1) + " dBFS", 12) + pad_to(fixed(r.rms, 1) + " dBFS", 12) +
                   pad_to(fixed(r.level, 1) + " dBFS", 12) +
                   pad_to(fixed(r.fallen, 0) + " ms", 12) + pad_to(fixed(r.low, 1) + " dB", 14) +
                   pad_to(fixed(r.body, 1) + " dB", 10) + pad_to(fixed(r.high, 1) + " dB", 12) +
                   pad_to(fixed(r.ring.db, 1) + " dB", 9) + pad_to(fixed(r.ring.hz, 0) + " Hz", 9) +
                   pad_to(fixed(100.0 * r.lines, 0) + "%", 12) + fixed(r.run_rms, 1) + " dBFS\n";
    }

    // ---- How loud the hits are, against your guns and your engine ----
    numbers += "\nhits' loudness (sound.hits_on_you " + fixed(p.hits_on_you, 2) + ", your_hits " +
               fixed(p.your_hits, 2) + ", other_hits " + fixed(p.other_hits, 2) +
               "), RMS while they land, against your eight Brownings firing and your engine at "
               "full throttle (" +
               fixed(kBedDb, 1) + " dBFS in ARCADE, " + fixed(kSimEngineDb, 1) +
               " in SIMULATION)\n";
    for (const HearMode mode : kModes) {
        const double own = rms_db(render_yours(kit, p, kBrownings, mode, kGuns, kYoursTicks),
                                  samples_at(30), samples_at(90));
        const double engine = mode == HearMode::Simulation ? kSimEngineDb : kBedDb;
        numbers += "  " + mode_word(mode) + ": your eight Brownings " + fixed(own, 1) + " dBFS\n";
        const auto say = [&](const std::string& what, const Samples& s, int at, int ticks) {
            const double level = rms_db(s, samples_at(at), samples_at(at + ticks));
            numbers += "    " + pad_to(what, 60) + pad_to(fixed(level, 1) + " dBFS", 12) +
                       pad_to(signed_db(level - own), 9) + " against your guns, " +
                       signed_db(level - engine) + " against your engine\n";
        };
        const OnYou o;
        const Samples on_you = render_on_you(kit, p, o, mode, kHits);
        constexpr std::array<const char*, 5> kWhere{"fuselage (fabric)", "engine", "wing (metal)",
                                                    "tail (fabric)", "pilot (armour over fabric)"};
        for (int g = 0; g < 10; ++g) {
            say(std::string("on you, ") + (g < 5 ? "12 rifle rounds" : "5 20 mm") + " a second, " +
                    kWhere[static_cast<std::size_t>(g % 5)],
                on_you, kOnYouFirst + g * o.group, kOnYouHeld);
        }
        for (const Shooting& s : {kBrownings, kHispanos}) {
            say(s.from == PlaneId::Hurricane1 ? "yours, eight Brownings' (61 a second), 300 u off"
                                              : "yours, four Hispanos' (17 a second), 300 u off",
                render_yours(kit, p, s, mode, kHits, kYoursTicks), 30 + flight_ticks(kit, s), 60);
        }
        const Samples others = render_others(kit, p, mode, kHits);
        for (std::size_t d = 0; d < kOthersAt.size(); ++d) {
            say("others', eight Brownings', " + fixed(kOthersAt[d], 0) + " u off", others,
                static_cast<int>(d) * kOthersTurn + 50, 50);
        }
    }

    // ---- What they cost ----
    const double idle = cost_percent(kit, p, false, false, 0);
    const double one = cost_percent(kit, p, false, false, 1) - idle;
    const double seven = cost_percent(kit, p, false, false, 7) - idle;
    const double fight = cost_percent(kit, p, false, true, 7) - idle;
    const double with_engine = cost_percent(kit, p, true, true, 7) - idle;
    numbers +=
        "\nhit streams' cost (timed, this machine; every playhead busy, SIMULATION, less the "
        "mixer's own " +
        fixed(idle, 3) + "%): the hits on you " + fixed(one, 3) + "%, with 6 others' " +
        fixed(seven, 3) + "%; with your guns and 8 others' at the busiest fit " + fixed(fight, 2) +
        "%; and your engine " + fixed(with_engine, 2) + "%\n";

    // ---- The guards ----
    std::string wrong_order;
    std::string wrong_ring;
    const auto list = [](std::string& to, const std::string& what) {
        to += (to.empty() ? "" : ", ") + what;
    };
    for (const HitRow& a : rows) {
        for (const HitRow& b : rows) {
            if (a.surface == b.surface && a.energy_kj > b.energy_kj * (1.0 + kOrderTie) &&
                !(a.level > b.level)) {
                list(wrong_order, std::string(calibre_word(a.calibre)) + " under " +
                                      calibre_word(b.calibre) + " on " + surface_word(a.surface));
            }
            if (a.calibre == b.calibre && a.surface == HitSurface::Fabric &&
                b.surface == HitSurface::Metal) {
                // (by its five lines' share; a bullet's snap is over too soon to have any: it dies
                // sooner)
                const bool less = is_shell(a.calibre) ? a.lines < b.lines : a.dies < b.dies;
                if (!less) {
                    list(wrong_ring, calibre_word(a.calibre));
                }
            }
        }
    }
    std::string wrong_lines;
    double most_metal = 0.0;
    double most_armour = 0.0;
    double mine_shell = 0.0; // the MK 108's on armour: its boom's own lines lead, not the plate's
    for (const HitRow& r : rows) {
        const bool metal = r.surface == HitSurface::Metal;
        if (!metal && r.surface != HitSurface::Armour) {
            continue;
        }
        if (!metal && r.calibre == Calibre::Cannon30) {
            mine_shell = r.lines;
            continue;
        }
        double& most = metal ? most_metal : most_armour;
        most = std::max(most, r.lines);
        if (r.lines > (metal ? kMaxLinesMetal : kMaxLinesArmour)) {
            list(wrong_lines,
                 std::string(calibre_word(r.calibre)) + " on " + surface_word(r.surface));
        }
    }
    double most_over = 0.0;
    std::string most_over_id;
    double most_step = 0.0;
    std::string most_step_id;
    double late_step = 0.0;    // the most from 30 ms on
    double top_db = kSilentDb; // the most over 6 kHz, against the whole
    for (int c = 0; c < kCalibres; ++c) {
        for (int s = 0; s < kHitSurfaces; ++s) {
            for (int v = 0; v < kHitVariants; ++v) {
                const auto calibre = static_cast<Calibre>(c);
                const auto surface = static_cast<HitSurface>(s);
                const HitTables::Sound& t = *kit.hits.find(c, s, v);
                const std::int16_t* at = kit.hits.at(t);
                const std::string id = std::string(calibre_word(calibre)) + " on " +
                                       surface_word(surface) + ", variant " + std::to_string(v + 1);
                const double over = over_its_rise(at, t.length, calibre);
                if (over > most_over) {
                    most_over = over;
                    most_over_id = id;
                }
                const Samples whole(at, at + t.length);
                const double step = biggest_step(whole);
                late_step = std::max(late_step, biggest_step(whole, kLateSamples));
                if (step > most_step) {
                    most_step = step;
                    most_step_id = id;
                }
                // (quiet before it, as measure has it)
                Samples led(4096, 0);
                led.insert(led.end(), at, at + t.length);
                top_db = std::max(top_db, band_share_db(led, 6000.0, kRate / 2.0 + 1.0));
            }
        }
    }
    const bool peak_ok = loudest < kMaxPeakDb;
    const bool order_ok = wrong_order.empty();
    const bool ring_ok = wrong_ring.empty();
    const bool lines_ok = wrong_lines.empty();
    const bool tick_ok = most_step <= kMaxStep && late_step <= kMaxLateStep && top_db <= kMostTopDb;
    const bool rise_ok = most_over <= 1.0;
    const auto pass = [](bool ok) { return std::string(ok ? "pass" : "FAIL"); };
    numbers += "hits' guards (#408 build plan D)\n";
    numbers += "  the loudest of these renders under -1 dBFS: " + pass(peak_ok) + " (" +
               loudest_id + ", " + fixed(loudest, 1) + " dBFS)\n";
    numbers += "  on every surface the calibres rise in level in their energies' order (within " +
               fixed(100.0 * kOrderTie, 0) + "% may fall either way): " + pass(order_ok) +
               (order_ok ? std::string() : " (" + wrong_order + ")") + "\n";
    numbers +=
        "  fabric rings less than metal, calibre by calibre (a shell's by its five lines' share; a "
        "bullet's snap dies sooner): " +
        pass(ring_ok) + (ring_ok ? std::string() : " (" + wrong_ring + ")") + "\n";
    numbers += "  dry, not a cartoon's clang: five lines hold at most " +
               fixed(100.0 * kMaxLinesMetal, 0) + "% of what's over 300 Hz on metal, " +
               fixed(100.0 * kMaxLinesArmour, 0) +
               "% on armour (the middle one of five): " + pass(lines_ok) +
               (lines_ok ? std::string() : " (" + wrong_lines + ")") + " (the most " +
               fixed(100.0 * most_metal, 0) + "% and " + fixed(100.0 * most_armour, 0) +
               "%; not held to it, the mine shell on armour, " + fixed(100.0 * mine_shell, 0) +
               "%, whose own boom leads)\n";
    numbers += "  no hit ticks: none steps more than " + fixed(100.0 * kMaxStep, 0) +
               "% of its peak between two samples, or " + fixed(100.0 * kMaxLateStep, 0) +
               "% from 30 ms on, and over 6 kHz each is at least " + fixed(-kMostTopDb, 0) +
               " dB under the whole: " + pass(tick_ok) + " (the most " +
               fixed(100.0 * most_step, 0) + "%, " + most_step_id + "; " +
               fixed(100.0 * late_step, 0) + "%; " + fixed(-top_db, 1) + " dB)\n";
    numbers +=
        "  no hit starts faster than its rise allows, and each ends at nothing: " + pass(rise_ok) +
        " (the nearest " + most_over_id + ", " + fixed(100.0 * most_over, 0) + "% of it)\n";
    numbers += std::string("  a hit stream under 0.2% of a core (timed, this machine): ") +
               (one < kMaxStreamPercent ? "pass" : "OVER") + " (" + fixed(one, 3) + "%)\n";
    numbers += std::string("  a 16-plane fight's guns and hits, all at their busiest, under 3% of "
                           "a core (timed, this machine): ") +
               (fight < kMaxFightPercent ? "pass" : "OVER") + " (" + fixed(fight, 2) + "%)\n";
    if (!(peak_ok && order_ok && ring_ok && lines_ok && tick_ok && rise_ok)) {
        result = 1;
    }
    SDL_Log("hit sheet: %zu hits; peak %s, order %s, ringing %s, lines %s, ticks %s, rise %s; a "
            "stream "
            "%.3f%%, a fight's guns and hits %.2f%%",
            rows.size(), peak_ok ? "pass" : "FAIL", order_ok ? "pass" : "FAIL",
            ring_ok ? "pass" : "FAIL", lines_ok ? "pass" : "FAIL", tick_ok ? "pass" : "FAIL",
            rise_ok ? "pass" : "FAIL", one, fight);
    return result;
}

} // namespace wof::game
