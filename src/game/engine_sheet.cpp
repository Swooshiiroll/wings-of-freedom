#include "game/engine_sheet.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/engine_model.hpp"
#include "core/engine_sound.hpp"
#include "core/engine_spec.hpp"
#include "core/mixer.hpp"
#include "core/planes.hpp"
#include "core/sound_sheet.hpp"
#include "game/asset_path.hpp"

namespace wof::game {
namespace {

// The engine families on the model (design/sound_engine_model.md, Generic engines: build plan B),
// each as a plane and engine step of the game's table: its row (core/engine_sound.hpp, engine_row:
// its rated rpm, blades, reduction and prop diameter, decided 9).
struct SheetEngine {
    const char* family;
    PlaneId plane;
    int step;
};
constexpr std::array<SheetEngine, 11> kSheetEngines{{
    {"merlin", PlaneId::Spitfire1, 0},        // Merlin III, 3 blades: typical 3.28 m
    {"merlin-2stage", PlaneId::Spitfire9, 1}, // Merlin 66: Rotol, 10 ft 9 in
    {"db60x", PlaneId::Bf109G6, 0},           // DB 605A-1: VDM 9-12087, 3.0 m
    {"bmw801", PlaneId::Fw190A8, 0},          // BMW 801D-2: VDM, 3.3 m
    {"double-wasp", PlaneId::F6F3, 0},        // R-2800-10: Hamilton Standard, 13 ft 1 in
    {"double-wasp-turbo", PlaneId::P47D, 0},  // R-2800-63: Curtiss Electric, 12 ft 2 in
    {"kotobuki", PlaneId::Ki27b, 0},          // Ha-1b: 2 blades, 2.9 m
    {"sakae", PlaneId::A6M2, 0},              // Sakae 12: 3 blades, 2.9 m
    {"sakae-stacks", PlaneId::A6M5, 0},       // Sakae 21: 3 blades, 3.05 m
    {"ha109", PlaneId::Ki44, 0},              // Ha-109: 3 blades, 3.0 m
    {"homare", PlaneId::Ki84, 0},             // Ha-45-21: 4 blades, 3.05 m
}};

// What each is rendered at (design/sound_engine_model.md, The sheet's renders): its rpm (kIdle: the
// spec's idle; kRated: the row's rated; kHalf: half throttle, the rpm halfway from idle to rated as
// the throttle scales it, decided 30), load and airspeed; the chop goes to no load halfway through.
constexpr int kIdle = 0;
constexpr int kRated = -1;
constexpr int kHalf = -2;
struct SheetCondition {
    const char* name;
    const char* says;
    int rpm;
    double load;
    int airspeed; // m/s
    bool chop;
};
constexpr std::array<SheetCondition, 4> kConditions{{
    {"idle", "IDLE", kIdle, 0.0, 0, false},
    {"half", "HALF THROTTLE", kHalf, 0.5, 120, false},
    {"full", "FULL", kRated, 1.0, 150, false},
    {"chop", "FULL, CHOPPED AT 3 S", kRated, 1.0, 150, true},
}};

constexpr int kRate = 48000;
constexpr int kSettle = kRate / 4; // let go before each render
constexpr int kSeconds = 6;
constexpr int kFade = kRate / 50; // 20 ms each end of the WAV, so it doesn't click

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

} // namespace

int save_engine_models(const std::string& base, const std::string& folder, std::string& numbers) {
    int result = 0;
    const EngineSpecSource source = [&base](std::string_view family) {
        return read_text(asset_file(base, "sound/engines", std::string(family) + ".txt"));
    };
    std::vector<EngineBuild> builds; // each family's, on its plane's row
    std::vector<EngineRow> rows;
    for (const SheetEngine& e : kSheetEngines) {
        const std::string path = asset_file(base, "sound/engines", std::string(e.family) + ".txt");
        const std::optional<std::string> text = read_text(path);
        const EngineEntry* entry = engine_entry(e.plane, e.step);
        if (!text || entry == nullptr) {
            std::fprintf(stderr, "%s: can't read it\n", path.c_str());
            numbers +=
                std::string("model-") + e.family + "  NOT RENDERED: can't read " + path + "\n";
            result = 1;
            continue;
        }
        const EngineSpecParse parse = parse_engine_spec(*text, source);
        if (!parse.ok()) {
            for (const RecipeError& err : parse.errors) {
                std::fprintf(stderr, "%s:%d: %s\n", path.c_str(), err.line, err.message.c_str());
            }
            numbers +=
                std::string("model-") + e.family + "  MISTAKES, not rendered (" + path + ")\n";
            result = 1;
            continue;
        }
        const EngineSpec& spec = parse.spec;
        const EngineRow row = engine_row(entry->sound);
        const EngineBuild build = build_engine(spec, row);
        const std::uint32_t seed = engine_seed(e.family, 0, 0);
        for (const SheetCondition& c : kConditions) {
            const int rpm = c.rpm == kIdle    ? spec.idle_rpm
                            : c.rpm == kRated ? row.rated_rpm
                            : c.rpm == kHalf  ? spec.idle_rpm + (row.rated_rpm - spec.idle_rpm) / 2
                                              : c.rpm;
            const EngineInputs in{rpm * kUnity, static_cast<std::int32_t>(c.load * kUnity), 0,
                                  c.airspeed};
            EngineInputs chopped = in;
            chopped.load = 0;
            const int count = kSeconds * kRate;
            const std::uint64_t t0 = SDL_GetPerformanceCounter();
            std::int64_t dropped = 0;
            std::vector<std::int16_t> samples = render_engine(
                build, seed, in, count, kSettle, c.chop ? count / 2 : -1, chopped, &dropped);
            const double took = static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                static_cast<double>(SDL_GetPerformanceFrequency());
            const double share = 100.0 * took / (kSeconds + static_cast<double>(kSettle) / kRate);
            const std::string name = std::string("model-") + e.family + "-" + c.name;
            const double firing = rpm * spec.events / 120.0;
            const SoundNumbers n = sound_numbers(samples);
            const std::string kind = "engine model " + std::to_string(rpm) + " rpm, load " +
                                     fixed(c.load, 2) + ", " + std::to_string(c.airspeed) + " m/s" +
                                     (c.chop ? ", load 0 from 3 s" : "") + ", firing " +
                                     fixed(firing, 1) + " Hz";
            // Firings and pops dropped for want of room (EngineModel::dropped): none expected.
            numbers += numbers_line(name, n, kind) + "  render " + fixed(share, 3) +
                       "% of a core, dropped " + std::to_string(dropped) + "\n";
            numbers += measures_lines(engine_measures(samples, firing, spec.events));
            SDL_Log("%s: rendered at %.3f%% of a core", name.c_str(), share);
            // The WAV fades in and out over 20 ms so it plays without a click; the numbers and
            // picture are of the render as it is.
            const Canvas picture =
                sound_picture(upper(spec.name) + "  (" + c.says + ", " + std::to_string(rpm) +
                                  " RPM, LOAD " + fixed(c.load, 2) + ")",
                              samples, n, firing);
            for (int i = 0; i < kFade && i < count; ++i) {
                const auto k = static_cast<std::size_t>(i);
                const auto j = static_cast<std::size_t>(count - 1 - i);
                samples[k] = static_cast<std::int16_t>(samples[k] * i / kFade);
                samples[j] = static_cast<std::int16_t>(samples[j] * i / kFade);
            }
            const std::vector<std::uint8_t> wav = wav_bytes(samples);
            const std::string wav_path = folder + name + ".wav";
            if (!SDL_SaveFile(wav_path.c_str(), wav.data(), wav.size())) {
                SDL_Log("saving %s failed: %s", wav_path.c_str(), SDL_GetError());
                result = 1;
            }
            if (!save_picture(picture, folder + name + ".png")) {
                result = 1;
            }
        }
        builds.push_back(build);
        rows.push_back(row);
    }
    // The busy scene (#419, build plan C): your own engine and the engine_voices cap (8) of other
    // planes heard, every one on the model, through the game's mixer, the others a little off
    // pitch with Doppler; once with single engines, once with every plane a twin.
    if (!builds.empty()) {
        for (const int engines : {1, 2}) {
            Mixer mixer(32, 8);
            for (int v = 0; v < 9; ++v) {
                const EngineBuild& b = builds[static_cast<std::size_t>(v) % builds.size()];
                VoiceParams heard;
                heard.gain = v == 0 ? 1.0f : 0.3f;
                heard.pan = v == 0 ? 0.0f : static_cast<float>(v % 3 - 1) * 0.5f;
                heard.pitch = v == 0 ? 1.0f : 0.92f + 0.02f * static_cast<float>(v);
                for (EngineInputs& in : heard.model) {
                    in = {b.rated_rpm * kUnity, kUnity, 0, 150, true};
                }
                const EngineRow& row = rows[static_cast<std::size_t>(v) % rows.size()];
                (void)mixer.play_engine(
                    b, row, engines, {engine_seed("busy", 0, v), engine_seed("busy", 1, v)}, heard);
            }
            std::vector<std::int16_t> out(static_cast<std::size_t>(2 * kRate));
            const std::uint64_t t0 = SDL_GetPerformanceCounter();
            for (int s = 0; s < kSeconds; ++s) {
                mixer.mix(out.data(), kRate);
            }
            const double took = static_cast<double>(SDL_GetPerformanceCounter() - t0) /
                                static_cast<double>(SDL_GetPerformanceFrequency());
            const std::string line =
                std::string("model-busy-") + (engines == 1 ? "single" : "twins") +
                "  your own and 8 heard, " + std::to_string(9 * engines) +
                " engines on the model, mixed: " + fixed(100.0 * took / kSeconds, 2) +
                "% of a core\n";
            numbers += line;
            SDL_Log("%s", line.c_str());
        }
    }
    return result;
}

} // namespace wof::game
