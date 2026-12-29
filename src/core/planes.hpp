#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "core/rng.hpp"

namespace wof {

// Real planes (design/planes.md): every plane is a real aircraft. Its real stats are data here;
// the scale (PlaneScale, tuning.txt `scale.*`) turns them into game values, keeping their real
// proportions ("real readouts, scaled action").

enum class Nation : std::uint8_t { US, UK, Germany, Italy, Japan, USSR };
[[nodiscard]] const char* nation_name(Nation n) noexcept;
// "US", "GERMAN", "UK": as the screens say it ("GERMAN POINTS").
[[nodiscard]] const char* nation_adjective(Nation n) noexcept;

enum class Role : std::uint8_t { Fighter, Bomber };

// Which dashboard a plane flies with (design/dashboard.md, design/jet_panel.md,
// design/starling_panel.md).
enum class PanelKind : std::uint8_t { PreWar, Jet, Starling };
// A glass/CRT panel (the F-22A's Jet, the XF-77 Starling's): screens rather than needles, so no
// needle wag, and damage cracks the glass.
[[nodiscard]] constexpr bool glass_panel(PanelKind p) noexcept {
    return p != PanelKind::PreWar;
}

// Gun calibres, which set the damage a hit does (WeaponParams::calibres): .30 / 7.92 mm,
// .50 / 12.7 mm, 20 mm, the Hurricane IID's 40 mm (#246), and the five after it that came with the
// researched fit ladders (#265, design/calibres.md): the 23 mm Madsen, the slow 30 mm MK 108 and
// the fast 30 mm MK 101 (two entries, both "30mm"), the 37 mm BK 3,7 and the 57 mm Molins gun. The
// order is the order they came in, not their size: compare damage, never the enum.
enum class Calibre : std::uint8_t {
    Rifle,
    Heavy,
    Cannon20,
    Cannon40,
    Cannon23,
    Cannon30,
    Cannon30L,
    Cannon37,
    Cannon57,
};
inline constexpr int kCalibres = 9;
[[nodiscard]] const char* calibre_name(Calibre c) noexcept; // ".30", ".50", "20mm" ... "57mm"

// Where a gun is: fixed, firing along the nose (the pilot's), or a gunner's position.
enum class Mount : std::uint8_t { Fixed, Nose, Dorsal, Ventral };

// The real gun a gun entry stands for, for its sound only (#408, design/sound_guns.md, The gun
// types): a Rifle entry could be a Vickers, a Lewis, a Browning or an MG 17. Nothing in the
// simulation reads it.
enum class GunType : std::uint8_t {
    Browning303, // Browning .303 Mk II
    Vickers303,  // Vickers .303 (aircraft)
    Lewis303,    // Lewis (aircraft)
    VickersK,    // Vickers K (VGO)
    Browning30,  // .30 Browning M2
    Browning50,  // .50 Browning AN/M2
    Mg17,
    Mg15,
    Mg81,  // MG 81 and MG 81Z
    Mg131, // MG 131
    MgFf,  // MG FF and FF/M
    Mg151_20,
    HispanoII,
    HispanoV,
    AnM2_20, // US M1 and AN/M2 20 mm
    Madsen23,
    Mk108,
    Mk101,
    Bk37,     // BK 3,7
    VickersS, // Vickers S 40 mm
    Molins57, // Molins 6-pdr
    M61a2,
    // Japan's (design/sound_guns.md, Japan's guns).
    Type89,   // the Army's 7.7 mm Type 89 (fixed)
    Ho103,    // 12.7 mm Ho-103
    Type3_13, // 13.2 mm Type 3
    Type99_2, // 20 mm Type 99 Mark 2
    Ho5,      // 20 mm Ho-5
    Ho3,      // 20 mm Ho-3
    // The XF-77 Starling's L-7 laser cannons (the easter egg, design/planes/xwing.md).
    XWingLaser,
};
inline constexpr int kGunTypes = 29;
// Its id, which names its sound's spec file: "browning-303", "mg151-20" ... "m61a2",
// "xwing-laser".
[[nodiscard]] const char* gun_type_id(GunType t) noexcept;

struct GunSpec {
    Calibre calibre = Calibre::Rifle;
    float rpm = 1000.0f; // real rounds per minute
    int rounds = 500;    // real ammunition
    float side_u = 0.0f; // fixed guns: offset from the nose, toward the right wing
    Mount mount = Mount::Fixed;
    // The real guns this entry stands for: an eight-gun fighter is four pairs, each at twice the
    // rate and rounds of one gun (owner, #250). Only the hangar's count reads it.
    int barrels = 1;
    bool tracer = false; // every round a tracer (the Hurricane IID's aiming Brownings)
    // The sound's: the real gun, and whether it fired through the propeller (a cowl gun timed to
    // miss the blades, #408). The simulation never reads them.
    GunType type = GunType::Browning303;
    bool synced = false;
    // A fixed gun's height in the model, u: looks only (where its tracer is drawn from, like
    // side_u; the simulation never reads it). The XF-77 Starling's L-7s use it for their upper and
    // lower cannons; 0 for every other gun.
    float height_u = 0.0f;

