#pragma once

#include <cstdint>
#include <vector>

#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/world.hpp"

namespace wof {

// What a little flight's pilot goes through (#410; design/sound_blasts.md, Wounds).
enum class WoundScene : std::uint8_t {
    First,    // your first wound, till it has cleared
    Second,   // wounded once already, your second
    AfterOne, // what stays after one wound
    AfterTwo, // and after two
    OnYou,    // your first, with hits landing on you before it, all through it and after
    Fatal,    // your third: your plane goes down with a good engine, and into the ground
    Unhurt,   // the same scene, no wound
    Busy,     // your first in the thick of it: eight planes firing, hits, and bombs bursting
};
inline constexpr int kWoundScenes = 6;                             // the board's: the first six
[[nodiscard]] const char* wound_scene_word(WoundScene s) noexcept; // "FIRST WOUND"

// A little flight of its own to hear your wounds from, for the sound sheet's renders
// (game/wound_sheet) and the sound board: you in a Hurricane I, straight and level at full
// throttle, firing in bursts, and a Bf 109E that comes past you firing every few seconds. The wound
// lands kWoundAt seconds in, set as the game's own damage sets it (core/damage.cpp), so every
// planner hears it as in flight. No battle, and the game's world is never touched. Pure.
class WoundFlight {
  public:
    static constexpr float kWoundAt = 2.0f;

    WoundFlight(const Rules& rules, WoundScene scene);

    // One of the game's ticks.
    void tick();

    [[nodiscard]] const World& world() const noexcept { return world_; }
    // The planes as they were before the last tick.
    [[nodiscard]] const std::vector<Body>& before() const noexcept { return before_; }
    [[nodiscard]] const Rules& rules() const noexcept { return rules_; }
    [[nodiscard]] std::uint32_t clock() const noexcept { return tick_; }
    [[nodiscard]] float seconds() const noexcept {
        return static_cast<float>(tick_) / static_cast<float>(kTicksPerSecond);
    }
    // How long it takes, s, by how long the shocks are; and whether that's over.
    [[nodiscard]] float length_s(const SoundParams& p) const noexcept;
    [[nodiscard]] Listener listener(HearMode mode) const;

  private:
    void fire(std::size_t body, bool firing);

    Rules rules_;
    World world_;
    std::vector<Body> before_;
    std::vector<int> held_; // ticks each plane has fired
    WoundScene scene_;
    std::uint32_t tick_ = 0;
};

} // namespace wof
