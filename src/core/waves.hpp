#pragma once

#include <span>

#include "core/ai.hpp"
#include "core/planes.hpp"

namespace wof {

struct World;
struct Rules;

// Enemy waves (design/flight.md, Waves): the first after first_s; the next only once everything is
// down or gone (fighters, bombers and escorts), after a break of break_s. A wave still up
// call_after_s after it set out can be followed by the next when a player calls it. Each wave
// brings 1 + n/2 fighters in from the north, east or west, out_u from the player and near their
// height. At most max_alive are in the air; the rest of a wave waits for a place. Their fighters
// grow with the waves up the enemy's aircraft tree (design/aircraft_tree.md); an attack plane among
// them (the Ju 87D) makes for your base until provoked, and counts as a bomber reaching it
// (design/flight.md, Enemy attack planes). Every raid_every-th
// wave also brings a formation of bombers for your base, with escorts from the second; neither
// counts toward max_alive (design/flight.md, Bombers). While bombers are out (kBombersInGame,
// #283), that wave brings as many extra fighters instead, under max_alive.

// The waves' numbers (tuning.txt `wave.*`), all (start) values.
struct WaveParams {
    float first_s = 10.0f;
    float break_s = 10.0f;       // everything down: the next wave sets out after this
    float call_after_s = 180.0f; // a wave still up this long: the next can be called
    int max_alive = 6;
    float height_spread_u = 60.0f; // arrive within this of the player's height (3,000 ft)
    float spread_u = 120.0f;       // between the planes of a wave
    float out_u = 6000.0f;         // how far from the player fighters appear (about a minute)
    float edge_inset_u = 300.0f;   // how far inside the north edge raids come in
    int tier_every = 3;            // the enemy moves a stage up its line every this many waves
    int raid_every = 3; // a bomber raid every this many waves (0: none); its extra fighters (#283)
    int raid_later = 9; // the later bombers raid from this wave
    float raid_low_u = 160.0f;    // raids fly from this height (8,000 ft) up to the plane's top
    float raid_x_u = 3000.0f;     // and come in within this of your base's line
    float raid_spacing_u = 80.0f; // across, between the bombers of a formation
    float raid_back_u = 50.0f;    // and back

    friend constexpr bool operator==(const WaveParams&, const WaveParams&) = default;
};

// The line steps wave n's fighters are drawn from, in a line of `size` planes: the same twice, or
// two for a mix (each plane either, at random). With `every` 3: waves 1-3 step 1, 4-6 steps 1 and
// 2, 7-9 steps 2 and 3, and so on, until the line's last step.
struct TierSpan {
    int lo = 0;
    int hi = 0;
};
[[nodiscard]] constexpr TierSpan enemy_steps(int n, int every, int size) noexcept {
    const int stage = (n > 0 ? n - 1 : 0) / (every > 0 ? every : 1);
    const int last = size > 0 ? size - 1 : 0;
    const int lo = stage <= 1 ? 0 : stage - 1;
    return {lo > last ? last : lo, stage > last ? last : stage};
}

// How good the pilots of `type` are on average in wave n (#432, owner): a type new to its nation's
// line starts at level 1, and rises skill.wave_step a wave. Step k of a line first comes in wave
// k x `every` + 1 (enemy_steps); its last type stays, up to level 10. A plane on no line (none
// comes in the waves) goes by the wave.
[[nodiscard]] float type_level(const SkillParams& p, PlaneId type, int n, int every) noexcept;
// One pilot's level: that average, up to skill.wave_mix above or below it, at random.
[[nodiscard]] float pilot_level(const Rules& rules, PlaneId type, int n, Rng& rng) noexcept;
// An enemy pilot's skill at a level. How far it looks ahead for a collision grows with it as it
// did with the wave (ai.avoid_*).
[[nodiscard]] Skill enemy_skill(const Rules& rules, float level) noexcept;

// The bombers wave n brings: none, a pair at the first raid (wave 3), a V of three at the second,
// five after.
[[nodiscard]] constexpr int raid_size(int n, int every) noexcept {
    if (every <= 0 || n <= 0 || n % every != 0) {
        return 0;
    }
    const int raid = n / every;
    return raid == 1 ? 2 : raid == 2 ? 3 : 5;
}
// And its escorts: one for each pair, from the second raid.
[[nodiscard]] constexpr int raid_escorts(int n, int every) noexcept {
    const int bombers = raid_size(n, every);
    return bombers > 0 && n / every >= 2 ? bombers / 2 : 0;
}

// 1 + n/2 fighters, rounded down.
[[nodiscard]] constexpr int wave_size(int n) noexcept {
    return 1 + n / 2;
}

// The fighters wave n brings: wave_size, and while bombers are out of the game (kBombersInGame,
// #283), as many more as its raid would have had bombers (2, 3, then 5), under max_alive like any.
[[nodiscard]] constexpr int wave_fighters(int n, int raid_every) noexcept {
    return wave_size(n) + (kBombersInGame ? 0 : raid_size(n, raid_every));
}

// Where the waves are up to.
struct WaveState {
    bool enabled = false;           // off: no enemies (practice, tests)
    Nation enemy = Nation::Germany; // whose fighters and bombers come
    int next = 1;                   // the next wave's number
    float timer_s = 0.0f; // until it sets out: the first wave's delay, or the break once clear
    float since_s = 0.0f; // since the last wave set out, while it's still up
    bool cleared = false; // the last wave is all down: the break is running
    int current = 0;      // the last wave's number: its pilots' skill
    int waiting = 0;      // planes of the waves so far still to arrive
    int kills = 0;
    int raids = 0;   // raids so far
    int through = 0; // bombers (and attack planes) that reached your base

