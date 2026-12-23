#pragma once

#include <vector>

#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/world.hpp"

namespace wof {

// A little flight of its own to hear bombs, crashes and flak from (#409): you in a Hurricane I (or
// any plane), straight and level along x, bombs that fall and burst by the game's own rule
// (core/weapons.hpp, bomb_fall), planes that go into the ground or each other, and flak guns that
// fire at you by the game's own too (core/flak.hpp, update_flak), for the sound sheet's renders
// (game/blast_sheet) and the sound board's rows. No battle: whatever strikes you, you fly on, and
// the game's world is never touched. Pure.
class BombFlight {
  public:
    // A real height over the ground, ft, as the game's u of height.
    static constexpr float kFeetPerU = 50.0f;
    // Your speed on the sheet and the board, u/s: about 280 mph.
    static constexpr float kCruise = 180.0f;

    BombFlight(float height_u, float speed_u_s, PlaneId you = PlaneId::Hurricane1);

    // A bomb of `weight_lb` from your plane, as the game drops one; or from `owner`'s, that far
    // along and across from yours.
    void drop(const Rules& rules, float weight_lb, float along = 0.0f, float across = 0.0f,
              int owner = 0);
    // Another plane's 500 lb bomb (or any), let go `over_ft` over you on your course and speed, a
    // little behind: it falls past you, 60 u to the side.
    void drop_past(const Rules& rules, float weight_lb, float over_ft);
    // One that bursts on the next tick, right below you.
    void burst(const Rules& rules, float weight_lb);

    // Another plane goes into the ground on the next tick, that far along and across from you,
    // coming down `angle_deg` below level; or you do, where you are.
    void crash(PlaneId plane, float angle_deg, float along, float across);
    void crash_you(float angle_deg);
    // Two planes collide in the air on the next tick (the Collision event, the first broken), that
    // far along, across and up (u of height) from you; or you and `other` do.
    void collide(PlaneId one, PlaneId other, float along, float across, float up);
    void collide_you(PlaneId other);

    // A heavy shell of `n`'s bursts on the next tick, that far along, across and up (u of height)
    // from you; or a gun of its fires a round, that far along and across, at something else.
    void flak_burst(Nation n, float along, float across, float up);
    void flak_fire(Nation n, FlakKind kind, float along, float across);
    // A gun of `n`'s on the ground there from now on, firing at you as the game's do.
    void flak_gun(Nation n, FlakKind kind, float along, float across);
    // Every gun gone.
    void clear_flak();

    // One of the game's ticks: you fly on, the bombs fall, and those that land burst (their Blast
    // events in world(), until the next).
    void tick(const Rules& rules);

    [[nodiscard]] const World& world() const noexcept { return world_; }
    // The planes as they were before the last tick.
    [[nodiscard]] const std::vector<Body>& before() const noexcept { return before_; }
    [[nodiscard]] GunClocks clocks() const noexcept;
    // Heard from your cockpit, the view following you.
    [[nodiscard]] Listener listener(HearMode mode) const;

  private:
    // A gun that only does as it's told, `n`'s; its number.
    int silent_gun(Nation n, FlakKind kind);
    // Another plane there, flying, those already down cleared away; its body.
    int add(PlaneId plane, float along, float across, float z);

    World world_;
    std::vector<Body> before_;
    std::vector<Event> due_;   // burst()'s and collide()'s, for the next tick
    std::vector<int> landing_; // the bodies that reach the ground on it
    std::vector<int> firing_;  // the guns that fire on it (flak_fire's)
};

} // namespace wof
