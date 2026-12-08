#pragma once

#include <array>

#include "core/upgrades.hpp"

namespace wof {

// What the training range has on it (design/training.md): the player's choices, kept in
// settings.txt.
struct RangeSetup {
    int plane = -1; // the PlaneId you fly, or -1: your hangar's first fighter
    // What each plane is fitted with on the range, by PlaneId: anything, free (#267).
    std::array<Outfit, kPlaneTypes> fits{};
    int fighters = 0;       // enemy fighters at once, 0..kRangeMaxFighters
    int enemy_nation = -1;  // the Nation you fight (a German plane may pick), or -1: mixed
    int fighter_plane = -1; // the PlaneId their fighters are, or -1: mixed
    int style = -1;         // their Style, or -1: mixed
    int skill = 0;          // rookie, regular, veteran, ace
    bool shooting = true;   // enemy fighters fire
    int bombers = 0;        // a formation of this many, 0..kRangeMaxBombers
    int bomber_plane = -1;  // the PlaneId of their bombers, or -1: mixed
    bool escorts = false;
    int flak = 0; // off, machine guns, cannon, heavy
    bool drones = true;
    bool ground_targets = true;
    bool damage = false;   // off: you can't be hurt
    bool unlimited = true; // ammunition, bombs and fuel

    friend constexpr bool operator==(const RangeSetup&, const RangeSetup&) = default;
};

inline constexpr int kRangeMaxFighters = 6;
inline constexpr int kRangeMaxBombers = 5;
inline constexpr int kRangeSkills = 4;
inline constexpr int kRangeFlakKinds = 4; // off and the three guns

} // namespace wof