    friend constexpr bool operator==(const GunSpec&, const GunSpec&) = default;
};
inline constexpr int kMaxGuns = 4;

// Which blocky model a plane is drawn with (core/fighter.hpp).
enum class ModelId : std::uint8_t {
    P26,
    He51,
    P12,
    Ar65,
    P36,
    Bf109,
    B6,
    Do23,
    B10,
    He111,
    F22,
    Fury,
    Gauntlet,
    Gladiator,
    Hurricane,
    Spitfire,
    Heyford,
    Blenheim,
    // Germany's fighters of 1939-42 (#246).
    Bf109E,
    Bf109F,
    Fw190,
    // Germany's fighters of 1940-42, the second batch (#246): the Bf 110C and the Ju 87D.
    Bf110,
    Ju87,
    // The US fighters of 1940-42 (#246).
    P40,
    P40E,
    Wildcat,
    P38,
    // The UK's fighters of 1940-42 (#246).
    Beaufighter,
    Hurricane2c,
    Spitfire5b,
    // Germany's fighters of 1943-45, batch 1 (#247): the Bf 109G-6, Fw 190A-8 and Fw 190F-8.
    Bf109G,
    Fw190A8,
    Fw190F8,
    // Germany's fighters of 1943-45, batch 2 (#247): the Fw 190D-9.
    Fw190D9,
    // The UK's fighters of 1942-43, batch 1 (#247).
    Typhoon,
    Spitfire9,
    Mosquito,
    // The UK's fighters of 1943-45, batch 2 (#247).
    Tempest5,
    // The US fighters of 1943-45, the first batch (#247).
    P47,
    Hellcat,
    P51B,
    // The second batch (#247): the F4U-1D and the P-51D.
    Corsair,
    P51D,
    // Japan's fighters (design/japan.md), from the Nakajima A2N3 to the Kawanishi N1K2-J.
    A2N,
    Ki10,
    A5M,
    Ki27,
    A6M2,
    Ki43,
    Ki44,
    Ki45,
    Ki61,
    A6M5,
    Ki84,
    N1K2,
    // The US easter egg (design/aircraft_tree.md): the XF-77 Starling.
    XWing
};
inline constexpr int kModels = 56;

// The planes in the roster, in order (Body::type).
enum class PlaneId : std::uint8_t {
    P26A,
    He51B,
    B10B,
    He111B2,
    P12E,
    Ar65E,
    P36A,
    Bf109B,
    B6A,
    Do23G,
    F22A, // the first secret plane (design/aircraft_tree.md)
    // The UK's first fighters (#250), its line from the Fury I to the Spitfire I.
    Fury1,
    Gauntlet2,
    Gladiator1,
    Hurricane1,
    Spitfire1,
    // The UK's bombers (#250): the Heyford, then the Blenheim I.
    Heyford,
    Blenheim1,
    // Germany's fighters of 1939-42 (#246): the Bf 109E-3, Bf 109F-4 and Fw 190A-3.
    Bf109E3,
    Bf109F4,
    Fw190A3,
    // Germany's fighters of 1940-42, the second batch (#246): the Bf 110C (a twin) and the Ju 87D
    // (an attack plane).
    Bf110C,
    Ju87D,
    // The US fighters of 1940-42 (#246).
    P40B,
    P40E,
    F4F4,
    P38F,
    // The UK's fighters of 1940-42 (#246): the Beaufighter I, Hurricane IIc and Spitfire Vb.
    Beaufighter1,
    Hurricane2c,
    Spitfire5b,
    // Germany's fighters of 1943-45, batch 1 (#247): the Bf 109G-6, Fw 190A-8 and Fw 190F-8 (an
    // attack plane).
    Bf109G6,
    Fw190A8,
    Fw190F8,
    // Germany's fighters of 1943-45, batch 2 (#247): the Fw 190D-9.
    Fw190D9,
    // The UK's fighters of 1942-43, batch 1 (#247): the Typhoon Ib (an attack plane), the Spitfire
    // IX and the Mosquito FB.VI (a twin).
    Typhoon1b,
    Spitfire9,
    Mosquito6,
    // The UK's fighters of 1943-45, batch 2 (#247): the Tempest V.
    Tempest5,
    // The US fighters of 1943-45, the first batch (#247): the P-47D, F6F-3 and P-51B.
    P47D,
    F6F3,
    P51B,
    // The second batch (#247): the F4U-1D and the P-51D.
    F4U1D,
    P51D,
    // Japan's fighters (design/japan.md), from the A2N3 to the N1K2-J; kJapaneseLine has
    // them in the line's order.
    A2N3,
    Ki10,
    A5M4,
    Ki27b,
    A6M2,
    Ki43,
    Ki44,
    Ki45,
    Ki61,
    A6M5,
    Ki84,
    N1K2,
    // The second US secret plane: the XF-77 Starling easter egg.
    XWing
};
inline constexpr int kPlaneTypes = 56;

// The planes outside the historical lines, in the hangar's row order (design/aircraft_tree.md,
// The secret planes). Both are US-only, free, session-only and take no fits.
inline constexpr std::array<PlaneId, 2> kSecretPlanes{PlaneId::F22A, PlaneId::XWing};
inline constexpr int kSecretPlaneCount = static_cast<int>(kSecretPlanes.size());

// One real aircraft: its real stats, and how it's armed, built and drawn.
struct PlaneType {
    std::string_view id;   // for the command line: p26a, he51b, b10b, he111b, fury1, spitfire1
    std::string_view name; // as shown
    Nation nation = Nation::US;
    Role role = Role::Fighter;
    int year = 1934;
    float top_mph = 0.0f;     // real top speed
    float climb_fpm = 0.0f;   // real initial climb, feet per minute
    float stall_mph = 0.0f;   // real stall speed
    float turn_s = 0.0f;      // real sustained full circle, seconds
    float endurance_h = 0.0f; // real endurance
    float pitch_rate_deg_s = 60.0f;
    int engines = 1;
    std::array<GunSpec, kMaxGuns> guns{};
    int gun_count = 0;
    float bomb_lb = 0.0f; // each bomb's weight
    int bombs = 0;
    float engine_hp = 40.0f; // each engine
    float wing_hp = 40.0f;
    float fuselage_hp = 60.0f;
    float tail_hp = 30.0f;
    ModelId model = ModelId::P26;
    float cruise_mph = 0.0f;  // bombers: the speed they raid at
    float size = 1.0f;        // how big a mark for rounds and rams, fighters 1
    float raid_top_ft = 0.0f; // bombers: the most height they raid at
    float ceiling_ft = 0.0f;  // its real service ceiling (design/planes.md, Height); 0: the game's
    bool jet = false;         // constant thrust, and no propeller
    bool secret = false;      // outside the tree and the saved files, unlocked by a code
    PanelKind panel = PanelKind::PreWar;
    // Dive brakes (design/flight.md, Dive brakes): the dive speed they hold, mph; 0: it had none.
    float dive_brake_mph = 0.0f;
    // A fighter's rear gunner (design/flight.md, Your rear gunner): its real arc, each side of the
    // tail, and how far above and below level it can fire, degrees (0 arc: a bomber's dorsal
    // gunner's, gunner.dorsal_arc_deg, level or above).
    float gunner_arc_deg = 0.0f;
    float gunner_up_deg = 90.0f;
    float gunner_down_deg = 0.0f;
    // An attack plane (the Ju 87D, the Fw 190F-8, the Typhoon Ib): as an enemy it makes for your
    // base and is worth a bomber's points (design/aircraft_roster.md, Phase 3).
    bool attacker = false;
    // An attack plane's run height as an enemy, feet: the Ju 87D's approach before its dive, the
    // Fw 190F-8's 1944 approach above light flak, the Typhoon's 60° dive from 8,000 ft (#247).
    float attack_ft = 0.0f;
};

// The roster: every plane in the game, by PlaneId.
[[nodiscard]] const PlaneType& plane_type(PlaneId id) noexcept;
[[nodiscard]] const PlaneType& plane_type(int index) noexcept; // clamped into the roster
bool find_plane(std::string_view id, PlaneId& out) noexcept;
// Its name without the maker: "P-12E", "He 51B", "Heyford" (some makers are two words).
[[nodiscard]] std::string_view model_name(PlaneId id) noexcept;

// A nation's fighter line (design/aircraft_roster.md, aircraft_tree.md): its fighters in order,
// the first the one you start with. The line is data: adding a plane adds an id. US: P-12E, P-26A,
// P-36A. Germany: Ar 65E, He 51B, Bf 109B. UK: Fury I, Gauntlet II, Gladiator I, Hurricane I,
// Spitfire I. A nation whose planes aren't built yet has an empty line: it can't be flown and isn't
// an enemy.
using FighterLine = std::span<const PlaneId>;
inline constexpr int kMaxLine = 16; // the longest a line can be, for fixed-size state
[[nodiscard]] FighterLine fighter_line(Nation n) noexcept;
// A fighter's place in its nation's line, from 0; -1 for one that isn't in it.
[[nodiscard]] int line_step(PlaneId id) noexcept;
// Whether bombers are in play (#283): out for now, the owner squaring the fighters first (#248
// brings them back). Off, Escalation brings no raids (their waves bring as many extra fighters)
// and training offers none; their planes, models and data stay, and the developer tools still
// show them.
inline constexpr bool kBombersInGame = false;
// All of a nation's bombers, oldest first.
[[nodiscard]] std::span<const PlaneId> bomber_line(Nation n) noexcept;

// The nations in the order of the plane screen's tabs.
inline constexpr std::array<Nation, 4> kRosterNations{Nation::US, Nation::Germany, Nation::UK,
                                                      Nation::Japan};
// The Allies (US, UK, USSR) against the Axis (Germany, Italy, Japan).
enum class Alliance : std::uint8_t { Allied, Axis };
[[nodiscard]] Alliance alliance_of(Nation n) noexcept;
// Whether a nation can be flown and fought: its line has planes.
[[nodiscard]] bool playable(Nation n) noexcept;
// The next playable nation along the tabs from `n`, going `dir` (+1 or -1) round.
[[nodiscard]] Nation next_playable(Nation n, int dir) noexcept;
// The playable nations on the other side from `home`, in tab order.
struct Foes {
    std::array<Nation, kRosterNations.size()> nations{};
    int count = 0;
};
[[nodiscard]] Foes foes_of(Nation home) noexcept;
// The enemy of an Escalation run for a pilot of `home` (design/aircraft_roster.md, The enemy): one
// of foes_of(home) at random, taking nothing from the rng when there's only one.
[[nodiscard]] Nation pick_enemy(Nation home, Rng& rng) noexcept;

// A nation's bombers: the early one the first raids bring, and the later one that takes over
// (design/flight.md, Bombers). US: B-6A, then B-10B. Germany: Do 23G, then He 111B-2. UK: Heyford,
// then Blenheim I. Japan has none yet, so it would send Germany's, its ally's: it needs its own
// before bombers come back (kBombersInGame).
struct Bombers {
    PlaneId early = PlaneId::Do23G;
    PlaneId later = PlaneId::He111B2;

