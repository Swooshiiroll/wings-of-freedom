#include "core/upgrades.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace wof {
namespace {

// design/aircraft_tree.md's table: R a real fit, F a field mod. The sight is the same on every
// plane.
struct PlaneUpgrades {
    PlaneId plane;
    std::array<UpgradeInfo, kUpgrades - 1> list; // Guns to Bombs
};
constexpr std::array<PlaneUpgrades, 23> kTable = {{
    {PlaneId::P12E,
     {{{".50 FOR A .30", true},
       {"600 HP ENGINE (P-12F)", true},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 116 LB BOMBS", false}}}},
    {PlaneId::P26A,
     {{{".50 FOR A .30", true},
       {"INJECTED ENGINE (P-26B)", true},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 100 LB BOMBS", false}}}},
    {PlaneId::P36A,
     {{{"2 WING .30S (P-36C)", true},
       {"1200 HP ENGINE (P-36C)", true},
       {"AUXILIARY TANK", false},
       {"ARMOUR, SEALED TANK", true},
       {"2 x 100 LB BOMB RACKS", true}}}},
    {PlaneId::Ar65E,
     {{{"THIRD MG 17", false},
       {"BOOSTED BMW VI", false},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"6 x 10 KG BOMBS", true}}}},
    {PlaneId::He51B,
     {{{"THIRD MG 17", false},
       {"BOOSTED BMW VI", false},
       {"170 L TANK (B-1)", true},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 50 KG BOMBS (C-1)", true}}}},
    {PlaneId::Bf109B,
     {{{"2 WING MG 17S (C-1)", true},
       {"INJECTED JUMO (C-1)", true},
       {"DROP TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 50 KG BELLY RACK", false}}}},
    // The UK's (#250, design/planes/<id>.md, owner 2026-12-04).
    {PlaneId::Fury1,
     {{{"2 WING .303S (YUGOSLAV)", true},
       {"640 HP ENGINE (FURY II)", true},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 20 LB BOMBS (NIMROD)", true}}}},
    {PlaneId::Gauntlet2,
     {{{"2 WING BROWNINGS", false},
       {"MERCURY IX ENGINE", false},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 20 LB BOMBS", true}}}},
    {PlaneId::Gladiator1,
     {{{"BROWNING GUNS (MK I)", true},
       {"MERCURY VIIIA (MK II)", true},
       {"BELLY TANK", false},
       {"SEAT ARMOUR PLATE", false},
       {"4 x 12 KG BOMBS (F 19)", true}}}},
    {PlaneId::Hurricane1,
     {{{"12 BROWNINGS (IIB)", true},
       {"100 OCTANE, 12 LB BOOST", true},
       {"2 x 40 GAL WING TANKS", true},
       {"ARMOUR, ARMOURED SCREEN", true},
       {"2 x 250 LB BOMBS (IIB)", true}}}},
    {PlaneId::Spitfire1,
     {{{"20 MM CANNON (MK IB)", true},
       {"+12 LB BOOST (100 OCT)", true},
       {"40 GAL TANK (MK II LR)", true},
       {"SEAT AND HEAD ARMOUR", true},
       {"2 x 250 LB WING BOMBS", false}}}},
    // Germany's of 1939-42 (#246, design/planes/<id>.md, owner 2026-12-04).
    {PlaneId::Bf109E3,
     {{{"MOTOR CANNON MG FF (E-2)", true},
       {"DB 601N ENGINE (E-4/N)", true},
       {"300 L DROP TANK (E-7)", true},
       {"HEAD AND BACK ARMOUR", true},
       {"SC 250 BOMB (E-4/B)", true}}}},
    {PlaneId::Bf109F4,
     {{{"2 MG 151 GONDOLAS (R1)", true},
       {"1.42 ATA, 1350 PS", true},
       {"300 L DROP TANK", true},
       {"ARMOUR GLASS, TANK PLATE", true},
       {"SC 250 BOMB (F-4/B)", true}}}},
    {PlaneId::Fw190A3,
     {{{"MG 151/20 OUTBOARD (A-6)", true},
       {"FULL POWER (1.42 ATA)", true},
       {"300 L DROP TANK", true},
       {"EXTRA ARMOUR (A-3/U3)", true},
       {"SC 250 BOMB (ETC 501)", true}}}},
    // Germany's second batch of 1940-42 (#246, design/planes/<id>.md, owner 2026-12-04).
    {PlaneId::Bf110C,
     {{{"2 x MG 151/20 (G-2)", true},
       {"DB 601N ENGINES", true},
       {"2 x 300 L TANKS (D-3)", true},
       {"CREW ARMOUR (C-4)", true},
       {"2 x 250 KG BOMBS (C-4/B)", true}}}},
    {PlaneId::Ju87D,
     {{{"2 x 20 MM MG 151 (D-5)", true},
       {"JUMO 211P ENGINE", true},
       {"2 x 300 L DROP TANKS", true},
       {"EXTRA ARMOUR (D-3)", true},
       {"1 x 1000 KG BOMB", true}}}},
    // The US fighters of 1940-42 (#246, design/planes/<id>.md, owner 2026-12-04). What a plane
    // came with shows as Factory (owner, C6 and E3, factory_fit): the P-40E's guns; the P-40E's,
    // F4F-4's and P-38F's armour.
    {PlaneId::P40B,
     {{{"4 WING .50S FOR .30S", false},
       {"1150 HP ALLISON (P-40D)", true},
       {"52 GAL DROP TANK (P-40C)", true},
       {"SEALED TANKS (P-40C)", true},
       {"1 x 500 LB BOMB (P-40C)", true}}}},
    {PlaneId::P40E,
     {{{"6 x .50 WING GUNS", true}, // the factory fit (E3)
       {"1325 HP ALLISON (P-40K)", true},
       {"52 GAL BELLY TANK", true},
       {"ARMOUR, SEALED TANKS", true}, // from the factory (C6)
       {"1 x 500 LB BELLY BOMB", true}}}},
    {PlaneId::F4F4,
     {{{"4 x .50, 430 RDS (FM-1)", true},
       {"1350 HP CYCLONE (FM-2)", true},
       {"2 x 58 GAL DROP TANKS", true},
       {"ARMOUR, SEALED TANKS", true}, // from the factory (C6)
       {"2 x 100 LB BOMBS", true}}}},
    {PlaneId::P38F,
     {{{"2ND 20 MM (XP-49 TRIAL)", true},
       {"V-1710-89/91 (P-38H)", true},
       {"2 x 165 GAL DROP TANKS", true},
       {"ARMOUR, SEALED TANKS", true}, // from the factory (C6)
       {"2 x 1000 LB BOMBS", true}}}},
    // The UK's fighters of 1940-42 (#246, design/planes/<id>.md, owner 2026-12-04).
    {PlaneId::Beaufighter1,
     {{{"BELT-FED HISPANOS", true},
       {"HERCULES VI (MK VIF)", true},
       {"SLIPPER TANKS (MK IC)", true},
       {"SEAT ARMOUR PLATE", false},
       {"2 x 250 LB BOMBS (VIF)", true}}}},
    {PlaneId::Hurricane2c,
     {{{"2 x 40 MM CANNON (IID)", true},
       {"+14 LB COMBAT BOOST", true},
       {"2 x 44 GAL DROP TANKS", true},
       {"350 LB ARMOUR (MK IV)", true},
       {"2 x 500 LB BOMBS", true}}}},
    {PlaneId::Spitfire5b,
     {{{"4 x 20 MM CANNON (VC)", true},
       {"+16 LB BOOST (COMBAT)", true},
       {"45 GAL SLIPPER TANK", true},
       {"UNDER-SEAT ARMOUR (VC)", true},
       {"1 x 500 LB BELLY BOMB", true}}}},
}};

constexpr float kWingGunU = 4.0f; // wing guns sit this far out from the nose

GunSpec rifle(int rounds, float side, float rpm = 1000.0f) noexcept {
    return {Calibre::Rifle, rpm, rounds, side, Mount::Fixed};
}

// The Browning .303's rate (design/planes/gauntlet2.md, gladiator1.md): 1,140 in the Gauntlet's
// research, 1,150 in the Gladiator's, each as its own source gives it.
constexpr float kGauntletBrowningRpm = 1140.0f;
constexpr float kGladiatorBrowningRpm = 1150.0f;
constexpr float kGauntletWingGunU = 4.9f;   // at the inner interplane struts (owner, #250)
constexpr float kGladiatorWingGunU = 4.84f; // under the lower wings, traced

// The Hurricane IIB's twelve-gun wing (design/planes/hurricane1.md): each of the four entries,
// a pair as built, becomes three Brownings in the same place, at three times one gun's rate and
// rounds.
constexpr float kBrowningRpm = 1150.0f;
constexpr int kHurricaneRoundsAGun = 334;
constexpr int kIibBarrels = 3;

// The Spitfire IB (design/planes/spitfire1.md): a 20 mm Hispano with its 60-round drum in place
// of each inner pair, and the "b" wing's 350 rounds a gun for the outer pairs (est.).
constexpr GunSpec kHispano{Calibre::Cannon20, 650.0f, 60, 5.4f, Mount::Fixed, 1}; // rate est.
constexpr int kBWingRoundsAPair = 700;

// The E-2's motor cannon (design/planes/bf109e3.md): a third MG FF through the propeller hub. Five
// guns in four entries: the two MG 17s become one pair on the middle line (owner's rule, #250),
// the hub cannon the second entry, the wing MG FFs stay.
constexpr GunSpec kE3Mg17Pair{Calibre::Rifle, 2000.0f, 2000, 0.0f, Mount::Fixed, 2};
constexpr GunSpec kE3MotorCannon{Calibre::Cannon20, 520.0f, 60, 0.0f, Mount::Fixed, 1}; // est.
// The F-4/R1 (design/planes/bf109f4.md): an MG 151/20 gondola under each wing, 135 rounds each
// (700 rounds a minute and the place est.); the two MG 17s become one pair to make room.
constexpr GunSpec kF4Mg17Pair{Calibre::Rifle, 2000.0f, 1000, 0.0f, Mount::Fixed, 2};
constexpr GunSpec kF4Gondola{Calibre::Cannon20, 700.0f, 135, 4.8f, Mount::Fixed, 1};
// The A-6's outer MG 151/20s in place of the MG FFs (design/planes/fw190a3.md), 140 rounds each
// at 700 a minute (est.), in the same places.
constexpr float kA6OuterRpm = 700.0f;
constexpr int kA6OuterRounds = 140;
// The Bf 110G-2's two MG 151/20 in place of the MG FF pair (design/planes/bf110c.md): 2 x 700
// rounds a minute (est.), its 400 and 350 rounds; and the Ju 87D-5's, one in place of each wing
// MG 17, 700 rounds a minute and 500 rounds a gun (est., design/planes/ju87d.md).
constexpr GunSpec kG2Cannon{Calibre::Cannon20, 1400.0f, 750, 0.0f, Mount::Fixed, 2};
constexpr float kMg151Rpm = 700.0f;
constexpr int kD5RoundsAGun = 500;
// The P-40B's wing .50s, a field mod (design/planes/p40b.md): each wing's pair of .30s becomes two
// .50s in the same place, unsynchronised, at twice one gun's 800 rounds a minute and 250 rounds
// (both est.).
constexpr GunSpec kP40bWingFifties{Calibre::Heavy, 1600.0f, 500, 5.3f, Mount::Fixed, 2};

// The FM-1's four .50s with 430 rounds each (design/planes/f4f4.md): the F4F-4's inner pairs
// keep their places with the rounds; the outer guns go (which guns the FM-1 kept is an estimate).
constexpr int kFm1RoundsAPair = 860;
// The Beaufighter's belt-fed Hispano Mk IIs (design/planes/beaufighter1.md): 240 rounds a gun, so
// each pair's 480, at the same rate and places.
constexpr int kBeltFedRoundsAPair = 480;
// The Spitfire Vc's four belt-fed Hispanos (design/planes/spitfire5b.md): 120 rounds a gun, the
// inner pair where the Vb's are, the outer in the C wing's second cannon bay (est.).
constexpr int kVcRoundsAGun = 120;
constexpr float kVcOuterCannonU = 5.9f;
// The Hurricane IID's guns (design/planes/hurricane2c.md, owner 2026-12-05): a 40 mm Vickers S
// under each wing at the Mk IV drawing's ±4.72 u, 15 rounds at 100 a minute; and one .303
// Browning a wing kept for aiming, in the Mk I's gun bay (its middle, ±5.45 u), the Hurricane I's
// 334 rounds at 1,150 a minute, every round a tracer.
constexpr GunSpec kIidVickers{Calibre::Cannon40, 100.0f, 15, 4.72f, Mount::Fixed, 1};
constexpr GunSpec kIidBrowning{Calibre::Rifle, 1150.0f, 334, 5.45f, Mount::Fixed, 1, true};

void fit_guns(PlaneType& t, PlaneId plane) noexcept {
    switch (plane) {
    case PlaneId::P12E:
    case PlaneId::P26A:
        t.guns[1] = {Calibre::Heavy, 600.0f, 200, 1.0f, Mount::Fixed};
        break;
    case PlaneId::P36A:
        t.guns[2] = rifle(500, -kWingGunU);
        t.guns[3] = rifle(500, kWingGunU);
        t.gun_count = 4;
        break;
    case PlaneId::Ar65E:
    case PlaneId::He51B:
        t.guns[2] = rifle(500, 0.0f);
        t.gun_count = 3;
        break;
    case PlaneId::Bf109B:
        t.guns[2] = rifle(420, -kWingGunU);
        t.guns[3] = rifle(420, kWingGunU);
        t.gun_count = 4;
        break;
    case PlaneId::Fury1: // the Yugoslav Fury's underwing pair (est. rounds and rate)
        t.guns[2] = rifle(500, -kWingGunU);
        t.guns[3] = rifle(500, kWingGunU);
        t.gun_count = 4;
        break;
    case PlaneId::Gauntlet2: // the Gladiator's wing Brownings, as a field mod
        t.guns[2] = rifle(400, -kGauntletWingGunU, kGauntletBrowningRpm);
        t.guns[3] = rifle(400, kGauntletWingGunU, kGauntletBrowningRpm);
        t.gun_count = 4;
        break;
    case PlaneId::Gladiator1:          // four Brownings in place of the Vickers and the Lewis guns
        t.guns[0] = rifle(600, -1.1f); // synchronised: 1,000 (est.)
        t.guns[1] = rifle(600, 1.1f);
        t.guns[2] = rifle(400, -kGladiatorWingGunU, kGladiatorBrowningRpm);
        t.guns[3] = rifle(400, kGladiatorWingGunU, kGladiatorBrowningRpm);
        t.gun_count = 4;
        break;
    case PlaneId::Hurricane1: // twelve Brownings: each pair a three, in the same places
        for (GunSpec& g : t.guns) {
            g.rpm = kBrowningRpm * static_cast<float>(kIibBarrels);
            g.rounds = kHurricaneRoundsAGun * kIibBarrels;
            g.barrels = kIibBarrels;
        }
        break;
    case PlaneId::Spitfire1: // two cannon for the inner pairs; the outer pairs stay
        t.guns[0] = kHispano;
        t.guns[0].side_u = -kHispano.side_u;
        t.guns[1] = kHispano;
        t.guns[2].rounds = kBWingRoundsAPair;
        t.guns[3].rounds = kBWingRoundsAPair;
        break;
    case PlaneId::Bf109E3: // the MG 17s as a pair, the hub cannon, the wing MG FFs
        t.guns[0] = kE3Mg17Pair;
        t.guns[1] = kE3MotorCannon;
        break;
    case PlaneId::Bf109F4: // the hub cannon stays; the MG 17s as a pair, a gondola each side
        t.guns[1] = kF4Mg17Pair;
        t.guns[2] = kF4Gondola;
        t.guns[2].side_u = -kF4Gondola.side_u;
        t.guns[3] = kF4Gondola;
        t.gun_count = 4;
        break;
    case PlaneId::Fw190A3: // the outer MG FFs become MG 151/20s
        t.guns[2].rpm = kA6OuterRpm;
        t.guns[2].rounds = kA6OuterRounds;
        t.guns[3].rpm = kA6OuterRpm;
        t.guns[3].rounds = kA6OuterRounds;
        break;
    case PlaneId::Bf110C: // the MG 151/20 pair for the MG FF pair; the MG 17s stay
        t.guns[2] = kG2Cannon;
        break;
    case PlaneId::Ju87D: // a cannon for each wing MG 17, in its place; the rear gun stays
        for (int g = 0; g < 2; ++g) {
            GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            gun = {Calibre::Cannon20, kMg151Rpm, kD5RoundsAGun, gun.side_u, Mount::Fixed, 1};
        }
        break;
    case PlaneId::P40B: // the wing pairs become .50s; the cowl pair stays
        t.guns[2] = kP40bWingFifties;
        t.guns[2].side_u = -kP40bWingFifties.side_u;
        t.guns[3] = kP40bWingFifties;
        break;
    case PlaneId::P40E: // its six .50s are the factory fit: no guns upgrade (owner, E3)
        break;
    case PlaneId::F4F4: // a trade: fewer guns for 32 s on the trigger instead of 18 (owner, F3)
        t.guns[0].rounds = kFm1RoundsAPair;
        t.guns[1].rounds = kFm1RoundsAPair;
        t.gun_count = 2;
        break;
    case PlaneId::P38F: // the XP-49 test-bed's second 20 mm, in the free entry beside the first
        t.guns[3] = t.guns[0];
        t.gun_count = 4;
        break;
    case PlaneId::Beaufighter1: // belt feed for the cannon; the Brownings stay
        t.guns[0].rounds = kBeltFedRoundsAPair;
        t.guns[1].rounds = kBeltFedRoundsAPair;
        break;
    case PlaneId::Spitfire5b: // four cannon, no Brownings
        t.guns[2] = t.guns[0];
        t.guns[3] = t.guns[1];
        t.guns[2].side_u = -kVcOuterCannonU;
        t.guns[3].side_u = kVcOuterCannonU;
        for (GunSpec& g : t.guns) {
            g.rounds = kVcRoundsAGun;
        }
        break;
    case PlaneId::Hurricane2c: // the IID's two 40 mm guns and two aiming Brownings (I1)
        t.guns[0] = kIidVickers;
        t.guns[0].side_u = -kIidVickers.side_u;
        t.guns[1] = kIidVickers;
        t.guns[2] = kIidBrowning;
        t.guns[2].side_u = -kIidBrowning.side_u;
        t.guns[3] = kIidBrowning;
        t.gun_count = 4;
        break;
    case PlaneId::B10B:
    case PlaneId::He111B2:
    case PlaneId::B6A:
    case PlaneId::Do23G:
    case PlaneId::F22A:
    case PlaneId::Heyford:
    case PlaneId::Blenheim1:
        break;
    }
}

void fit_bombs(PlaneType& t, PlaneId plane) noexcept {
    switch (plane) {
    case PlaneId::P12E:
        t.bomb_lb = 116.0f;
        t.bombs = 4;
        break;
    case PlaneId::P26A:
        t.bomb_lb = 100.0f;
        t.bombs = 4;
        break;
    case PlaneId::P36A:
        t.bomb_lb = 100.0f;
        t.bombs = 2;
        break;
    case PlaneId::Ar65E:
        t.bomb_lb = 22.05f; // 10 kg
        t.bombs = 6;
        break;
    case PlaneId::He51B:
    case PlaneId::Bf109B:
        t.bomb_lb = 110.2f; // 50 kg
        t.bombs = 4;
        break;
    case PlaneId::Fury1: // the Nimrod's racks
    case PlaneId::Gauntlet2:
        t.bomb_lb = 20.0f;
        t.bombs = 4;
        break;
    case PlaneId::Gladiator1: // the Swedish J 8's
        t.bomb_lb = 26.46f;   // 12 kg
        t.bombs = 4;
        break;
    case PlaneId::Hurricane1: // the Mk IIB fighter-bomber's
    case PlaneId::Spitfire1:  // a field fit, as on Malta's Spitfire Vcs
        t.bomb_lb = 250.0f;
        t.bombs = 2;
        break;
    case PlaneId::Bf109E3:  // the E-4/B's ETC 500 rack
    case PlaneId::Bf109F4:  // the F-4/B's ETC 250
    case PlaneId::Fw190A3:  // the ETC 501
        t.bomb_lb = 551.0f; // one SC 250, 250 kg
        t.bombs = 1;
        break;
    case PlaneId::Bf110C:   // the C-4/B's two ETC 250 racks
        t.bomb_lb = 551.0f; // 250 kg
        t.bombs = 2;
        break;
    case PlaneId::Ju87D:     // the SC 1000, the D-1's usual centre bomb
        t.bomb_lb = 2205.0f; // 1,000 kg
        t.bombs = 1;
        break;
    case PlaneId::P40B: // the P-40C's belly shackle
    case PlaneId::P40E: // and the P-40E's
        t.bomb_lb = 500.0f;
        t.bombs = 1;
        break;
    case PlaneId::F4F4: // Grumman's bomber loading, under the wings
        t.bomb_lb = 100.0f;
        t.bombs = 2;
        break;
    case PlaneId::P38F: // the F-1's racks under the centre section
        t.bomb_lb = 1000.0f;
        t.bombs = 2;
        break;
    case PlaneId::Beaufighter1: // the Mk VIF's racks
        t.bomb_lb = 250.0f;
        t.bombs = 2;
        break;
    case PlaneId::Hurricane2c: // the IIC fighter-bomber's wing racks
        t.bomb_lb = 500.0f;
        t.bombs = 2;
        break;
    case PlaneId::Spitfire5b: // under the fuselage, as the Vb fighter-bombers carried it
        t.bomb_lb = 500.0f;
        t.bombs = 1;
        break;
    case PlaneId::B10B:
    case PlaneId::He111B2:
    case PlaneId::B6A:
    case PlaneId::Do23G:
    case PlaneId::F22A:
    case PlaneId::Heyford:
    case PlaneId::Blenheim1:
        break;
    }
}

} // namespace

const char* upgrade_key(Upgrade u) noexcept {
    switch (u) {
    case Upgrade::Guns:
        return "guns";
    case Upgrade::Engine:
        return "engine";
    case Upgrade::Fuel:
        return "fuel";
    case Upgrade::Armour:
        return "armour";
    case Upgrade::Bombs:
        return "bombs";
    case Upgrade::Sight:
        return "sight";
    case Upgrade::Suppression:
        return "suppression";
    case Upgrade::Bottle:
        return "bottle";
    case Upgrade::Ammo:
        return "ammo";
    case Upgrade::Ammo2:
        return "ammo2";
    case Upgrade::Flaps:
        return "flaps";
    case Upgrade::RearGunner:
        return "gunner";
    }
    return "?";
}

bool parse_upgrade(std::string_view text, Upgrade& out) noexcept {
    for (int i = 0; i < kUpgrades; ++i) {
        const auto u = static_cast<Upgrade>(i);
        if (text == upgrade_key(u)) {
            out = u;
            return true;
        }
    }
    return false;
}

bool factory_flaps(PlaneId plane) noexcept {
    return plane == PlaneId::P36A || plane == PlaneId::Bf109B || plane == PlaneId::Gladiator1 ||
           plane == PlaneId::Hurricane1 || plane == PlaneId::Spitfire1 ||
           plane == PlaneId::Bf109E3 || plane == PlaneId::Bf109F4 || plane == PlaneId::Fw190A3 ||
           plane == PlaneId::Bf110C || plane == PlaneId::Ju87D ||
           // The US fighters of 1940-42 (#246).
           plane == PlaneId::P40B || plane == PlaneId::P40E || plane == PlaneId::F4F4 ||
           plane == PlaneId::P38F || plane == PlaneId::Beaufighter1 ||
           plane == PlaneId::Hurricane2c || plane == PlaneId::Spitfire5b;
}

bool factory_armour(PlaneId plane) noexcept {
    return plane == PlaneId::P40E || plane == PlaneId::F4F4 || plane == PlaneId::P38F;
}

void armour_effect(PlaneId plane, DamageParams& d, const UpgradeParams& up) noexcept {
    // A wound takes more hitting.
    d.wound_damage /= std::max(0.1f, up.armour_pilot);
    // Sealed tanks halve a leak too (the P-36A's and P-40B's, owner 2026-12-04; the factory armour
    // of the P-40E, F4F-4 and P-38F came with them, owner 2026-12-05).
    if (plane == PlaneId::P36A || plane == PlaneId::P40B || factory_armour(plane)) {
        d.leak_tank_s /= std::max(0.1f, up.sealed_leak);
    }
}

std::vector<PlaneRules> with_factory_fits(std::vector<PlaneRules> roster, const UpgradeParams& up) {
    for (PlaneRules& r : roster) {
        if (factory_armour(r.id)) {
            armour_effect(r.id, r.damage, up);
        }
    }
    return roster;
}

bool factory_fit(PlaneId plane, Upgrade u) noexcept {
    switch (u) {
    case Upgrade::Flaps:
        return factory_flaps(plane);
    case Upgrade::Armour:
        return factory_armour(plane);
    case Upgrade::Guns:
        return plane == PlaneId::P40E; // its six .50s are the fit (owner, E3)
    default:
        return false;
    }
}

bool takes_flaps(PlaneId plane) noexcept {
    return plane == PlaneId::P12E || plane == PlaneId::P26A || plane == PlaneId::Ar65E ||
           plane == PlaneId::He51B || plane == PlaneId::Fury1 || plane == PlaneId::Gauntlet2;
}

bool takes_rear_gunner(PlaneId plane) noexcept {
    const PlaneType& t = plane_type(plane);
    if (t.role != Role::Fighter || t.secret) {
        return false;
    }
    for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
        if (t.guns[static_cast<std::size_t>(g)].mount != Mount::Fixed) {
            return true;
        }
    }
    return false;
}

int upgrade_rows(PlaneId plane) noexcept {
    return upgrade_rows(takes_rear_gunner(plane));
}

bool upgrade_needs(Upgrade u, Upgrade& first) noexcept {
    if (u == Upgrade::Bottle) {
        first = Upgrade::Suppression;
        return true;
    }
    if (u == Upgrade::Ammo2) {
        first = Upgrade::Ammo;
        return true;
    }
    return false;
}

UpgradeRow upgrade_row(int row) noexcept {
    switch (row) {
    case 6:
        return {{Upgrade::Suppression, Upgrade::Bottle}, 2, "FIRE SUPPRESSION"};
    case 7:
        return {{Upgrade::Ammo, Upgrade::Ammo2}, 2, "AMMO BOXES"};
    case 8:
        return {{Upgrade::Flaps, Upgrade::Flaps}, 1, "WING FLAPS"};
    case 9: // shown only on planes with a rear gunner (upgrade_rows)
        return {{Upgrade::RearGunner, Upgrade::RearGunner}, 1, nullptr};
    default:
        break;
    }
    // The first six upgrades are one tier each, in their own order.
    const auto u = static_cast<Upgrade>(std::clamp(row, 0, static_cast<int>(Upgrade::Sight)));
    return {{u, u}, 1, nullptr};
}

const char* upgrade_row_name(PlaneId plane, int row) noexcept {
    const UpgradeRow r = upgrade_row(row);
    return r.name != nullptr ? r.name : upgrade_info(plane, r.tiers[0]).label;
}

int tiers_fitted(UpgradeSet set, int row) noexcept {
    const UpgradeRow r = upgrade_row(row);
    int n = 0;
    while (n < r.count && has_upgrade(set, r.tiers[static_cast<std::size_t>(n)])) {
        ++n;
    }
    return n;
}

Upgrade next_tier(UpgradeSet set, int row) noexcept {
    const UpgradeRow r = upgrade_row(row);
    return r.tiers[static_cast<std::size_t>(std::min(tiers_fitted(set, row), r.count - 1))];
}

std::string tier_marks(UpgradeSet set, int row) {
    const UpgradeRow r = upgrade_row(row);
    std::string out;
    for (int i = 0; r.count > 1 && i < r.count; ++i) {
        out += i < tiers_fitted(set, row) ? "[x]" : "[ ]";
    }
    return out;
}

UpgradeSet cycle_row(UpgradeSet set, int row, int dir) noexcept {
    const UpgradeRow r = upgrade_row(row);
    const int levels = r.count + 1; // with none
    const int level = (tiers_fitted(set, row) + (dir < 0 ? -1 : 1) + levels) % levels;
    auto next = set;
    for (int i = 0; i < r.count; ++i) {
        const UpgradeSet bit = upgrade_bit(r.tiers[static_cast<std::size_t>(i)]);
        next =
            i < level ? static_cast<UpgradeSet>(next | bit) : static_cast<UpgradeSet>(next & ~bit);
    }
    return next;
}

std::string tier_text(Upgrade u, float ammo_step) {
    const auto percent = [ammo_step](int tiers) {
        return std::to_string(
            static_cast<int>(std::lround(ammo_step * 100.0f * static_cast<float>(tiers))));
    };
    switch (u) {
    case Upgrade::Suppression:
        return "TIER 1: NO LIMP MODE AFTER A FIRE.";
    case Upgrade::Bottle:
        return "TIER 2: A SECOND BOTTLE.";
    case Upgrade::Ammo:
        return "TIER 1: +" + percent(1) + "% ROUNDS.";
    case Upgrade::Ammo2:
        return "TIER 2: +" + percent(2) + "% ROUNDS IN ALL.";
    default:
        return {};
    }
}

UpgradeInfo upgrade_info(PlaneId plane, Upgrade u) noexcept {
    if (u == Upgrade::Ammo) {
        return {"LARGER AMMO BOXES", false};
    }
    if (u == Upgrade::Ammo2) {
        return {"EXTRA AMMO BOXES", false};
    }
    if (u == Upgrade::Suppression) {
        return {"FIRE SUPPRESSION", false};
    }
    if (u == Upgrade::Bottle) {
        return {"SECOND BOTTLE", false};
    }
    if (u == Upgrade::Sight) {
        return {"BOMB SIGHT", false};
    }
    if (u == Upgrade::Flaps) {
        // The P-26A's were a real retrofit.
        return {"WING FLAPS", plane == PlaneId::P26A || factory_flaps(plane)};
    }
    if (u == Upgrade::RearGunner) {
        // The real radio operator's gun (design/planes/<id>.md, owner 2026-12-04).
        if (!takes_rear_gunner(plane)) {
            return {};
        }
        return {plane == PlaneId::Ju87D ? "REAR GUNNER (MG 81Z)" : "REAR GUNNER", true};
    }
    for (const PlaneUpgrades& p : kTable) {
        if (p.plane == plane) {
            return p.list[static_cast<std::size_t>(u)];
        }
    }
    return {};
}

PlaneRules fit_plane(PlaneId plane, UpgradeSet set, const FlightParams& base,
                     const DamageParams& damage, const PlaneScale& scale, const UpgradeParams& up) {
    PlaneType t = plane_type(plane);
    DamageParams d = damage;
    if (t.secret) {
        set = 0; // the secret plane takes no upgrades
    }
    if (has_upgrade(set, Upgrade::Guns)) {
        fit_guns(t, plane);
    }
    if (has_upgrade(set, Upgrade::Engine)) {
        t.top_mph *= up.engine_speed;
        t.climb_fpm *= up.engine_climb;
    }
    if (has_upgrade(set, Upgrade::Fuel)) {
        t.endurance_h *= up.fuel_endurance;
    }
    // Armour bought, or fitted at the factory (owner, C6): it's in effect either way.
    if (has_upgrade(set, Upgrade::Armour) || factory_armour(plane)) {
        armour_effect(plane, d, up);
    }
    if (has_upgrade(set, Upgrade::Bombs)) {
        fit_bombs(t, plane);
    }
    // Bigger ammunition boxes for every gun, whichever the guns upgrade left: the rear gunner's
    // too (owner, C5).
    const bool larger = has_upgrade(set, Upgrade::Ammo);
    const int boxes = larger ? 1 + (has_upgrade(set, Upgrade::Ammo2) ? 1 : 0) : 0;
    if (boxes > 0) {
        const float more = 1.0f + up.ammo_step * static_cast<float>(boxes);
        for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
            GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
            gun.rounds = static_cast<int>(std::lround(static_cast<float>(gun.rounds) * more));
        }
    }
    // A rear gunner flies only once bought (owner, #246): without the upgrade its gun isn't
    // carried, so it never fires and takes no hits.
    if (!has_upgrade(set, Upgrade::RearGunner)) {
        int kept = 0;
        for (int g = 0; g < std::min(t.gun_count, kMaxGuns); ++g) {
            const GunSpec gun = t.guns[static_cast<std::size_t>(g)];
            if (gun.mount == Mount::Fixed) {
                t.guns[static_cast<std::size_t>(kept++)] = gun;
            }
        }
        for (int g = kept; g < kMaxGuns; ++g) {
            t.guns[static_cast<std::size_t>(g)] = GunSpec{};
        }
        t.gun_count = kept;
    }
    // Fire suppression spares the engine; the second bottle, with it, gives another use.
    d.clean_extinguish = has_upgrade(set, Upgrade::Suppression);
    d.bottles = 1 + (d.clean_extinguish && has_upgrade(set, Upgrade::Bottle) ? 1 : 0);
    PlaneRules r = derive_plane(t, base, d, scale);
    r.id = plane;
    if (has_upgrade(set, Upgrade::Flaps) && takes_flaps(plane)) {
        r.flight.flap_stall_share = up.flap_stall;
    }
    return r;
}

} // namespace wof