    friend constexpr bool operator==(const WaveState&, const WaveState&) = default;
};

// Waves of fighters from the enemy's line, starting at wave `first` after the first wave's delay.
// `enemy` must be playable (core/planes.hpp).
[[nodiscard]] WaveState start_waves(const Rules& rules, Nation enemy, int first) noexcept;

// A fighter put in the world and flown by a new pilot, at most of its top speed, its height kept
// within what it can fly: what waves and the training range send.
void spawn_fighter(World& w, const Rules& rules, PlaneId type, Style style, Skill skill, float x,
                   float y, float z, float heading_deg);

// A wave's fighter (spawn_fighter): an attack plane (PlaneType::attacker) makes for your base at
// the speed it arrives at, climbing or diving to its run height (PlaneType::attack_ft), until
// provoked (Duty::Attack; design/flight.md, Enemy attack planes); any other hunts. Only the waves
// send attack planes on their run: the training range and raids' escorts use spawn_fighter.
void spawn_wave_fighter(World& w, const Rules& rules, PlaneId type, Style style, Skill skill,
                        float x, float y, float z, float heading_deg);

// A formation of `count` bombers flying `heading_deg` from (x, y) at height z, with an escort of
// each type in `escorts`.
void spawn_raid(World& w, const Rules& rules, PlaneId bomber, int count,
                std::span<const PlaneId> escorts, Skill skill, float x, float y, float z,
                float heading_deg);

// One tick: the clock, and any planes arriving (new bodies and their pilots in the world).
// `called`: a player asked for the next wave this tick (InputCommand::next_wave). An
// EventKind::WaveArrived marks each new wave, and WaveCleared each one dealt with.
void update_waves(World& w, const Rules& rules, bool called = false);

// True while any enemy plane (fighter, bomber or escort) is still in the air and not going down,
// or waiting for a place: what holds back the next wave.
[[nodiscard]] bool wave_up(const World& w) noexcept;

// True once the next wave can be called: the last one is still up, call_after_s after it set out.
[[nodiscard]] bool can_call_wave(const World& w, const Rules& rules) noexcept;

// Enemy wave fighters in the air and not going down, attack planes on their run included: what
// max_alive limits (not bombers or their escorts; a raid wave's extra fighters while bombers are
// out, #283, are counted).
[[nodiscard]] int enemies_alive(const World& w) noexcept;

} // namespace wof
