#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/sound_recipe.hpp"

namespace wof {

// The crash model (#409 step 2; design/sound_blasts.md, Crashes): what a plane sounds like as it
// hits the ground, or another plane, by how it comes in, how heavy it is and what it's made of.
//
// Seven layers, each a short table built at load beside the blasts' (core/blast_model.hpp) from the
// same tools (core/blast_parts.hpp), all of them noise in many small pieces, so nothing in a crash
// rings on a note and nothing glides:
//   the thud     the ground taking the blow: low, and dirt thrown up;
//   the slam     the plane crushing up: metal crumples, tube and fabric snaps and rips, wood
//                splinters;
//   the tear     it coming apart after: metal rends, fabric rips, wood cracks along;
//   the slide    it scraping along the ground on its belly;
//   the bits     pieces breaking off and landing;
//   the fuel     a soft, slow whoomp: it burns, it doesn't detonate;
//   the crunch   two planes meeting in the air: no ground in it.
//
// A crash is a plan of them (crash_plan): which, when, how loud and how fast each is read. So 55
// planes need no sounds of their own: a heavier one reads the same tables slower, deeper and
// longer, and plays them louder. The mixer plays a whole plan as one voice (CrashVoice).
//
// None clicks or ticks (the hits' limits, #408 decided 45 and 47), and no note is held through one
// (core/sound_sheet.hpp, held_note_db). Integer maths only (tests/test_crash_model.cpp pins every
// table and some plans with golden hashes). The figures are est., set against free recordings
// (design/sound_blasts.md, Step 2 as built).

enum class CrashStuff : std::uint8_t { Metal, Fabric, Wood };
inline constexpr int kCrashStuffs = 3;
enum class CrashLayer : std::uint8_t { Thud, Slam, Tear, Slide, Bits, Fuel, Crunch };
inline constexpr int kCrashLayers = 7;
[[nodiscard]] const char* stuff_word(CrashStuff s) noexcept;

// A layer's variants, and whether it's one for each stuff (the ground and the fuel are the same
// whatever hits them).
[[nodiscard]] constexpr int crash_variants(CrashLayer l) noexcept {
    return l == CrashLayer::Slide ? 2 : 4;
}
[[nodiscard]] constexpr bool by_stuff(CrashLayer l) noexcept {
    return l != CrashLayer::Thud && l != CrashLayer::Fuel;
}

// The tables: one-shots at kCrashRate, half the mixer's.
inline constexpr int kCrashRate = kSampleRate / 2;
struct CrashTables {
    struct Sound {
        std::int32_t from = 0; // into `samples`
        std::int32_t length = 0;
    };
    std::vector<Sound> sounds;
    std::vector<std::int16_t> samples;

    // Where a layer's variant is in `sounds`, and it: nullptr with none built.
    [[nodiscard]] static int index(CrashLayer l, CrashStuff s, int variant) noexcept;
    [[nodiscard]] const Sound* find(CrashLayer l, CrashStuff s, int variant) const noexcept {
        const auto at = static_cast<std::size_t>(index(l, s, variant));
        return at < sounds.size() ? &sounds[at] : nullptr;
    }
    [[nodiscard]] const std::int16_t* at(const Sound& s) const noexcept {
        return samples.data() + s.from;
    }
};
// One table, and all of them, each a task of its own on worker threads. On the loader or the main
// thread, never the audio thread (it allocates).
[[nodiscard]] std::vector<std::int16_t> build_crash_layer(CrashLayer l, CrashStuff s, int variant);
[[nodiscard]] CrashTables build_crash_tables();

// ---- A crash ----

enum class CrashLook : std::uint8_t { Steep, Middle, Shallow, Collision };
inline constexpr int kCrashLooks = 4;

// A plane as it breaks: its weight, and what each of its parts is made of.
struct CrashPlane {
    std::int32_t mass_kg = 3000;
    CrashStuff body = CrashStuff::Metal;  // its fuselage: the slam, the slide, the crunch
    CrashStuff wings = CrashStuff::Metal; // the tear and the bits

