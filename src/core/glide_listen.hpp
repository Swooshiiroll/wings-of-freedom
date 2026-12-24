#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/mixer.hpp"
#include "core/sound_space.hpp"

namespace wof {

struct Rules; // core/world.hpp

// A plane with no engine left (#410; design/sound_blasts.md, Gliding and Falling planes): the wind
// rushing past it, and the propeller still turning in it. Pure: the front end (game/glide_sounds)
// carries the plan out. It goes by the planes as they are, frame by frame, so however late a joined
// game's news is, and whenever a plane is first seen, it's heard as it stands.
//
// - The wind (the recipe glide-wind, at the Wind & Cues volume) follows the airspeed: 9 dB
//   louder at twice it, and a little brighter. Yours as you glide, from your cockpit at your
//   engine's level there (own_engine_gain), and through it in SIMULATION (Ear::outside: an open
//   one lets in more).
//   From the camera, the plane it rides with: yours or a teammate's, gliding or falling with its
//   engine dead.
// - The propeller (glide-prop, at the Engines volume) is yours alone, from your cockpit: turning
//   while an engine is only out of fuel, a blade's whoosh at a time, faster with the airspeed. Shot
//   out or burnt out it has seized, and there's only the wind.
// - Every other plane falling with its engine dead: its wind by distance, pan and Doppler, dulled
//   by the air. The nearest of them take what the engines leave of their own places
//   (engine_voices), so they add none.

// Yours, or the camera's: the wind and the propeller; then the others falling.
inline constexpr int kGlideWind = 0;
inline constexpr int kGlideProp = 1;
inline constexpr int kMaxFallWinds = 8;
inline constexpr int kGlideSlots = 2 + kMaxFallWinds;

// The airspeed the two recipes are written at, u/s at `u_per_mph`: 200 mph.
inline constexpr float kGlideMph = 200.0f;

// Whether a plane is flying with every engine silent: gliding, or falling.
[[nodiscard]] bool no_engine(const Body& b) noexcept;
// Whether its propeller still turns: it has an engine that's whole but for its fuel.
[[nodiscard]] bool prop_turns(const Body& b) noexcept;

// The wind over a plane at `speed_u_s`, before any distance: its loudness (glide_wind at 200 mph)
// and its pitch ratio.
[[nodiscard]] VoiceParams wind_heard(float speed_u_s, float u_per_mph,
                                     const SoundParams& p) noexcept;
// Your propeller in it: its blades passing (the recipe's six and a half a second, by
// glide_prop_rpm at 200 mph and this many blades) as the rpm share.
[[nodiscard]] VoiceParams prop_heard(float speed_u_s, int blades, float u_per_mph,
                                     const SoundParams& p) noexcept;

struct GlideAction {
    enum class Kind : std::uint8_t { Start, Set, Stop };
    Kind kind = Kind::Start;
    int slot = 0;
    bool prop = false; // Start: glide-prop, else glide-wind
    std::uint32_t seed = 0;
    VoiceParams params;
};

class GlideListen {
  public:
    // This frame's changes, appended to `out`: `bodies` where the view draws them, `tick` your
    // plane's clock, whether the wind and the propeller may start (their volumes over 0), how many
    // others falling may be heard (`falls`), the mixer's free voices, and whether an engine waits
    // for one (EngineListen::waiting): those dropped come back after the engines, one a tick.
    void plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
              const SoundParams& p, std::uint32_t tick, bool wind, bool prop, int falls, int room,
              bool engines_waiting, std::vector<GlideAction>& out);
    void stop_all(std::vector<GlideAction>& out);
    // The voice is gone (refused or dropped): it comes back once there's room, a second on at the
    // soonest.
    void dropped(int slot) noexcept;

    [[nodiscard]] int playing() const noexcept;

  private:
    struct Voice {
        bool on = false;
        bool cut = false;
        int body = -1;
        std::uint32_t at = 0; // when it was dropped
        VoiceParams sent;
    };
    void put(int slot, int body, const VoiceParams& heard, int& room,
             std::vector<GlideAction>& out);
    void stop(int slot, std::vector<GlideAction>& out);

    std::array<Voice, kGlideSlots> voices_{};
    // How far under a fall's level the wind over the plane you watch is, dB, gliding: whose, and
    // when.
    float watched_db_ = 0.0f;
    std::uint32_t watched_at_ = 0;
    int watched_ = -1;
    std::uint32_t tick_ = 0;
    bool waits_ = false;     // the engines come back first
    bool came_back_ = false; // one came back, last at `back_at_` (one a tick)
    std::uint32_t back_at_ = 0;
    std::vector<HeardRank> ranked_;
    std::vector<int> heard_;
};

} // namespace wof
