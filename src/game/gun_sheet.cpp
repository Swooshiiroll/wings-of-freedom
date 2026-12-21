#include "game/gun_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/engine_sound.hpp"
#include "core/gun_model.hpp"
#include "core/gun_spec.hpp"
#include "core/sound_recipe.hpp"
#include "core/sound_sheet.hpp"
#include "core/sound_space.hpp"
#include "core/synth.hpp"
#include "game/asset_path.hpp"

namespace wof::game {
namespace {

constexpr std::string_view kGunSpecs = "sound/guns";
constexpr int kRate = kSampleRate;
// Room after the trigger's let go for the last shots to ring out.
constexpr int kTail = kMaxGunTableSamples;
// A single shot's WAV: 50 ms of quiet, the shot, quiet to 0.4 s.
constexpr int kSingleLead = kRate / 20;
constexpr int kSingleSamples = kRate * 2 / 5;
// Each render is timed this many times, the fastest kept (a busy machine's hiccups left out).
constexpr int kTimings = 3;
// The spec's automatic guards (design/sound_guns.md, Validation).
constexpr double kMaxPulseError = 0.02;
constexpr double kMaxFitPeakDb = -1.0;
constexpr double kMaxCostPercent = 0.4;
// Your engine's bed in ARCADE, as the spec reckons it (-19.5 dBFS RMS at own_engine 0.4), and how
// far over it an eight-Browning burst should sit (12-18 dB): shown, not a guard of this step.
constexpr double kBedDb = -27.5;
// The chip-style burst (decided 10): the draft's crack (assets/sound/draft-gun-burst.txt) at the
// Browning's rate, its rumble under it.
constexpr std::string_view kChipCrack = "sound 1\n"
                                        "length 0.06\n"
                                        "voice noise\n"
                                        "  pitch 12000\n"
                                        "  filter lowpass 3500\n"
                                        "  filter highpass 150\n"
                                        "  envelope decay 0.05 sustain 0\n"
                                        "  gain 0.7\n";
constexpr std::string_view kChipRumble = "sound 1\n"
                                         "length 1.8\n"
                                         "voice noise\n"
                                         "  pitch 3000\n"
                                         "  filter lowpass 500\n"
                                         "  envelope attack 0.02 release 0.3\n"
                                         "  gain 0.35\n";

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](char c) {
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    });
    return s;
}

std::string pad_to(std::string s, std::size_t width) {
    if (s.size() < width) {
        s.append(width - s.size(), ' ');
    }
    return s;
}

