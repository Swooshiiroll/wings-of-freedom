#pragma once

#include <cstdint>
#include <vector>

#include "core/body.hpp"
#include "core/canvas.hpp"
#include "core/planes.hpp"
#include "core/wreck.hpp"
#include "core/wreck_fx.hpp"

namespace wof {

// A crash site in the game (design/crash_sites.md): where a plane hit the ground, what it was and
// how it came in. Scenery only: the front end keeps the sites and draws them from what happened,
// and they do nothing in play. Everything the wreck looks like comes from these few numbers
// (crash_wreck), with a seed from where and when it landed, so every client draws the same one.
// No SDL; nothing shared.

// --- How a flight ended --------------------------------------------------------------------------

// A plane's flight ends on the ground when it leaves Flying at or below this height (apply_edges
// sets z to 0 when it hits): it leaves a crash site. Above it, it ended in the air (none does since
// #239: a collision breaks a plane and it falls).
inline constexpr float kOnGroundU = 1.0f;

// Whether an outcome is a plane lost: crashed, shot down or its pilot killed (not one that left
// the battle area or got home).
[[nodiscard]] constexpr bool lost_plane(Outcome o) noexcept {
    switch (o) {
    case Outcome::Crashed:
    case Outcome::ShotDown:
    case Outcome::PilotKilled:
        return true;
    case Outcome::Flying:
    case Outcome::LeftArea:
    case Outcome::ReturnedHome:
        return false;
    }
    return false;
}

// Whether a plane's flight has ended on the ground: lost, and down there.
[[nodiscard]] constexpr bool crashed_on_ground(const Body& b) noexcept {
    return lost_plane(b.outcome) && b.z <= kOnGroundU;
}

// Whether the battle's sounds fade away under your death screen (Audio::hold_effects,
// EffectsHold::Ending), instead of stopping at once as under the base's panel: you crashed on the
// ground, or left the battle area (#409, decided 9 and 21).
[[nodiscard]] constexpr bool sounds_fade_out(const Body& b) noexcept {
    return crashed_on_ground(b) || b.outcome == Outcome::LeftArea;
}

// Whether a tick brought a plane down onto the ground: flying before it, crashed on the ground
// after.
[[nodiscard]] constexpr bool hit_the_ground(const Body& before, const Body& after) noexcept {
    return before.outcome == Outcome::Flying && crashed_on_ground(after);
}

// --- How it came in ------------------------------------------------------------------------------

// The crash angle (design/crash_sites.md, The wreck): how steeply the plane came down at impact,
// in degrees below level, 0 to 90, from `b` as it was when it hit (after the tick). It's the angle
// of the path the flight code flew it along on that last tick (core/flight.cpp), the same angle as
// a falling plane's Damage::dive_deg and a flying one's pitch, so it's the dive the plane really
// made: what its nose was put at and its speed came from.
//
//   going down:  angle = -dive_deg
//   flying:      angle = atan2(-climb, speed x cos(pitch)), where climb is climb_u_s while sinking
//                (stalled, or just recovering), else speed x sin(pitch)
//
// That is the tick's motion in the flight code's own units. The plane moved speed x cos(path) x dt
// across the ground and climb x height_share x dt up (only flight.height_share of a dive becomes
// height, design/flight.md), so atan2(-dz / height_share, hypot(dx, dy)) over any tick in the air
// gives the same angle. It isn't measured from the positions on the tick it lands: apply_edges
// stops z at the ground partway through that tick's drop while x and y moved the whole tick, which
// would make every landing look shallow. Nor is it the angle the fall is drawn at: altitude is
// drawn squeezed (that third of a dive, at 0.4 px a u against a model's 1.22), so a fall drawn 30
// degrees nose-down is really diving at about 80, and to be drawn past 50 it would have to dive
// steeper than any fall does (85). A falling plane always goes by its fall's dive. A flying one
// whose climb and speed across the ground are both all but nil (under kStillUps) is judged by where
// its nose points; one that has stopped across the ground but is still dropping (a stall) goes by
// its drop, so it isn't taken for a gentle landing.
inline constexpr float kStillUps = 1.0f;
[[nodiscard]] float crash_angle_deg(const Body& b) noexcept;

// The heading it came in on (its drag path runs back the other way): the direction it moved across
// the ground over the tick, from `before` to `after` (a tail-less plane flipping end over end faces
// anywhere but travels along its course), or, if it barely moved, the way its fall was going (a
// flying plane's heading).
[[nodiscard]] float crash_heading_deg(const Body& before, const Body& after) noexcept;

// The parts lost in the air, as part_bit()s (design/crash_sites.md: a wing shot off or a tail cut
// loose stays missing on the wreck): a wing or the tail with no hit points left, as missing_parts
// draws a flying plane. A destroyed engine is still on the plane, and stays in the wreck.
[[nodiscard]] std::uint32_t lost_parts_mask(const Damage& d) noexcept;

// A crash's seed, from where it landed (to the nearest u) and the tick it landed on: every
// client works out the same wreck, and a screenshot repeats.
[[nodiscard]] std::uint32_t crash_seed(float x, float y, std::int64_t tick) noexcept;

// How long the plane had been on fire when it crashed (design/crash_sites.md, The fire: a plane
// already burning in the air starts its wreck fire at the stage it had reached): the longest any
// engine still alight had burned (Damage::burn_s of those with Damage::burning, as the flames on
// a flying plane are staged: burn_stage, core/raster.hpp, in burn_on, game/main.cpp). 0 when none
// was: never lit, or put out (an engine put out keeps its burn_s but isn't burning, and a fire
// relit starts its burn_s again).
[[nodiscard]] float crash_fire_head_start_s(const Damage& d) noexcept;

// --- The site ------------------------------------------------------------------------------------

struct CrashSite {
    PlaneId plane = PlaneId::P26A;
    Look paint = Look::Plain; // the plane's paint look: its wreck keeps it (#290)
    float x = 0.0f;           // the wreck's origin on the ground, u east and north
    float y = 0.0f;
    float heading_deg = 0.0f;        // the way it came in; its drag path runs back from the wreck
    float angle_deg = 0.0f;          // how steeply it came down (crash_angle_deg)
    std::uint32_t parts = kAllParts; // what of its model it still had (part_bit()s)
    std::uint32_t seed = 0;
    WreckLook look = WreckLook::Middle; // from the angle, by the tuned split
    float age_s = 0.0f;                 // how long ago it landed
    float fading_s = -1.0f;             // negative: it stays; else how long it has been fading away
    std::uint32_t id = 0; // given by WreckField::add, different for every site it has held
    float fire_head_start_s = 0.0f; // how long it had burned in the air (crash_fire_head_start_s)
};

// The site of a plane that hit the ground on `tick` (hit_the_ground(before, after)): where it lies,
// what it was, how it came in, what it had left and how long it had been burning; its look by the
// split `steep_deg` / `shallow_deg` (look.wreck_steep_deg, look.wreck_shallow_deg).
[[nodiscard]] CrashSite crash_site(const Body& before, const Body& after, std::int64_t tick,
                                   float steep_deg, float shallow_deg) noexcept;

// The crash sites of a sortie (design/crash_sites.md, Lasting and the cap): they stay until it
// ends (landing, restarting or a new run clear them), at most `most` of them. A new one over the
// limit starts the oldest fading, away over kWreckFadeS. Like CraterField.
inline constexpr float kWreckFadeS = 2.0f;
inline constexpr int kWreckMax = 30; // (start) look.wreck_max's default

class WreckField {
  public:
    explicit WreckField(int most = kWreckMax) noexcept : most_(most) {}