    friend constexpr bool operator==(const CrashPlane&, const CrashPlane&) = default;
};
// What happened: one plane into the ground, or two into each other.
struct CrashKind {
    CrashLook look = CrashLook::Steep;
    std::int32_t angle_mdeg = 90'000; // how steeply it came down: a shallow one's slide
    CrashPlane plane;
    CrashPlane other;   // a collision's
    bool yours = false; // yours: the loudest thing you hear, whatever you fly

    friend constexpr bool operator==(const CrashKind&, const CrashKind&) = default;
};
// How long a shallow crash slides: the longest, all but level, and the shortest, at the split
// between shallow and middle (`from_mdeg`).
struct CrashSlide {
    std::int32_t long_ms = 2500;
    std::int32_t short_ms = 1500;
    std::int32_t from_mdeg = 20'000;
};

// One layer in a plan, in the mixer's frames.
struct CrashPart {
    std::int16_t sound = 0;  // CrashTables::index
    std::int32_t at = 0;     // frames after the crash
    std::int32_t length = 0; // it's faded out by then (0: its table's own end)
    std::int32_t gain = 0;   // Q16
    std::int32_t step = 0;   // table samples a frame, Q16 (half: as built)

    friend constexpr bool operator==(const CrashPart&, const CrashPart&) = default;
};
inline constexpr int kMaxCrashParts = 10;
struct CrashPlan {
    std::array<CrashPart, kMaxCrashParts> parts{};
    int count = 0;
    std::int32_t frames = 0;     // how long it all plays
    std::int32_t full = 0;       // until its last main layer stops being loud (not its quiet tail)
    std::int32_t level = kUnity; // how loud it is against a 500 lb bomb's blast (blast_level), Q16

    friend constexpr bool operator==(const CrashPlan&, const CrashPlan&) = default;
};
// The plan for a crash: `variant` picks its layers' (any number; the one after never uses the same
// slam), `seed` its small differences in time and loudness.
[[nodiscard]] CrashPlan crash_plan(const CrashKind& what, int variant, std::uint32_t seed,
                                   const CrashSlide& slide = {}) noexcept;

// How fast a table is read for a plane of that weight against one of 3,000 kg (Q16), and how loud
// it plays against one of 10,000 kg (a big bomber): a heavier one deeper, longer and louder.
[[nodiscard]] std::int32_t crash_pace(std::int32_t mass_kg) noexcept;
// Yours is only a little softer for a lighter plane: it's the loudest thing you hear.
[[nodiscard]] std::int32_t crash_loudness(std::int32_t mass_kg, bool yours = false) noexcept;

// Plays a plan: the mixer's one voice for a whole crash. Its layers are added up at the tables' own
// rate, and only their sum brought up to the mixer's, so ten of them cost little more than one.
// Plain fixed-size data, no allocation and no lock, so the audio thread runs it; the same samples
// however its rendering is cut into blocks.
class CrashVoice {
  public:
    // `tables` stay put and unchanged while it plays.
    void start(const CrashTables* tables, const CrashPlan& plan) noexcept;
    // Its Doppler ratio (Q16).
    void heard(std::int32_t pace) noexcept { pace_ = pace; }
    void render(std::int32_t* out, int count) noexcept;
    [[nodiscard]] bool done() const noexcept { return left_ == 0; }

  private:
    static constexpr int kHalfBlock = 128;
    // The layers' next `count` samples, at the tables' rate.
    void add_layers(std::int32_t* out, int count) noexcept;

    struct Part {
        const std::int16_t* samples = nullptr;
        std::int32_t size = 0;
        CrashPart how;
        std::uint64_t pos = 0; // Q16
        bool over = true;
    };
    std::array<Part, kMaxCrashParts> parts_{};
    int count_ = 0;
    int left_ = 0;         // parts not yet over
    std::int64_t now_ = 0; // at the tables' rate, Q16: its Doppler moves its times too
    // The mixer's rate: a straight line from the last sum to the next, on every other frame.
    std::int32_t last_ = 0;
    bool odd_ = false;
    std::int32_t pace_ = kUnity;
};

} // namespace wof