std::optional<std::string> read_text(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

bool save_picture(const Canvas& picture, const std::string& path) {
    std::vector<Colour> pixels = picture.pixels();
    SDL_Surface* s =
        SDL_CreateSurfaceFrom(picture.width(), picture.height(), SDL_PIXELFORMAT_ARGB8888,
                              pixels.data(), picture.width() * 4);
    const bool ok = s != nullptr && SDL_SavePNG(s, path.c_str());
    if (!ok) {
        SDL_Log("saving %s failed: %s", path.c_str(), SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok;
}

// The WAV and the picture of `samples` as NAME.wav and NAME.png; false if either didn't save.
bool save_sound(const std::string& folder, const std::string& name, const std::string& title,
                const std::vector<std::int16_t>& samples, const SoundNumbers& n) {
    bool ok = true;
    const std::vector<std::uint8_t> wav = wav_bytes(samples);
    const std::string wav_path = folder + name + ".wav";
    if (!SDL_SaveFile(wav_path.c_str(), wav.data(), wav.size())) {
        SDL_Log("saving %s failed: %s", wav_path.c_str(), SDL_GetError());
        ok = false;
    }
    return save_picture(sound_picture(title, samples, n), folder + name + ".png") && ok;
}

// The RMS (dBFS) of samples [from, to).
double rms_db(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    to = std::min(to, s.size());
    if (to <= from) {
        return kSilentDb;
    }
    double sum = 0.0;
    for (std::size_t i = from; i < to; ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    const double rms = std::sqrt(sum / static_cast<double>(to - from));
    return rms > 0.0 ? 20.0 * std::log10(rms / 32768.0) : kSilentDb;
}

// A render of the player (render_guns), timed: the fastest of kTimings, as a share of a core.
struct Timed {
    std::vector<std::int16_t> samples;
    std::int64_t shots = 0;
    std::int64_t dropped = 0;
    double percent = 0.0;
};
Timed render_timed(const std::array<GunSlotPlay, kMaxGunSlots>& slots, int count,
                   std::string_view who, int held) {
    Timed t;
    double best = 1e30;
    for (int k = 0; k < kTimings; ++k) {
        const std::uint64_t t0 = SDL_GetPerformanceCounter();
        t.samples =
            render_guns(slots, count, who, held, held + kTail, false, {}, &t.shots, &t.dropped);
        const double took = static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                            static_cast<double>(SDL_GetPerformanceFrequency());
        best = std::min(best, took);
    }
    const double seconds = static_cast<double>(std::max<std::size_t>(1, t.samples.size())) / kRate;
    t.percent = 100.0 * best / seconds;
    return t;
}

// The report's centre (design/sound_guns.md, Validation): each variant's outside table (the report
// alone) measured on its own, the variants' mean (so their ±1 dB doesn't weigh one over another).
double report_centre_hz(const GunTables& t) {
    double sum = 0.0;
    for (int v = 0; v < t.variants; ++v) {
        const std::int16_t* r = t.table(GunMix::Outside, v);
        sum += shot_centre_hz(std::vector<std::int16_t>(r, r + t.length),
                              static_cast<std::size_t>(t.pre));
    }
    return t.variants > 0 ? sum / t.variants : 0.0;
}

// Samples times a Q16 gain.
void scale(std::vector<std::int16_t>& s, std::int64_t gain) {
    for (std::int16_t& v : s) {
        v = saturate16((v * gain) >> 16);
    }
}

// One gun's row and one fit's in the measures' table.
struct GunRow {
    std::string id;
    std::int32_t energy_j = 0;
    std::int32_t rpm = 0;
    double pulse = 0.0;
    double peak = 0.0;
    double rms = 0.0;
    double centre = 0.0;
    double cost = 0.0;
};
struct FitRow {
    std::string id;
    double shots_a_second = 0.0;
    double peak = 0.0;
    double rms = 0.0;
    double firing_rms = 0.0;
    double sim_peak = 0.0;
    double sim_rms = 0.0;
    double cost = 0.0;
    std::int64_t dropped = 0;
};

} // namespace

int save_gun_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const GunSpecSource source = [&base](std::string_view id) {
        return read_text(asset_file(base, kGunSpecs, std::string(id) + ".txt"));
    };
    // The specs: each of the five, read once.
    std::map<std::string, GunSoundSpec> specs;
    for (const GunSheetGun& g : kGunSheetGuns) {
        const std::string path = asset_file(base, kGunSpecs, std::string(g.id) + ".txt");
        const std::optional<std::string> text = read_text(path);
        if (!text) {
            std::fprintf(stderr, "%s: can't read it\n", path.c_str());
            numbers += std::string("gun-") + g.id + "  NOT RENDERED: can't read " + path + "\n";
            result = 1;
            continue;
        }
        const GunSpecParse parse = parse_gun_spec(*text, source);
        if (!parse.ok()) {
            for (const RecipeError& err : parse.errors) {
                std::fprintf(stderr, "%s:%d: %s\n", path.c_str(), err.line, err.message.c_str());
            }
            numbers += std::string("gun-") + g.id + "  MISTAKES, not rendered (" + path + ")\n";
            result = 1;
            continue;
        }
        specs.emplace(g.id, parse.spec);
    }
    // Each gun's tables at each rate a render plays it at (std::map: they stay put).
    std::map<std::string, GunTables> tables;
    const auto tables_of = [&specs, &tables](const std::string& id,
                                             std::int32_t rpm) -> const GunTables* {
        const auto spec = specs.find(id);
        if (spec == specs.end()) {
            return nullptr;
        }
        const std::string key = id + "@" + std::to_string(rpm);
        auto it = tables.find(key);
        if (it == tables.end()) {
            it = tables.emplace(key, build_gun_tables(spec->second, id, rpm)).first;
        }
        return &it->second;
    };
    const SoundParams params;
    const std::int64_t outside_gain =
        std::lround(sound_gain(SoundPoint{}, SoundPoint{400.0f, 0.0f, 0.0f}, params) * kUnity);

    // ---- The five guns ----
    std::vector<GunRow> gun_rows;
    for (const GunSheetGun& g : kGunSheetGuns) {
        const GunTables* t = tables_of(g.id, g.rpm);
        if (t == nullptr) {
            continue;
        }
        const GunSoundSpec& spec = specs.at(g.id);
        const std::string id = g.id;
        const std::string says = upper(spec.name);
        // One shot, close.
        std::vector<std::int16_t> single(static_cast<std::size_t>(kSingleSamples), 0);
        const std::int16_t* shot = t->table(GunMix::Close, 0);
        for (int i = 0; i < t->length && kSingleLead + i < kSingleSamples; ++i) {
            single[static_cast<std::size_t>(kSingleLead + i)] = shot[i];
        }
        const SoundNumbers sn = sound_numbers(single);
        numbers +=
            numbers_line("gun-" + id + "-single", sn, "one shot, close (variant 0, from 50 ms)") +
            "  report " + fixed(t->report_mhz / 1000.0, 0) + " Hz, ring " +
            fixed(t->ring_mhz / 1000.0, 0) + " Hz, knock " + fixed(t->knock_mhz / 1000.0, 0) +
            " Hz\n";
        result |=
            save_sound(folder, "gun-" + id + "-single", says + "  (ONE SHOT, CLOSE)", single, sn)
                ? 0
                : 1;
        // One gun firing 1.5 s, close.
        const std::array<GunSlotPlay, kMaxGunSlots> yours{{{t, GunMix::Close, g.rpm, 1}}};
        const Timed burst = render_timed(yours, 1, id, kGunBurstSamples);
        const SoundNumbers bn = sound_numbers(burst.samples);
        const double pulse = shot_rate_hz(burst.samples);
        const double rate = g.rpm / 60.0;
        numbers += numbers_line("gun-" + id + "-burst", bn,
                                "one gun, " + std::to_string(g.rpm) + " a minute, 1.5 s, close") +
                   "  shots " + std::to_string(burst.shots) + "  pulse " + fixed(pulse, 2) +
                   " a second (game " + fixed(rate, 2) + ", " +
                   fixed(100.0 * (pulse / rate - 1.0), 2) + "%)  voice " + fixed(burst.percent, 4) +
                   "% of a core\n";
        result |= save_sound(folder, "gun-" + id + "-burst",
                             says + "  (" + std::to_string(g.rpm) + " A MINUTE, 1.5 S, CLOSE)",
                             burst.samples, bn)
                      ? 0
                      : 1;
        // The same burst from 400 u away: the outside mix at its distance's gain (no air
        // low-pass yet at 400 u: it opens at falloff_u, Q8).
        const std::array<GunSlotPlay, kMaxGunSlots> theirs{{{t, GunMix::Outside, g.rpm, 1}}};
        std::vector<std::int16_t> outside =
            render_guns(theirs, 1, id, kGunBurstSamples, kGunBurstSamples + kTail, false);
        scale(outside, outside_gain);
        const SoundNumbers on = sound_numbers(outside);
        const double centre = report_centre_hz(*t);
        numbers += numbers_line("gun-" + id + "-outside", on,
                                "the burst at 400 u, outside (gain " +
                                    fixed(static_cast<double>(outside_gain) / kUnity, 2) + ")") +
                   "  report centre " + fixed(centre, 0) + " Hz\n";
        result |= save_sound(folder, "gun-" + id + "-outside", says + "  (THE BURST AT 400 U)",
                             outside, on)
                      ? 0
                      : 1;
        gun_rows.push_back(
            {id, spec.energy_j, g.rpm, pulse, bn.peak_db, bn.rms_db, centre, burst.percent});
    }

    // ---- The five fits ----
    std::vector<FitRow> fit_rows;
    for (const GunSheetFit& f : kGunSheetFits) {
        std::array<const GunTables*, kMaxGunSlots> tabs{};
        bool all = true;
        double shots_a_minute = 0.0;
        std::string stand_ins;
        for (int s = 0; s < f.slots; ++s) {
            const GunSheetSlot& slot = f.slot[static_cast<std::size_t>(s)];
            tabs[static_cast<std::size_t>(s)] = tables_of(slot.gun, slot.rpm);
            all = all && tabs[static_cast<std::size_t>(s)] != nullptr;
            shots_a_minute += static_cast<double>(slot.rpm) * slot.guns;
            if (slot.stands_for != nullptr &&
                stand_ins.find(slot.stands_for) == std::string::npos) {
                stand_ins += std::string(stand_ins.empty() ? "" : ", ") + slot.stands_for +
                             " played as " + slot.gun;
            }
        }
        const std::string name = std::string("gun-") + f.id;
        if (!all) {
            numbers += name + "  NOT RENDERED: a gun's spec has mistakes or is missing\n";
            result = 1;
            continue;
        }
        const std::string note = stand_ins.empty() ? "" : " (" + stand_ins + " until its spec)";
        const Timed fit = render_timed(sheet_slots(f, tabs, false), f.slots, f.id, kGunFitSamples);
        const SoundNumbers fn = sound_numbers(fit.samples);
        const double firing = rms_db(fit.samples, kRate / 10, kGunFitSamples);
        numbers += numbers_line(name, fn, "ARCADE, close, firing 3 s" + note) + "  shots " +
                   std::to_string(fit.shots) + " (" + fixed(shots_a_minute / 60.0, 1) +
                   " a second), dropped " + std::to_string(fit.dropped) + "  rms while firing " +
                   fixed(firing, 1) + " dBFS  voice " + fixed(fit.percent, 4) + "% of a core\n";
        result |=
            save_sound(folder, name, std::string(f.says) + "  (ARCADE: CLOSE)", fit.samples, fn)
                ? 0
                : 1;
        // SIMULATION: each slot's cockpit mix, through your own engine's canopy muffle (a
        // low-pass, as the mixer's), at sim_own_guns 1.0 (decided 24).
        std::vector<std::int16_t> sim = render_guns(sheet_slots(f, tabs, true), f.slots, f.id,
                                                    kGunFitSamples, kGunFitSamples + kTail, false);
        const Muffle muffle = own_engine_muffle(HearMode::Simulation, cockpit_of(f.plane), params);
        Svf cut;
        cut.set_cutoff(static_cast<std::int32_t>(std::lround(muffle.hz * 1000.0f)));
        for (std::int16_t& v : sim) {
            v = saturate16(cut.low(v));
        }
        const SoundNumbers sim_n = sound_numbers(sim);
        numbers += numbers_line(name + "-sim", sim_n,
                                "SIMULATION, the cockpit mix through a " + fixed(muffle.hz, 0) +
                                    " Hz low-pass" + note) +
                   "\n";
        result |= save_sound(folder, name + "-sim",
                             std::string(f.says) + "  (SIMULATION: COCKPIT, " +
                                 fixed(muffle.hz, 0) + " HZ)",
                             sim, sim_n)
                      ? 0
                      : 1;
        fit_rows.push_back({f.id, shots_a_minute / 60.0, fn.peak_db, fn.rms_db, firing,
                            sim_n.peak_db, sim_n.rms_db, fit.percent, fit.dropped});
    }

    // ---- A chip-style Browning burst, to compare (decided 10) ----
    {
        const RecipeParse crack = parse_recipe(kChipCrack);
        const RecipeParse rumble = parse_recipe(kChipRumble);
        const auto browning = std::find_if(gun_rows.begin(), gun_rows.end(),
                                           [](const GunRow& r) { return r.id == "browning-303"; });
        if (crack.ok() && rumble.ok() && browning != gun_rows.end()) {
            const std::vector<std::int16_t> one = render(crack.recipe);
            std::vector<std::int32_t> mix(static_cast<std::size_t>(kGunBurstSamples + kTail / 2),
                                          0);
            const std::vector<std::int16_t> under = render(rumble.recipe);
            for (std::size_t i = 0; i < under.size() && i < mix.size(); ++i) {
                mix[i] += under[i];
            }
            // At 1,150 a minute from the start, as long as the burst.
            for (int k = 0;; ++k) {
                const auto at =
                    static_cast<std::size_t>(std::llround(k * 60.0 * kRate / browning->rpm));
                if (at >= static_cast<std::size_t>(kGunBurstSamples)) {
                    break;
                }
                for (std::size_t i = 0; i < one.size() && at + i < mix.size(); ++i) {
                    mix[at + i] += one[i];
                }
            }
            std::vector<std::int16_t> chip(mix.size());
            for (std::size_t i = 0; i < mix.size(); ++i) {
                chip[i] = saturate16(mix[i]);
            }
            // At the model's burst's loudness (RMS), so the two compare by their sound alone.
            const double chip_rms = rms_db(chip, 0, chip.size());
            const double gain = std::pow(10.0, (browning->rms - chip_rms) / 20.0);
            scale(chip, std::lround(gain * kUnity));
            const SoundNumbers cn = sound_numbers(chip);
            numbers += numbers_line("gun-browning-303-chip", cn,
                                    "chip style: the draft's crack at 1,150 a minute, 1.5 s, at "
                                    "the model burst's RMS") +
                       "\n";
            result |= save_sound(folder, "gun-browning-303-chip",
                                 "BROWNING .303, CHIP STYLE  (TO COMPARE: DECIDED 10)", chip, cn)
                          ? 0
                          : 1;
        }
    }

    // ---- The busiest fit there is: the WB 81 pods' 12 guns at 1,500 (MG 17s stand in) ----
    double busy_cost = 0.0;
    if (const GunTables* mg17 = tables_of("mg17", 1500); mg17 != nullptr) {
        const std::array<GunSlotPlay, kMaxGunSlots> busy{
            {{mg17, GunMix::Close, 1500, 6}, {mg17, GunMix::Close, 1500, 6}}};
        const Timed b = render_timed(busy, 2, "busy", kGunFitSamples);
        busy_cost = b.percent;
        numbers += "gun-busy  the WB 81 pods' 12 guns at 1,500 a minute (300 shots a second, MG 17 "
                   "tables for the MG 81's), 3 s: " +
                   std::to_string(b.shots) + " shots, dropped " + std::to_string(b.dropped) +
                   ", voice " + fixed(b.percent, 4) + "% of a core (not a WAV)\n";
    }
    // ---- The level budget's loudest: four Hispanos (a Typhoon's, a Spitfire Vc's) ----
    double four_peak = kSilentDb;
    if (const GunTables* hispano = tables_of("hispano-ii", 650); hispano != nullptr) {
        const GunSlotPlay one{hispano, GunMix::Close, 650, 1};
        const std::array<GunSlotPlay, kMaxGunSlots> four{{one, one, one, one}};
        const std::vector<std::int16_t> s =
            render_guns(four, 4, "four-hispanos", kGunFitSamples, kGunFitSamples + kTail, false);
        const SoundNumbers fn = sound_numbers(s);
        four_peak = fn.peak_db;
        numbers += "gun-four-hispanos  four Hispanos, 650 a minute each, close, 3 s: peak " +
                   fixed(fn.peak_db, 1) + " dBFS, rms " + fixed(fn.rms_db, 1) +
                   " dBFS (the level budget: about -3 dBFS peak; not a WAV)\n";
    }

    // ---- The measures and the guards (design/sound_guns.md, Validation) ----
    numbers += "\ngun measures (#408, build plan A)\n";
    numbers += "  " + pad_to("gun", 14) + pad_to("game rate", 22) + pad_to("pulse", 22) +
               pad_to("peak", 12) + pad_to("rms", 12) + pad_to("report centre", 15) + "voice\n";
    double worst_pulse = 0.0;
    std::string worst_pulse_id;
    for (const GunRow& r : gun_rows) {
        const double rate = r.rpm / 60.0;
        const double off = r.pulse / rate - 1.0;
        if (std::abs(off) >= std::abs(worst_pulse) || worst_pulse_id.empty()) {
            worst_pulse = off;
            worst_pulse_id = r.id;
        }
        numbers += "  " + pad_to(r.id, 14) +
                   pad_to(std::to_string(r.rpm) + " (" + fixed(rate, 2) + "/s)", 22) +
                   pad_to(fixed(r.pulse, 2) + "/s (" + fixed(100.0 * off, 2) + "%)", 22) +
                   pad_to(fixed(r.peak, 1) + " dBFS", 12) + pad_to(fixed(r.rms, 1) + " dBFS", 12) +
                   pad_to(fixed(r.centre, 0) + " Hz", 15) + fixed(r.cost, 4) + "% of a core\n";
    }
    numbers += "  " + pad_to("fit", 14) + pad_to("shots a second", 16) + pad_to("peak", 12) +
               pad_to("rms", 12) + pad_to("firing rms", 12) + pad_to("sim peak", 12) +
               pad_to("sim rms", 12) + "voice\n";
    const FitRow* loudest = nullptr;
    const FitRow* busiest = nullptr;
    for (const FitRow& r : fit_rows) {
        numbers += "  " + pad_to(r.id, 14) + pad_to(fixed(r.shots_a_second, 1), 16) +
                   pad_to(fixed(r.peak, 1) + " dBFS", 12) + pad_to(fixed(r.rms, 1) + " dBFS", 12) +
                   pad_to(fixed(r.firing_rms, 1) + " dBFS", 12) +
                   pad_to(fixed(r.sim_peak, 1) + " dBFS", 12) +
                   pad_to(fixed(r.sim_rms, 1) + " dBFS", 12) + fixed(r.cost, 4) + "% of a core\n";
        loudest = loudest == nullptr || r.peak > loudest->peak ? &r : loudest;
        busiest = busiest == nullptr || r.shots_a_second > busiest->shots_a_second ? &r : busiest;
    }
    // The guards.
    const bool pulse_ok = !gun_rows.empty() && std::abs(worst_pulse) < kMaxPulseError;
    std::vector<GunRow> by_energy = gun_rows;
    std::sort(by_energy.begin(), by_energy.end(),
              [](const GunRow& a, const GunRow& b) { return a.energy_j < b.energy_j; });
    bool order_ok = !by_energy.empty();
    std::string order;
    for (std::size_t i = 0; i < by_energy.size(); ++i) {
        order += (i > 0 ? " > " : "") + by_energy[i].id + " " + fixed(by_energy[i].centre, 0);
        if (i > 0 && !(by_energy[i].centre < by_energy[i - 1].centre)) {
            order_ok = false;
        }
    }
    const bool peak_ok = loudest != nullptr && loudest->peak < kMaxFitPeakDb;
    const bool cost_ok = busiest != nullptr && busiest->cost < kMaxCostPercent;
    numbers += "guards\n";
    numbers += std::string("  each gun's pulse within 2% of its game rate: ") +
               (pulse_ok ? "pass" : "FAIL") + " (furthest " + worst_pulse_id + ", " +
               fixed(100.0 * worst_pulse, 2) + "%)\n";
    numbers += std::string("  the report centres in the energies' order: ") +
               (order_ok ? "pass" : "FAIL") + " (" + order + " Hz)\n";
    numbers += std::string("  the loudest ARCADE fit under -1 dBFS: ") +
               (peak_ok ? "pass" : "FAIL") +
               (loudest != nullptr ? " (" + loudest->id + ", " + fixed(loudest->peak, 1) + " dBFS)"
                                   : std::string()) +
               "\n";
    numbers += std::string("  the busiest fit's voice under 0.4% of a core (timed, this "
                           "machine): ") +
               (cost_ok ? "pass" : "OVER") +
               (busiest != nullptr ? " (" + busiest->id + ", " + fixed(busiest->cost, 4) + "%)"
                                   : std::string()) +
               "; the WB 81 pods' 300 a second: " + fixed(busy_cost, 4) + "%\n";
    if (const auto hurricane = std::find_if(fit_rows.begin(), fit_rows.end(),
                                            [](const FitRow& r) { return r.id == "hurricane1-0"; });
        hurricane != fit_rows.end()) {
        numbers += "  (not this step's guard) eight Brownings over your engine's bed (the spec's " +
                   fixed(kBedDb, 1) + " dBFS RMS): " + fixed(hurricane->firing_rms - kBedDb, 1) +
                   " dB while firing (the spec's 12-18 dB)\n";
    }
    numbers += "  (the level budget, est.) four Hispanos peak " + fixed(four_peak, 1) +
               " dBFS (the spec's about -3 dBFS)\n";
    if (!pulse_ok || !order_ok || !peak_ok) {
        result = 1;
    }
    SDL_Log("gun sheet: %zu guns, %zu fits; pulse %s, order %s, peak %s, cost %s", gun_rows.size(),
            fit_rows.size(), pulse_ok ? "pass" : "FAIL", order_ok ? "pass" : "FAIL",
            peak_ok ? "pass" : "FAIL", cost_ok ? "pass" : "OVER");
    return result;
}

} // namespace wof::game
