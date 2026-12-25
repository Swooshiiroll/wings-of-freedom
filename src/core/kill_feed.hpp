#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/body.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

struct World;

// Multiplayer's kill feed (#469, design/kill_feed.md): who shot down whom, and how, a row a plane
// lost, in the play area's top right corner. The host notices each loss once and sends it
// (EventKind::PlaneLost); every player's game builds its own rows from that. No SDL:
// core/kill_feed_art draws the rows and the front end shows them.

// --- A plane lost -------------------------------------------------------------------------------

// How a plane was lost: the part that went, or what else ended it.
enum class LossHow : std::uint8_t {
    Crashed, // it hit the ground (or left the battle area) with nothing broken to blame
    LeftWing,
    RightWing,
    Tail,
    Pilot,
    Engine, // every engine it has, shot out
    Tank,   // the fuel tank, shot empty
    Burned,
};
inline constexpr int kLossHows = 8;

// Who did it, when no plane did.
inline constexpr int kLossNobody = -1;
inline constexpr int kLossFlak = -2;

struct Loss {
    int who = -1;         // the plane lost (World::bodies)
    int by = kLossNobody; // the plane that did it, kLossFlak or kLossNobody
    LossHow how = LossHow::Crashed;
    bool collision = false; // they ran into each other
    // A collision that brought `by` down too: how. One row tells both.
    std::optional<LossHow> by_how;
    // Which planes they were: a seat can be in another by the time a player's game shows this.
    PlaneId plane = PlaneId::P26A;
    PlaneId by_plane = PlaneId::P26A; // (only with a plane in `by`)

    friend bool operator==(const Loss&, const Loss&) = default;
};

// How `b` was lost, from its damage: what downed_by (core/damage.hpp) says in words.
[[nodiscard]] LossHow loss_how(const Body& b) noexcept;

// A loss as an event, at the plane lost, and back: nothing for another kind of event, or for one
// that doesn't make sense (in a network game it's the host's word).
[[nodiscard]] Event loss_event(const Loss& l, const Body& lost) noexcept;
[[nodiscard]] std::optional<Loss> loss_of(const Event& e) noexcept;

// Tells of every plane lost this tick, each once, as PlaneLost events (seats_tick runs it, after
// the kills are credited and before a crash frees its seat):
// - as it starts to fall, or as it crashes. A player gliding with no engine may still get home, so
//   theirs is told only if they crash;
// - an enemy's goes to the player its kill was credited to (EnemyDown), a player's to the hit that
//   sent it down (#423), and an escort's to its last hit; a collision's to the plane it ran into;
// - a player leaving the game isn't told.
void tell_losses(World& w);

// --- The rows -----------------------------------------------------------------------------------

inline constexpr int kFeedRows = 3;        // at most (owner, 2026-12-24)
inline constexpr float kFeedRowS = 5.0f;   // each stays this long (owner)
inline constexpr float kPointsSumS = 2.0f; // the bar shows points just won apart this long (owner)

// Whose plane, for its colour: you white, the others as in the battle (#461).
enum class FeedSide : std::uint8_t { You, Teammate, Escort, Enemy };

struct FeedPlane {
    std::string name; // a pilot's, an enemy's plane's, or ESCORT
    FeedSide side = FeedSide::Enemy;
    PlaneId plane = PlaneId::P26A;
    std::optional<LossHow> lost; // lost, and how: the part it lights
    friend bool operator==(const FeedPlane&, const FeedPlane&) = default;
};

enum class FeedKind : std::uint8_t {
    Kill,      // by, how, lost
    Flak,      // a flak gun, how, lost
    Collision, // by and lost, nose to nose
    Crash,     // lost, and an explosion
};

struct FeedRow {
    FeedKind kind = FeedKind::Kill;
    FeedPlane by; // (a Kill's and a Collision's)
    FeedPlane lost;
    float left_s = kFeedRowS;
    friend bool operator==(const FeedRow&, const FeedRow&) = default;
};

// The words between the planes: LEFT WING, ENGINES on a twin, BURNED DOWN...
[[nodiscard]] std::string feed_words(LossHow how, PlaneId plane);

// The row for a loss, as `you` see it. `names` is the pilots', by seat.
[[nodiscard]] FeedRow feed_row(const Loss& l, const World& w, int you,
                               std::span<const std::string> names);

class KillFeed {
  public:
    // On top, pushing out the oldest when there are kFeedRows already.
    void add(FeedRow row);
    void tick(float dt) noexcept;
    void clear() noexcept;
    [[nodiscard]] const std::vector<FeedRow>& rows() const noexcept {
        return rows_;
    } // newest first
    // Goes up whenever a row comes or goes, so the picture is only drawn again then.
    [[nodiscard]] std::uint32_t version() const noexcept { return version_; }

  private:
    std::vector<FeedRow> rows_;
    std::uint32_t version_ = 0;
};

// Sample rows for a shot (--kill-feed N), oldest first: 1 a kill of yours, a teammate shot down and
// a collision; 2 a plane burned down, flak and a crash; 3 a teamkill, the escort's kill and yours
// of a twin; 4 the longest names. None for any other number.
inline constexpr int kFeedSamples = 4;
[[nodiscard]] std::vector<FeedRow> feed_sample(int n);

// --- The points on the message bar --------------------------------------------------------------

// POINTS 1,240 + 120 for kPointsSumS, then POINTS 1,360. Points won meanwhile join the 120 and
// start the time again. Points that go down (banked, or lost) show at once.
class PointsSum {
  public:
    void tick(int points, float dt) noexcept;
    void reset(int points) noexcept;
    [[nodiscard]] int shown() const noexcept { return shown_; }
    [[nodiscard]] int added() const noexcept { return added_; }
    [[nodiscard]] std::string text() const; // "1,240 + 120", or "1,360"

  private:
    int shown_ = 0;
    int added_ = 0;
    float left_s_ = 0.0f;
};

} // namespace wof
