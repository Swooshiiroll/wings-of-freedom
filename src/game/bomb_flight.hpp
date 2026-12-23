#pragma once

#include <vector>

#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/world.hpp"

namespace wof::game {

// A little flight of its own to hear bombs from (#409): you in a Hurricane I, straight and level
// along x, and bombs that fall and burst by the game's own rule (core/weapons.hpp, bomb_fall), for
// the sound sheet's renders (game/blast_sheet) and the sound board's BOMBS rows. No battle: nothing
// is hit, and the game's world is never touched.
class BombFlight {
  public:
    // A real height over the ground, ft, as the game's u of height.
    static constexpr float kFeetPerU = 50.0f;
    // Your speed on the sheet and the board, u/s: about 280 mph.
    static constexpr float kCruise = 180.0f;

    BombFlight(float height_u, float speed_u_s);

    // A bomb of `weight_lb` from your plane, as the game drops one; or from `owner`'s, that far
    // along and across from yours.
    void drop(const Rules& rules, float weight_lb, float along = 0.0f, float across = 0.0f,
              int owner = 0);
    // Another plane's 500 lb bomb (or any), let go `over_ft` over you on your course and speed, a
    // little behind: it falls past you, 60 u to the side.
    void drop_past(const Rules& rules, float weight_lb, float over_ft);
    // One that bursts on the next tick, right below you.
    void burst(const Rules& rules, float weight_lb);

    // One of the game's ticks: you fly on, the bombs fall, and those that land burst (their Blast
    // events in world(), until the next).
    void tick(const Rules& rules);

    [[nodiscard]] const World& world() const noexcept { return world_; }
    [[nodiscard]] GunClocks clocks() const noexcept;
    // Heard from your cockpit, the view following you.
    [[nodiscard]] Listener listener(HearMode mode) const;

  private:
    World world_;
    std::vector<Event> due_; // burst()'s, for the next tick
};

} // namespace wof::game