    void set_most(int most) noexcept;
    // Adds a site, gives it its id and returns that.
    std::uint32_t add(CrashSite site);
    // Ages every site, and drops those that have faded away.
    void tick(float dt);
    void clear() noexcept { list_.clear(); }

    [[nodiscard]] const std::vector<CrashSite>& sites() const noexcept { return list_; }
    // Whether the field still holds the site with this id.
    [[nodiscard]] bool holds(std::uint32_t id) const noexcept;
    // 1 whole, falling to 0 as it fades.
    [[nodiscard]] static float alpha(const CrashSite& s) noexcept;

  private:
    int most_;
    std::uint32_t next_id_ = 1;
    std::vector<CrashSite> list_; // oldest first
};

// --- Its pictures --------------------------------------------------------------------------------

// A site's pictures at 1x, drawn as the approved crash sheet draws a site (core/crash_sheet.cpp's
// wreck_picture, crash_sheet_fx.cpp's site_picture), in two layers: `ground`, what lies flat on the
// ground (the burnt patch, then the furrow over it), and `wreck`, what stands on it (the strewn and
// torn-off bits, then the wreck over them). Both are the same size, with the wreck's origin at
// pixel (origin_x, origin_y), so drawn at the same place and scale they line up exactly. `patch`
// is where the burnt patch's middle lies (u from the wreck's origin): the middle of the wreck's
// body, where the impact's blast goes off, and its smoke stands. `burn` is what the site needs as
// it burns (design/crash_sites.md, The fire, The smoke): the wreck layer baked again as the wreck
// chars (site_wreck_layer), its flames and its smoke. The same for the same site.
struct SiteBurn {
    Wreck wreck;     // its blocks, to char (char_model): only the wreck chars, never its bits
    Picture bits;    // the wreck layer's bits alone, as they lie in it (they keep their paint)
    int wreck_x = 0; // where the wreck's own picture goes in the layer: its top-left, and its half
    int wreck_y = 0; // size (the wreck's origin at its middle), as site_pictures baked it
    int wreck_half_w = 0;
    int wreck_half_h = 0;
    float heading_deg = 0.0f;
    std::vector<FlameSite> flames; // where its flames stand (wreck_flame_sites)
    float top_u = 0.0f; // the wreck's highest point (wreck_extent): its smoke rises from half of it

    [[nodiscard]] bool can_char() const noexcept { return !bits.pixels.empty(); }
};
struct SitePictures {
    Picture ground;
    Picture wreck;
    int origin_x = 0;
    int origin_y = 0;
    WreckPatch patch;
    SiteBurn burn;

    [[nodiscard]] bool empty() const noexcept { return ground.pixels.empty(); }
};
[[nodiscard]] SitePictures site_pictures(const CrashSite& site);

// The wreck layer charred by `char01` (char_model, 0 its paint to 1 a burnt shell): the bits as
// they were, then the charred wreck over them, the same size and place as `pictures.wreck`, which
// it equals at 0. Empty if `pictures.burn` can't char (its bits were let go).
[[nodiscard]] Picture site_wreck_layer(const SitePictures& pictures, float char01);

} // namespace wof
