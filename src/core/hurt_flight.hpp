#pragma once

#include <cstdint>
#include <vector>

#include "core/engine_listen.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

namespace wof {

// What a little flight's engine goes through (#410; design/sound_blasts.md, Engines).
enum class Trouble : std::uint8_t {
    Rough,        // half its health gone: a miss now and then
    Knocking,     // three quarters gone: rougher, and it knocks
    NearlyDead,   // next to none left: coughs too
    ShotOut,      // then gliding, only the wind
    BurntOut,     // the same
    OutOfFuel,    // yours coughs first; then gliding, the propeller turning
    TankRuptured, // all at once; then the same
    Howling,      // going down with a good engine, to the ground
    FallingDead,  // going down with none
};
inline constexpr int kTroubles = 9;
[[nodiscard]] const char* trouble_word(Trouble t) noexcept; // "SHOT OUT"

// A little flight of its own to hear a hurt engine from, for the sound sheet's renders
// (game/fault_sheet) and the sound board's engines: a plane flying straight and level, whole for
// kWhole seconds, and then its trouble, its state set as the game's own damage sets it
// (core/damage.cpp), so the listeners hear it as in flight. A twin's right engine alone is hurt,
// shot or burnt out; its fuel is both's. No battle, and the game's world is never touched. Pure.
class HurtFlight {
  public:
    // Who it is: you; another plane on your wing, 40 u off; or one that comes past you.
    enum class From : std::uint8_t { Yours, Beside, Past };
    static constexpr float kWhole = 1.5f;

    HurtFlight(const Rules& rules, PlaneId plane, Outfit outfit, Trouble trouble, From from,
               float throttle = 1.0f);

    // One of the game's ticks.
    void tick();

    [[nodiscard]] const std::vector<Body>& bodies() const noexcept { return bodies_; }
    // The rules it flies by, its plane's fit among them.
    [[nodiscard]] const Rules& rules() const noexcept { return rules_; }
    [[nodiscard]] std::uint32_t clock() const noexcept { return tick_; }
    [[nodiscard]] float seconds() const noexcept {
        return static_cast<float>(tick_) / static_cast<float>(kTicksPerSecond);
    }
    // How long it takes, s, what follows the trouble with it; and whether that's over.
    [[nodiscard]] float length_s() const noexcept;
    [[nodiscard]] bool over() const noexcept { return seconds() >= length_s(); }
    [[nodiscard]] Listener listener(HearMode mode) const;
    // The tuning's numbers as it's heard with: with another plane's trouble your own engine is
    // silent, so it's heard alone.
    [[nodiscard]] SoundParams heard_with(SoundParams p) const noexcept;

  private:
    void strike(Body& b);

    Rules rules_;
    std::vector<Body> bodies_;
    Trouble trouble_;
    From from_;
    std::uint32_t tick_ = 0;
};

} // namespace wof