    friend constexpr bool operator==(const Bombers&, const Bombers&) = default;
};
[[nodiscard]] Bombers bombers_of(Nation n) noexcept;

// The scale from real stats to game values (tuning.txt `scale.*`), all (start) values.
struct PlaneScale {
    float u_per_mph = 0.641f;        // the P-26A's real 234 mph is today's 150 u/s
    float turn_factor = 4.44f;       // the P-26A's (est.) 16 s full circle takes 3.6 s
    float u_per_fpm = 0.00636f;      // the P-26A's 2,360 ft/min is 15 u/s
    float dive_factor = 1.6f;        // dive limit, as a multiple of top speed
    float tank_s_per_hour = 266.67f; // the P-26A's 1.8 h is a 480 s (8 minute) tank
    float best_turn_share = 0.73f;   // best turn speed, as a share of top speed
    float stall_margin_u_s = 8.0f;   // a stall ends this far above the stall speed, and a plane
                                     // flown hands off keeps this far above it
    float stall_warn_mph = 10.0f;    // the stall warning starts this far above it

    friend constexpr bool operator==(const PlaneScale&, const PlaneScale&) = default;
};

// Game units to the readouts: u/s to mph.
[[nodiscard]] constexpr float mph_of(float u_s, const PlaneScale& s) noexcept {
    return s.u_per_mph > 0.0f ? u_s / s.u_per_mph : 0.0f;
}

} // namespace wof
