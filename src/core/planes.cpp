#include "core/planes.hpp"

#include <algorithm>
#include <cstddef>

namespace wof {
namespace {

// The v0.1 roster (design/planes.md, with its sources). Figures marked (est.) there are
// estimates.
constexpr std::array<PlaneType, kPlaneTypes> kRoster = {{
    // Boeing P-26A "Peashooter", US fighter, 1934: two .30s (owner, 2026-11-27: the .50 is an
    // upgrade).
    {"p26a",
     "Boeing P-26A",
     Nation::US,
     Role::Fighter,
     1934,
     234.0f,
     2360.0f,
     79.0f, // without flaps: they were a retrofit, here an upgrade
     16.0f,
     1.8f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 500, -1.0f, Mount::Fixed, 1, false, GunType::Browning30, true},
       {Calibre::Rifle, 1000.0f, 500, 1.0f, Mount::Fixed, 1, false, GunType::Browning30, true}}},
     2,
     100.0f,
     2,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P26,
     0.0f,
     1.0f,
     0.0f,
     27400.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Heinkel He 51B, German fighter, 1935 (biplane): two 7.92 mm MG 17s.
    {"he51b",
     "Heinkel He 51B",
     Nation::Germany,
     Role::Fighter,
     1935,
     205.0f,
     2340.0f,
     59.0f, // its 95 km/h landing speed (owner, 2026-12-08, #184)
     13.0f,
     2.0f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 500, -0.4f, Mount::Fixed, 1, false, GunType::Mg17,
        true}, // the troughs (owner, 2026-12-08)
       {Calibre::Rifle, 1000.0f, 500, 0.4f, Mount::Fixed, 1, false, GunType::Mg17, true}}},
     2,
     0.0f, // none as built: the 10 kg bombs were the C-1/C-2's (owner, 2026-12-06)
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::He51,
     0.0f,
     1.0f,
     0.0f,
     25300.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Martin B-10B, US bomber, 1935: three .30s (nose, dorsal, ventral).
    {"b10b",
     "Martin B-10B",
     Nation::US,
     Role::Bomber,
     1935,
     213.0f,
     1380.0f,
     65.0f,
     30.0f,
     6.4f,
     30.0f,
     2,
     {{{Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Nose, 1, false, GunType::Browning30, false},
       {Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Dorsal, 1, false, GunType::Browning30, false},
       {Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Ventral, 1, false, GunType::Browning30, false}}},
     3,
     500.0f,
     4,
     60.0f,
     100.0f,
     160.0f,
     60.0f,
     ModelId::B10,
     193.0f,
     2.0f,
     15000.0f,
     24200.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Heinkel He 111B-2, German bomber, 1937: three 7.92 mm MG 15s.
    {"he111b",
     "Heinkel He 111B-2",
     Nation::Germany,
     Role::Bomber,
     1937,
     230.0f,
     1000.0f,
     75.0f,
     34.0f,
     3.0f,
     30.0f,
     2,
     {{{Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Nose, 1, false, GunType::Mg15, false},
       {Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Dorsal, 1, false, GunType::Mg15, false},
       {Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Ventral, 1, false, GunType::Mg15, false}}},
     3,
     551.0f, // 250 kg
     6,
     60.0f,
     100.0f,
     160.0f,
     60.0f,
     ModelId::He111,
     229.0f,
     2.0f,
     15000.0f,
     22965.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Boeing P-12E, US fighter, 1931 (biplane): two .30s in the deck's troughs, ±0.35 u (owner,
    // 2026-12-08, #185). 244 lb of bombs.
    {"p12e",
     "Boeing P-12E",
     Nation::US,
     Role::Fighter,
     1931,
     189.0f,
     1920.0f, // its initial climb, as Baugher prints it (owner, 2026-12-08, #185)
     55.0f,
     12.0f,
     3.5f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 600, -0.35f, Mount::Fixed, 1, false, GunType::Browning30, true},
       {Calibre::Rifle, 1000.0f, 600, 0.35f, Mount::Fixed, 1, false, GunType::Browning30, true}}},
     2,
     122.0f, // 244 lb in all, the sources' load (owner, 2026-12-06)
     2,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P12,
     0.0f,
     1.0f,
     0.0f,
     26300.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Arado Ar 65E, German fighter, 1933 (biplane): two 7.92 mm MG 17s, no bombs.
    {"ar65",
     "Arado Ar 65E",
     Nation::Germany,
     Role::Fighter,
     1933,
     186.0f,
     2086.0f,
     60.0f,
     13.0f,
     2.3f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 500, -0.5f, Mount::Fixed, 1, false, GunType::Mg17,
        true}, // the troughs (owner, 2026-12-08)
       {Calibre::Rifle, 1000.0f, 500, 0.5f, Mount::Fixed, 1, false, GunType::Mg17, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Ar65,
     0.0f,
     1.0f,
     0.0f,
     24935.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Curtiss P-36A Hawk, US fighter, 1938: one .30 (left) and one .50 (right) over the engine,
    // ±0.4 u (owner, 2026-12-08, #187), no bombs.
    {"p36a",
     "Curtiss P-36A",
     Nation::US,
     Role::Fighter,
     1938,
     313.0f,
     3400.0f,
     74.0f,
     16.0f,
     2.3f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 500, -0.4f, Mount::Fixed, 1, false, GunType::Browning30, true},
       {Calibre::Heavy, 600.0f, 200, 0.4f, Mount::Fixed, 1, false, GunType::Browning50, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P36,
     0.0f,
     1.0f,
     0.0f,
     32700.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Messerschmitt Bf 109B-1, German fighter, 1937: two 7.92 mm MG 17s, no bombs.
    {"bf109b",
     "Messerschmitt Bf 109B",
     Nation::Germany,
     Role::Fighter,
     1937,
     292.0f,
     2200.0f,
     75.0f,
     18.0f,
     1.5f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 500, -0.27f, Mount::Fixed, 1, false, GunType::Mg17,
        true}, // the troughs (owner, 2026-12-08)
       {Calibre::Rifle, 1000.0f, 500, 0.27f, Mount::Fixed, 1, false, GunType::Mg17, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Bf109,
     0.0f,
     1.0f,
     0.0f,
     26575.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Keystone B-6A, US bomber, 1931 (biplane): three .30s; the first raids' US bomber.
    {"b6a",
     "Keystone B-6A",
     Nation::US,
     Role::Bomber,
     1931,
     120.0f,
     690.0f,
     55.0f,
     30.0f,
     8.0f,
     30.0f,
     2,
     {{{Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Nose, 1, false, GunType::Browning30, false},
       {Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Dorsal, 1, false, GunType::Browning30, false},
       {Calibre::Rifle, 1000.0f, 500, 0.0f, Mount::Ventral, 1, false, GunType::Browning30, false}}},
     3,
     500.0f,
     4,
     45.0f,
     75.0f,
     120.0f,
     45.0f,
     ModelId::B6,
     103.0f,
     2.0f,
     12000.0f,
     14100.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Dornier Do 23G, German bomber, 1934: three MG 15s; the first raids' German bomber.
    {"do23g",
     "Dornier Do 23G",
     Nation::Germany,
     Role::Bomber,
     1934,
     160.0f,
     890.0f,
     65.0f,
     32.0f,
     7.5f,
     30.0f,
     2,
     {{{Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Nose, 1, false, GunType::Mg15, false},
       {Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Dorsal, 1, false, GunType::Mg15, false},
       {Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Ventral, 1, false, GunType::Mg15, false}}},
     3,
     551.0f, // 250 kg
     4,
     45.0f,
     75.0f,
     120.0f,
     45.0f,
     ModelId::Do23,
     130.0f,
     2.0f,
     12000.0f,
     13800.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Lockheed Martin F-22A Raptor, US, 2005: the first secret plane. One M61A2 20 mm cannon, twin
    // engines side by side in the fuselage, twice a fighter's HP (owner, 2026-11-30).
    {"f22",
     "Lockheed Martin F-22A Raptor",
     Nation::US,
     Role::Fighter,
     2005,
     1500.0f,
     62000.0f,
     120.0f,
     15.0f,
     3.0f,
     60.0f,
     2,
     {{{Calibre::Cannon20, 6000.0f, 480, 3.0f, Mount::Fixed, 1, false, GunType::M61a2, false}}},
     1,
     0.0f,
     0,
     80.0f,
     80.0f,
     120.0f,
     60.0f,
     ModelId::F22,
     0.0f,
     1.6f, // its true size
     0.0f,
     65000.0f,
     true,
     true,
     PanelKind::Jet},
    // Hawker Fury I, UK fighter, 1931 (biplane): two synchronised Vickers .303s at 850 rounds a
    // minute, no bombs, no flaps (design/planes/fury1.md, owner 2026-12-04).
    {"fury1",
     "Hawker Fury I",
     Nation::UK,
     Role::Fighter,
     1931,
     207.0f,
     2260.0f,
     60.0f,
     13.0f,
     1.7f,
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 600, -0.5f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 600, 0.5f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Fury,
     0.0f,
     1.0f,
     0.0f,
     28000.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Gloster Gauntlet II, UK fighter, 1936 (biplane): two Vickers .303s in the fuselage sides,
    // no bombs, no flaps (design/planes/gauntlet2.md).
    {"gauntlet2",
     "Gloster Gauntlet II",
     Nation::UK,
     Role::Fighter,
     1936,
     230.0f,
     2300.0f,
     55.0f,
     13.0f,
     2.3f,
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 600, -1.0f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 600, 1.0f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Gauntlet,
     0.0f,
     1.0f,
     0.0f,
     33500.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Gloster Gladiator I, UK fighter, 1937 (biplane), as No. 72 Squadron got its first: two
    // Vickers .303s in the fuselage sides and a Lewis under each lower wing with one 97-round
    // drum; flaps from the factory (design/planes/gladiator1.md).
    {"gladiator1",
     "Gloster Gladiator I",
     Nation::UK,
     Role::Fighter,
     1937,
     253.0f,
     2300.0f,
     53.0f, // with its factory flaps
     13.0f,
     2.0f,
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 600, -1.1f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 600, 1.1f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 800.0f, 97, -4.84f, Mount::Fixed, 1, false, GunType::Lewis303, false},
       {Calibre::Rifle, 800.0f, 97, 4.84f, Mount::Fixed, 1, false, GunType::Lewis303, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Gladiator,
     0.0f,
     1.0f,
     0.0f,
     32800.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Hawker Hurricane I, UK fighter, 1938, as flown in 1940 (metal wings, the Rotol
    // constant-speed propeller): eight Browning .303s in the wings as four pairs, each pair twice
    // one gun's 1,150 rounds a minute and 334 rounds; no bombs; flaps from the factory
    // (design/planes/hurricane1.md, owner 2026-12-04).
    {"hurricane1",
     "Hawker Hurricane I",
     Nation::UK,
     Role::Fighter,
     1938,
     316.0f,
     2610.0f,
     70.0f, // with its factory flaps
     17.0f,
     2.8f,
     60.0f,
     1,
     {{{Calibre::Rifle, 2300.0f, 668, -5.0f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 668, 5.0f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 668, -5.9f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 668, 5.9f, Mount::Fixed, 2, false, GunType::Browning303, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Hurricane,
     0.0f,
     1.0f,
     0.0f,
     33500.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Supermarine Spitfire I, UK fighter, 1939, as flown in early 1940 (Merlin III, a
    // constant-speed propeller, 87 octane, no back armour): eight Browning .303s as four pairs,
    // each pair twice one gun's 1,150 rounds a minute and 300 rounds, the inner pairs first; no
    // bombs; flaps from the factory (design/planes/spitfire1.md, owner 2026-12-04).
    {"spitfire1",
     "Supermarine Spitfire I",
     Nation::UK,
     Role::Fighter,
     1939,
     354.0f,
     2895.0f,
     64.0f, // with its factory flaps
     17.0f,
     1.5f,
     60.0f,
     1,
     {{{Calibre::Rifle, 2300.0f, 600, -6.1f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 600, 6.1f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 600, -8.7f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 600, 8.7f, Mount::Fixed, 2, false, GunType::Browning303, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Spitfire,
     0.0f,
     1.0f,
     0.0f,
     34700.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Handley Page Heyford IA, UK bomber, 1933 (biplane): three Lewis .303s at 700 rounds a minute
    // in the nose, dorsal and ventral "dustbin" places, six 97-round drums each (est.); ten 250 lb
    // bombs; the early bombers' toughness (design/planes/heyford.md, owner 2026-12-04).
    {"heyford",
     "Handley Page Heyford",
     Nation::UK,
     Role::Bomber,
     1933,
     142.0f,
     700.0f,
     55.0f, // est., from the B-6A's wing loading
     28.0f,
     8.0f,
     30.0f,
     2,
     {{{Calibre::Rifle, 700.0f, 582, 0.0f, Mount::Nose, 1, false, GunType::Lewis303, false},
       {Calibre::Rifle, 700.0f, 582, 0.0f, Mount::Dorsal, 1, false, GunType::Lewis303, false},
       {Calibre::Rifle, 700.0f, 582, 0.0f, Mount::Ventral, 1, false, GunType::Lewis303, false}}},
     3,
     250.0f,
     10,
     45.0f,
     75.0f,
     120.0f,
     45.0f,
     ModelId::Heyford,
     115.0f,
     2.0f,
     12000.0f,
     21000.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Bristol Blenheim I, UK bomber, 1937: one gunner, a Vickers K at 950 rounds a minute in the
    // dorsal turret; the pilot's fixed Browning in the port wing is carried as data only (raiders
    // never fire fixed guns); four 250 lb bombs (design/planes/blenheim1.md, owner 2026-12-04).
    {"blenheim1",
     "Bristol Blenheim I",
     Nation::UK,
     Role::Bomber,
     1937,
     285.0f,
     1540.0f,
     85.0f, // the measured true stall, flaps up
     30.0f,
     5.6f,
     30.0f,
     2,
     {{{Calibre::Rifle, 1140.0f, 400, -9.5f, Mount::Fixed, 1, false, GunType::Browning303, false},
       {Calibre::Rifle, 950.0f, 400, 0.0f, Mount::Dorsal, 1, false, GunType::VickersK, false}}},
     2,
     250.0f,
     4,
     60.0f,
     100.0f,
     160.0f,
     60.0f,
     ModelId::Blenheim,
     200.0f,
     2.0f,
     15000.0f,
     27280.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Messerschmitt Bf 109E-3, German fighter, 1939 (the hangar's 1931-39 page), as flown in the
    // summer of 1940 (DB 601A, no armour plate): two synchronised 7.92 mm MG 17s over the engine,
    // 1,000 rounds each, and a 20 mm MG FF in each wing with its 60-round drum; no bombs; flaps
    // from the factory (design/planes/bf109e3.md, owner 2026-12-04).
    {"bf109e3",
     "Messerschmitt Bf 109E-3",
     Nation::Germany,
     Role::Fighter,
     1939,
     345.0f,
     2840.0f,
     72.0f, // est.: the measured 81 mph clean less the game's 11% for its factory flaps
     21.0f,
     1.5f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1000.0f, 1000, -0.27f, Mount::Fixed, 1, false, GunType::Mg17, true},
       {Calibre::Rifle, 1000.0f, 1000, 0.27f, Mount::Fixed, 1, false, GunType::Mg17, true},
       {Calibre::Cannon20, 520.0f, 60, -5.38f, Mount::Fixed, 1, false, GunType::MgFf, false},
       {Calibre::Cannon20, 520.0f, 60, 5.38f, Mount::Fixed, 1, false, GunType::MgFf, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Bf109E,
     0.0f,
     1.0f,
     0.0f,
     34100.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Messerschmitt Bf 109F-4, German fighter, 1941, as delivered in 1941 (DB 601E held to 1.3 ata;
    // the 1942 full rating is its engine upgrade): a 20 mm MG 151/20 through the propeller hub,
    // 200 rounds, and two synchronised MG 17s, 500 rounds each; no bombs; flaps from the factory
    // (design/planes/bf109f4.md, owner 2026-12-04).
    {"bf109f4",
     "Messerschmitt Bf 109F-4",
     Nation::Germany,
     Role::Fighter,
     1941,
     395.0f,
     3650.0f,
     77.0f, // est.: the E-3's method, with its factory flaps
     21.0f,
     1.5f,
     60.0f,
     1,
     {{{Calibre::Cannon20, 700.0f, 200, 0.0f, Mount::Fixed, 1, false, GunType::Mg151_20, false},
       {Calibre::Rifle, 1000.0f, 500, -0.28f, Mount::Fixed, 1, false, GunType::Mg17, true},
       {Calibre::Rifle, 1000.0f, 500, 0.28f, Mount::Fixed, 1, false, GunType::Mg17, true}}},
     3,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Bf109F,
     0.0f,
     1.0f,
     0.0f,
     38060.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Focke-Wulf Fw 190A-3, German fighter, 1942, de-rated as measured in mid-1942 (full power is
    // its engine upgrade): six guns in four entries, each gun type at its own rate and rounds: the
    // two synchronised MG 17s as a pair (900 rounds each), the two MG 151/20s in the wing roots as
    // a pair (250 each), and each outer MG FF alone with its 60-round drum; no bombs; flaps from
    // the factory (design/planes/fw190a3.md, owner 2026-12-04).
    {"fw190a3",
     "Focke-Wulf Fw 190A-3",
     Nation::Germany,
     Role::Fighter,
     1942,
     375.0f,
     3050.0f,
     105.0f, // measured, gear and flaps down
     21.0f,
     1.7f,
     60.0f,
     1,
     {{{Calibre::Rifle, 2000.0f, 1800, 0.0f, Mount::Fixed, 2, false, GunType::Mg17, true},
       {Calibre::Cannon20, 1400.0f, 500, 0.0f, Mount::Fixed, 2, false, GunType::Mg151_20, true},
       {Calibre::Cannon20, 520.0f, 60, -6.2f, Mount::Fixed, 1, false, GunType::MgFf, false},
       {Calibre::Cannon20, 520.0f, 60, 6.2f, Mount::Fixed, 1, false, GunType::MgFf, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Fw190,
     0.0f,
     1.0f,
     0.0f,
     34450.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Germany's fighters of 1940-42, the second batch (#246, design/planes/<id>.md, owner
    // 2026-12-04).
    // Messerschmitt Bf 110C, German twin fighter, 1940, as the C-4 of summer 1940 without its crew
    // armour (its upgrade): two DB 601A; four MG 17s in the upper nose as two pairs, each twice one
    // gun's 1,200 rounds a minute and 1,000 rounds; the two MG FF under them as one pair, 2 x 530
    // rounds a minute and 2 x 180 rounds; the radio operator's MG 15 aft. No bombs; flaps from the
    // factory. Hit size by its area against the P-36A, and a fighter's HP times that, each engine
    // a fighter's.
    {"bf110c",
     "Messerschmitt Bf 110C",
     Nation::Germany,
     Role::Fighter,
     1940,
     336.0f,
     2165.0f,
     80.0f, // est., with its factory flaps
     22.0f, // est.
     3.1f,  // est.
     60.0f,
     2,
     {{{Calibre::Rifle, 2400.0f, 2000, -0.4f, Mount::Fixed, 2, false, GunType::Mg17, false},
       {Calibre::Rifle, 2400.0f, 2000, 0.4f, Mount::Fixed, 2, false, GunType::Mg17, false},
       {Calibre::Cannon20, 1060.0f, 360, 0.0f, Mount::Fixed, 2, false, GunType::MgFf, false},
       {Calibre::Rifle, 1000.0f, 750, 0.0f, Mount::Dorsal, 1, false, GunType::Mg15, false}}},
     4,
     0.0f,
     0,
     40.0f,
     56.0f,
     84.0f,
     42.0f,
     ModelId::Bf110,
     0.0f,
     1.4f,
     0.0f,
     32810.0f, // its service ceiling, ft (owner, 2026-12-07, #259)
     false,
     false,
     PanelKind::PreWar,
     0.0f,
     60.0f, // its MG 15's arc, est. (no source; the twin fins block it), level or above
     90.0f,
     0.0f},
    // Junkers Ju 87D-1, German attack plane, 1942, flown as a fighter: an MG 17 in each wing at
    // 1,200 rounds a minute, 1,000 rounds each (est.); the radio operator's MG 81Z twin gun aft,
    // 3,000 rounds a minute for the pair, 2,000 rounds; one SC 500 (500 kg); flaps from the
    // factory; a fighter's hit size and HP; its real ceiling (#259).
    {"ju87d",
     "Junkers Ju 87D",
     Nation::Germany,
     Role::Fighter,
     1942,
     255.0f,
     1500.0f, // est.
     76.0f,   // est., with its factory flaps
     22.0f,   // est.
     2.25f,
     60.0f,
     1,
     {{{Calibre::Rifle, 1200.0f, 1000, -5.0f, Mount::Fixed, 1, false, GunType::Mg17, false},
       {Calibre::Rifle, 1200.0f, 1000, 5.0f, Mount::Fixed, 1, false, GunType::Mg17, false},
       {Calibre::Rifle, 3000.0f, 2000, 0.0f, Mount::Dorsal, 2, false, GunType::Mg81, false}}},
     3,
     1102.0f, // 500 kg
     1,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Ju87,
     0.0f,
     1.0f,
     0.0f,
     24000.0f, // its service ceiling, ft (owner, 2026-12-07, #259)
     false,
     false,
     PanelKind::PreWar,
     335.0f, // the speed its dive brakes hold (Eric Brown; owner, J1)
     45.0f,  // the GSL-K 81's arc each side, up 60 and down 15 (NII VVS)
     60.0f,
     15.0f,
     true,
     10000.0f}, // its approach before the dive (design/planes/ju87d.md)
    // The US fighters of 1940-42 (#246, design/planes/<id>.md, owner 2026-12-04), each with flaps
    // from the factory.
    // Curtiss P-40B, US fighter, 1941: two synchronised .50s in the cowling, 380 rounds each, and
    // two .30s in each wing as a pair, each pair twice one gun's 1,200 rounds a minute and 500
    // rounds; no bombs.
    {"p40b",
     "Curtiss P-40B",
     Nation::US,
     Role::Fighter,
     1941,
     352.0f,
     2860.0f,
     73.0f, // with its factory flaps
     18.0f,
     2.7f,
     60.0f,
     1,
     {{{Calibre::Heavy, 600.0f, 380, -0.35f, Mount::Fixed, 1, false, GunType::Browning50, true},
       {Calibre::Heavy, 600.0f, 380, 0.35f, Mount::Fixed, 1, false, GunType::Browning50, true},
       {Calibre::Rifle, 2400.0f, 1000, -5.3f, Mount::Fixed, 2, false, GunType::Browning30, false},
       {Calibre::Rifle, 2400.0f, 1000, 5.3f, Mount::Fixed, 2, false, GunType::Browning30, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P40,
     0.0f,
     1.0f,
     0.0f,
     32400.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Curtiss P-40E Warhawk, US fighter, 1941: six .50s in the wings, 235 rounds each at 800 a
    // minute, as each wing's inner pair and its outer gun; no bombs. Its armour came from the
    // factory too.
    {"p40e",
     "Curtiss P-40E Warhawk",
     Nation::US,
     Role::Fighter,
     1941,
     362.0f,
     2400.0f,
     80.0f, // with its factory flaps
     20.0f,
     2.3f,
     60.0f,
     1,
     {{{Calibre::Heavy, 1600.0f, 470, -5.18f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 470, 5.18f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 235, -6.09f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 235, 6.09f, Mount::Fixed, 1, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P40E,
     0.0f,
     1.0f,
     0.0f,
     30000.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Grumman F4F-4 Wildcat, US Navy fighter, 1942, flown from the land base like every fighter
    // until naval missions: six .50s in the outer wings, 240 rounds each at 800 a minute, as each
    // wing's inner pair and its outer gun; no bombs. Its armour came from the factory too.
    {"f4f4",
     "Grumman F4F-4 Wildcat",
     Nation::US,
     Role::Fighter,
     1942,
     318.0f,
     1820.0f,
     81.0f, // with its factory flaps
     18.0f,
     4.8f,
     60.0f,
     1,
     {{{Calibre::Heavy, 1600.0f, 480, -5.3f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 480, 5.3f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 240, -7.8f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 240, 7.8f, Mount::Fixed, 1, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Wildcat,
     0.0f,
     1.0f,
     0.0f,
     34000.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Lockheed P-38F Lightning, US twin-engined fighter, 1942, the P-38F-1 standard: one 20 mm
    // Hispano (150 rounds, 650 a minute) and four .50s (500 rounds each, 850 a minute) as two
    // pairs, all in the nose; no bombs. Hit size and HP by area (owner, C1): 1.35 times a fighter's
    // airframe, a fighter's engine each. Its armour came from the factory too.
    {"p38f",
     "Lockheed P-38F Lightning",
     Nation::US,
     Role::Fighter,
     1942,
     395.0f,
     3000.0f,
     100.0f, // the clean 112 less the factory flaps' 11%
     21.0f,
     4.1f,
     60.0f,
     2,
     {{{Calibre::Cannon20, 650.0f, 150, 0.0f, Mount::Fixed, 1, false, GunType::AnM2_20, false},
       {Calibre::Heavy, 1700.0f, 1000, -0.56f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1700.0f, 1000, 0.56f, Mount::Fixed, 2, false, GunType::Browning50, false}}},
     3,
     0.0f,
     0,
     40.0f,
     54.0f,
     81.0f,
     40.5f,
     ModelId::P38,
     0.0f,
     1.35f,
     0.0f,
     39000.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // The UK's fighters of 1940-42 (#246, design/planes/<id>.md, owner 2026-12-04).
    // Bristol Beaufighter IF, UK twin fighter, 1940, the day fighter without radar: four 20 mm
    // Hispanos in the nose with their 60-round drums (two pairs), six Brownings in the wings, four
    // in the starboard wing and two in the port; no rear gun, no bombs; flaps from the factory. A
    // fighter's HP times 1.5 (its hit size), each engine a fighter's.
    {"beaufighter1",
     "Bristol Beaufighter I",
     Nation::UK,
     Role::Fighter,
     1940,
     323.0f,
     1850.0f,
     78.0f, // with its factory flaps (est.)
     24.0f,
     6.4f,
     60.0f,
     2,
     {{{Calibre::Cannon20, 1300.0f, 120, -1.13f, Mount::Fixed, 2, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 1300.0f, 120, 1.13f, Mount::Fixed, 2, false, GunType::HispanoII, false},
       {Calibre::Rifle, 4600.0f, 4000, 13.74f, Mount::Fixed, 4, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 2000, -13.36f, Mount::Fixed, 2, false, GunType::Browning303,
        false}}},
     4,
     0.0f,
     0,
     40.0f,
     60.0f,
     90.0f,
     45.0f,
     ModelId::Beaufighter,
     0.0f,
     1.5f,
     0.0f,
     28900.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Hawker Hurricane IIc, UK fighter, 1941, as its data sheet of August 1941 has it (Merlin XX):
    // four 20 mm Hispanos in the wings, one an entry, 90 rounds each; no bombs; flaps from the
    // factory.
    {"hurricane2c",
     "Hawker Hurricane IIc",
     Nation::UK,
     Role::Fighter,
     1941,
     327.0f,
     2490.0f,
     71.0f, // with its factory flaps (est.)
     18.0f,
     2.2f,
     60.0f,
     1,
     {{{Calibre::Cannon20, 650.0f, 90, -4.7f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 90, 4.7f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 90, -6.3f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 90, 6.3f, Mount::Fixed, 1, false, GunType::HispanoII, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Hurricane2c,
     0.0f,
     1.0f,
     0.0f,
     35600.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Supermarine Spitfire Vb, UK fighter, 1941, as A&AEE tried W3134 (Merlin 45, +9 lb): the B
    // wing's two 20 mm Hispanos with their 60-round drums and four Brownings as two pairs, 350
    // rounds a gun; no bombs; flaps from the factory.
    {"spitfire5b",
     "Supermarine Spitfire Vb",
     Nation::UK,
     Role::Fighter,
     1941,
     371.0f,
     3250.0f,
     65.0f, // with its factory flaps (est.)
     17.0f,
     1.5f,
     60.0f,
     1,
     {{{Calibre::Cannon20, 650.0f, 60, -5.2f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 60, 5.2f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Rifle, 2300.0f, 700, -8.7f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 700, 8.7f, Mount::Fixed, 2, false, GunType::Browning303, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Spitfire5b,
     0.0f,
     1.0f,
     0.0f,
     37500.0f}, // its service ceiling, ft (owner, 2026-12-07, #259)
    // Germany's fighters of 1943-45, batch 1 (#247, design/planes/<id>.md, owner 2026-12-07), each
    // with flaps from the factory, a fighter's hit size and HP, and its own real ceiling.
    // Messerschmitt Bf 109G-6, German fighter, 1943, the G-6 of late 1943 with its DB 605A-1
    // cleared for 1.42 ata (owner, G1): a 20 mm MG 151/20 through the propeller hub, 200 rounds,
    // and two synchronised 13 mm MG 131s over the engine, 300 rounds each, at their traced places;
    // no bombs.
    {"bf109g6",
     "Messerschmitt Bf 109G-6",
     Nation::Germany,
     Role::Fighter,
     1943,
     398.0f,
     3350.0f,
     80.0f, // est.: the E-3's method, with its factory flaps
     22.0f, // est.
     1.4f,  // est.
     60.0f,
     1,
     {{{Calibre::Cannon20, 700.0f, 200, 0.0f, Mount::Fixed, 1, false, GunType::Mg151_20, false},
       {Calibre::Heavy, 750.0f, 300, -0.27f, Mount::Fixed, 1, false, GunType::Mg131, true},
       {Calibre::Heavy, 750.0f, 300, 0.27f, Mount::Fixed, 1, false, GunType::Mg131, true}}},
     3,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Bf109G,
     0.0f,
     1.0f,
     0.0f,
     36700.0f}, // 11,200 m (owner, 2026-12-07)
    // Focke-Wulf Fw 190A-8, German fighter, 1944, with the raised boost every A-8 had from July
    // 1944 (owner, A1): six guns in four entries, as the A-3's: the two synchronised MG 131s as a
    // pair (475 rounds each), the two MG 151/20s in the wing roots as a pair (250 each), and each
    // outer MG 151/20 alone (140 rounds) at its traced place; no bombs.
    {"fw190a8",
     "Focke-Wulf Fw 190A-8",
     Nation::Germany,
     Role::Fighter,
     1944,
     405.0f,
     3500.0f, // est., at the raised boost
     110.0f,  // est., the A-3's measured 105 by the root of the weight
     22.0f,   // est.
     2.1f,    // est.
     60.0f,
     1,
     {{{Calibre::Heavy, 1500.0f, 950, 0.0f, Mount::Fixed, 2, false, GunType::Mg131, true},
       {Calibre::Cannon20, 1400.0f, 500, 0.0f, Mount::Fixed, 2, false, GunType::Mg151_20, true},
       {Calibre::Cannon20, 700.0f, 140, -5.87f, Mount::Fixed, 1, false, GunType::Mg151_20, false},
       {Calibre::Cannon20, 700.0f, 140, 5.87f, Mount::Fixed, 1, false, GunType::Mg151_20, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Fw190A8,
     0.0f,
     1.0f,
     0.0f,
     33800.0f}, // 10.3 km, RLM's service ceiling (owner, 2026-12-07)
    // Focke-Wulf Fw 190F-8, German attack plane, 1944, flown as a fighter (owner, F2: 395 mph
    // clean): the two synchronised MG 131s, 475 rounds each, and the two MG 151/20s in the wing
    // roots, 250 each, one gun an entry at its traced place; one SC 500 (500 kg) on the ETC 501, as
    // the Ju 87D's (owner, F3).
    {"fw190f8",
     "Focke-Wulf Fw 190F-8",
     Nation::Germany,
     Role::Fighter,
     1944,
     395.0f,
     2350.0f, // est.
     105.0f,  // measured on a series F-8, gear and flaps down
     24.0f,   // est.
     1.8f,    // est.
     60.0f,
     1,
     {{{Calibre::Heavy, 750.0f, 475, -0.28f, Mount::Fixed, 1, false, GunType::Mg131, true},
       {Calibre::Heavy, 750.0f, 475, 0.28f, Mount::Fixed, 1, false, GunType::Mg131, true},
       {Calibre::Cannon20, 700.0f, 250, -2.33f, Mount::Fixed, 1, false, GunType::Mg151_20, true},
       {Calibre::Cannon20, 700.0f, 250, 2.33f, Mount::Fixed, 1, false, GunType::Mg151_20, true}}},
     4,
     1102.0f, // 500 kg
     1,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Fw190F8,
     0.0f,
     1.0f,
     0.0f,
     32800.0f, // 10,000 m (owner, 2026-12-07)
     false,
     false,
     PanelKind::PreWar,
     0.0f, // no dive brakes
     0.0f, // no rear gunner
     90.0f,
     0.0f,
     true,
     6000.0f}, // the 1944 approach above light flak (Price; owner, F1)
    // Germany's fighters of 1943-45, batch 2 (#247, design/planes/fw190d9.md, owner 2026-12-07).
    // Focke-Wulf Fw 190D-9, German fighter, 1944, as delivered in late 1944, measured (owner, W1):
    // the two synchronised MG 131s over the engine, 475 rounds each, and the two MG 151/20s in the
    // wing roots, 250 each, one gun an entry at its traced place; no bombs; flaps from the
    // factory; a fighter's hit size and HP; its real ceiling.
    {"fw190d9",
     "Focke-Wulf Fw 190D-9",
     Nation::Germany,
     Role::Fighter,
     1944,
     407.0f,
     3350.0f,
     110.0f, // est., the A-3's measured 105 by the root of the weight
     22.0f,  // est.
     1.8f,   // est.
     60.0f,
     1,
     {{{Calibre::Heavy, 750.0f, 475, -0.33f, Mount::Fixed, 1, false, GunType::Mg131, true},
       {Calibre::Heavy, 750.0f, 475, 0.33f, Mount::Fixed, 1, false, GunType::Mg131, true},
       {Calibre::Cannon20, 700.0f, 250, -2.35f, Mount::Fixed, 1, false, GunType::Mg151_20, true},
       {Calibre::Cannon20, 700.0f, 250, 2.35f, Mount::Fixed, 1, false, GunType::Mg151_20, true}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Fw190D9,
     0.0f,
     1.0f,
     0.0f,
     36400.0f}, // 11,100 m, Focke-Wulf's at combat power (owner, 2026-12-07)
    // The UK's fighters of 1942-43, batch 1 (#247, design/planes/<id>.md, owner 2026-12-07).
    // Hawker Typhoon Ib, UK attack fighter, 1942, as A&AEE tried R.7700 in 1942 (Sabre II, the
    // car-door canopy): four 20 mm Hispanos in the wings, one an entry, 140 rounds each; two 500 lb
    // bombs on its wing racks as built (from October 1942), as the Ju 87D carries its bomb; flaps
    // from the factory, its real armour kit the step to buy (owner). A fighter's hit size and HP
    // (X1).
    {"typhoon1b",
     "Hawker Typhoon Ib",
     Nation::UK,
     Role::Fighter,
     1942,
     394.0f,
     2790.0f,
     78.0f, // est.: Mason's clean 88 less the factory flaps' 11%
     21.0f, // est.
     2.4f,  // est.: 610 mi at 254 mph
     60.0f,
     1,
     {{{Calibre::Cannon20, 650.0f, 140, -6.4f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 140, 6.4f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 140, -8.4f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 140, 8.4f, Mount::Fixed, 1, false, GunType::HispanoII, false}}},
     4,
     500.0f,
     2,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Typhoon,
     0.0f,
     1.0f,
     0.0f,
     32200.0f, // its service ceiling, ft (A&AEE, R.7700)
     false,
     false,
     PanelKind::PreWar,
     0.0f, // no dive brakes
     0.0f,
     90.0f,
     0.0f,
     true,
     8000.0f}, // the RAF's standard 60-degree dive from 8,000 ft (owner, Y1)
    // Supermarine Spitfire IX, UK fighter, 1942, the F IX as A&AEE tried BF274 (Merlin 61, +15 lb
    // combat rating): the C wing's two belt-fed 20 mm Hispanos, 120 rounds each, and four Brownings
    // as two pairs, 350 rounds a gun; no bombs; flaps from the factory.
    {"spitfire9",
     "Supermarine Spitfire IX",
     Nation::UK,
     Role::Fighter,
     1942,
     403.0f,
     3860.0f,
     70.0f, // with its factory flaps (est.)
     17.0f, // est.
     1.6f,  // est.
     60.0f,
     1,
     {{{Calibre::Cannon20, 650.0f, 120, -5.2f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 120, 5.2f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Rifle, 2300.0f, 700, -9.1f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 700, 9.1f, Mount::Fixed, 2, false, GunType::Browning303, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Spitfire9,
     0.0f,
     1.0f,
     0.0f,
     43400.0f}, // its service ceiling, ft (A&AEE, BF274, combat rating)
    // de Havilland Mosquito FB.VI, UK twin fighter-bomber, 1943, the Series 2 with Merlin 25s at
    // +18 lb: four 20 mm Hispanos under the cockpit floor as two pairs, 150 rounds a gun, and four
    // Brownings in the nose as two pairs, 500 rounds a gun; two 500 lb bombs in its bay as built;
    // two crew side by side, no rear gun; flaps from the factory. Hit size 1.4 (the Bf 110C's) and
    // a fighter's HP times that, each engine a fighter's (Q2).
    {"mosquito6",
     "de Havilland Mosquito FB.VI",
     Nation::UK,
     Role::Fighter,
     1943,
     378.0f,
     2850.0f, // est., at the combat rating
     121.0f,  // est., flaps and wheels down at its service load
     24.0f,   // est.
     4.3f,    // est.: 452 gal at 105 gal an hour
     60.0f,
     2,
     {{{Calibre::Cannon20, 1300.0f, 300, -0.55f, Mount::Fixed, 2, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 1300.0f, 300, 0.55f, Mount::Fixed, 2, false, GunType::HispanoII, false},
       {Calibre::Rifle, 2300.0f, 1000, -0.48f, Mount::Fixed, 2, false, GunType::Browning303, false},
       {Calibre::Rifle, 2300.0f, 1000, 0.48f, Mount::Fixed, 2, false, GunType::Browning303,
        false}}},
     4,
     500.0f,
     2,
     40.0f,
     56.0f,
     84.0f,
     42.0f,
     ModelId::Mosquito,
     0.0f,
     1.4f,
     0.0f,
     33000.0f}, // its service ceiling, ft
    // The UK's fighters of 1943-45, batch 2 (#247, design/planes/tempest5.md, owner 2026-12-07).
    // Hawker Tempest V, UK fighter, 1944, the Series 1 as A&AEE tried JN731 (Sabre IIA, +9 lb):
    // four long-barrelled 20 mm Hispano Mk IIs in the wings, one an entry, 150 rounds each inner
    // and 140 outer (AFDU's operational load); no bombs as built; flaps from the factory. A
    // fighter's hit size and HP (X1).
    {"tempest5",
     "Hawker Tempest V",
     Nation::UK,
     Role::Fighter,
     1944,
     432.0f,
     4380.0f,
     75.0f, // the pilot's notes, flaps and wheels down
     21.0f, // est.
     2.2f,  // est.: 132 gal on the range table's sortie
     60.0f,
     1,
     {{{Calibre::Cannon20, 650.0f, 150, -6.3f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 150, 6.3f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 140, -7.0f, Mount::Fixed, 1, false, GunType::HispanoII, false},
       {Calibre::Cannon20, 650.0f, 140, 7.0f, Mount::Fixed, 1, false, GunType::HispanoII, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Tempest5,
     0.0f,
     1.0f,
     0.0f,
     34000.0f}, // its service ceiling, ft (A&AEE, JN731, H4)
    // The US fighters of 1943-45, the first batch (#247, design/planes/<id>.md, owner 2026-12-07):
    // each a fighter's hit size and HP (X1).
    // Republic P-47D Thunderbolt, US fighter, 1943, the D-10/-11 of late 1943 with water injection
    // from the factory, at war emergency power (T1, T2): eight .50s in the wings as four pairs,
    // each twice one gun's 800 rounds a minute and 267 rounds (T3); no bombs.
    {"p47d",
     "Republic P-47D Thunderbolt",
     Nation::US,
     Role::Fighter,
     1943,
     433.0f,
     2750.0f,
     100.0f, // est.: the measured 112 mph clean less the game's 11% for its factory flaps
     21.0f,  // est.
     3.6f,   // est.: 835 mi on internal fuel at long-range cruise
     60.0f,
     1,
     {{{Calibre::Heavy, 1600.0f, 534, -7.07f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 534, 7.07f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 534, -7.85f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 534, 7.85f, Mount::Fixed, 2, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P47,
     0.0f,
     1.0f,
     0.0f,
     40500.0f}, // its service ceiling, ft (the D-10 at 13,234 lb)
    // Grumman F6F-3 Hellcat, US Navy fighter, 1943, flown from the land base like every fighter
    // until naval missions, at the overload fighter weight (N1): six .50s in the outer wings, 400
    // rounds each at 800 a minute, as each wing's inner pair and its outer gun; no bombs.
    {"f6f3",
     "Grumman F6F-3 Hellcat",
     Nation::US,
     Role::Fighter,
     1943,
     380.0f,
     2900.0f,
     86.0f, // measured, power off, with its factory flaps, at 12,243 lb
     19.0f, // est.
     6.0f,  // est.: 955 mi at 160 mph (BuAer)
     60.0f,
     1,
     {{{Calibre::Heavy, 1600.0f, 800, -6.17f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 800, 6.17f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 400, -6.88f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 400, 6.88f, Mount::Fixed, 1, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Hellcat,
     0.0f,
     1.0f,
     0.0f,
     37000.0f}, // its service ceiling, ft (No. 40164, overload, military power)
    // North American P-51B Mustang, US fighter, 1943, the P-51B-1/-5 of winter 1943-44 (V-1650-3):
    // four .50s in the wings, one an entry, 800 rounds a minute each, 350 rounds inboard and 280
    // outboard; no bombs.
    {"p51b",
     "North American P-51B Mustang",
     Nation::US,
     Role::Fighter,
     1943,
     441.0f,
     3600.0f,
     89.0f, // est.: NACA's measured lift for the same wing, with its factory flaps
     21.0f, // est.
     2.8f,  // est.: 750 mi in 2.8 h at maximum cruise power
     60.0f,
     1,
     {{{Calibre::Heavy, 800.0f, 350, -5.22f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 350, 5.22f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 280, -5.67f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 280, 5.67f, Mount::Fixed, 1, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P51B,
     0.0f,
     1.0f,
     0.0f,
     42000.0f}, // its service ceiling, ft (Wright Field)
    // The second batch (#247, design/planes/<id>.md, owner 2026-12-07): a fighter's hit size and HP
    // (X1).
    // Vought F4U-1D Corsair, US Navy fighter, 1944, flown from the land base like every fighter
    // until naval missions, at combat power with the centre-section pylons it was built with (K2):
    // six .50s in the outer wings, 400 rounds each at 800 a minute, as each wing's inner pair and
    // its outer gun; no bombs as built. Its lowered main wheels were its dive brakes (K1).
    {"f4u1d",
     "Vought F4U-1D Corsair",
     Nation::US,
     Role::Fighter,
     1944,
     409.0f,
     3370.0f,
     87.5f, // measured, power off, with its factory flaps, at 12,175 lb
     19.0f, // est.
     5.4f,  // est.: 980 mi at 182 mph (BuAer)
     60.0f,
     1,
     {{{Calibre::Heavy, 1600.0f, 800, -6.5f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 800, 6.5f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 400, -7.16f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 400, 7.16f, Mount::Fixed, 1, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Corsair,
     0.0f,
     1.0f,
     0.0f,
     39300.0f, // its service ceiling, ft (BuAer, normal power, 12,175 lb; H3)
     false,
     false,
     PanelKind::PreWar,
     325.0f, // the speed its wheels-down dive held (A&AEE, Corsair I; K1)
     0.0f,
     90.0f,
     0.0f,
     false},
    // North American P-51D Mustang, US fighter, 1944, the D-15/-20 of late 1944 with the dorsal fin
    // fillet: six .50s in the wings, 800 rounds a minute each, as each inboard gun alone with its
    // 400 rounds and each wing's centre and outboard guns as a pair with 270 rounds a gun; no
    // bombs.
    {"p51d",
     "North American P-51D Mustang",
     Nation::US,
     Role::Fighter,
     1944,
     437.0f,
     3600.0f,
     93.0f, // measured, with its factory flaps and the gear down, at 9,200 lb (D1)
     21.0f, // est.
     3.6f,  // est.: 1,000 mi at 275 mph
     60.0f,
     1,
     {{{Calibre::Heavy, 800.0f, 400, -5.19f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 800.0f, 400, 5.19f, Mount::Fixed, 1, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 540, -5.89f, Mount::Fixed, 2, false, GunType::Browning50, false},
       {Calibre::Heavy, 1600.0f, 540, 5.89f, Mount::Fixed, 2, false, GunType::Browning50, false}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::P51D,
     0.0f,
     1.0f,
     0.0f,
     41600.0f}, // its service ceiling, ft (Wright Field, D-15-NA 44-15342)
    // Japan's (design/japan.md). The nine built lighter than their rivals have less health than
    // other fighters, in the wings, body and tail: 80 to 95% (design/japan.md, Health; the owner
    // agreed to less, 2026-12-22). Their engines have a fighter's.
    // Nakajima A2N3, the Japanese Navy's Type 90 Model 3 carrier fighter, 1933 (biplane): two
    // synchronised 7.7 mm Vickers on top of the nose, two 30 kg bombs under the lower wing. Its
    // figures are proposed (design/planes/a2n.md): the owner's confirmation is pending.
    {"a2n",
     "Nakajima A2N3",
     Nation::Japan,
     Role::Fighter,
     1933,
     182.0f,
     1900.0f, // est.: from 3,000 m in 5 min 45 s
     60.0f,   // est.: a little under what its wing loading suggests
     12.0f,   // est.
     3.0f,
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 500, -0.45f, Mount::Fixed, 1, false, GunType::Vickers303,
        true}, // 500 rounds est.
       {Calibre::Rifle, 850.0f, 500, 0.45f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     2,
     66.0f,
     2,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::A2N,
     0.0f,
     1.0f,
     0.0f,
     29500.0f}, // its service ceiling, ft
    // --- Japan's, from the Ki-10 (design/japan.md) ---
    // Kawasaki Ki-10-II, Japanese Army biplane fighter, 1937 (design/planes/ki10.md): two
    // synchronised 7.7 mm Type 89 on the nose. The turn from the 17 s a captured one was measured
    // at, 8% overweight (est.); the climb below the published mean, which that trial contradicts.
    {"ki10",
     "Kawasaki Ki-10-II",
     Nation::Japan,
     Role::Fighter,
     1937,
     249.0f,
     2600.0f, // est.
     63.0f,   // est.
     15.0f,   // est.
     3.2f,    // est.
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 450, -0.45f, Mount::Fixed, 1, false, GunType::Type89, true},
       {Calibre::Rifle, 850.0f, 450, 0.45f, Mount::Fixed, 1, false, GunType::Type89, true}}},
     2,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Ki10,
     0.0f,
     1.0f,
     0.0f,
     32800.0f},
    // Mitsubishi A5M4, Japanese Navy carrier fighter, 1938, the Type 96 No. 4 with the Kotobuki 41
    // (design/planes/a5m4.md, design/japan.md): two synchronised 7.7 mm guns on the cowling, no
    // bombs. Speed, climb and ceiling are the published ones (Francillon's 235 knots at 3,000 m).
    // Est.: the stall from its wing loading, flaps counted; the turn from trials of its sister, the
    // Ki-33, and the weaker A5M2b (15 s); the endurance on its internal fuel.
    {"a5m4",
     "Mitsubishi A5M4",
     Nation::Japan,
     Role::Fighter,
     1938,
     270.0f,
     2790.0f,
     63.0f, // est.
     14.0f, // est.
     2.7f,  // est.
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 500, -0.4f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 500, 0.4f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     2,
     0.0f,
     0,
     40.0f,
     38.0f,
     57.0f,
     28.5f,
     ModelId::A5M,
     0.0f,
     1.0f,
     0.0f,
     32150.0f},
    // Nakajima Ki-27b (Army Type 97 fighter, Otsu), 1939 (design/planes/ki27b.md): the Japanese
    // service figures, the full circle and the ceiling measured in the Soviet trial of a captured
    // one; the climb is raised from the published mean, the stall counts its factory flaps (est.).
    // Two synchronised 7.7 mm Type 89 low beside the engine, their place (est.).
    {"ki27b",
     "Nakajima Ki-27b",
     Nation::Japan,
     Role::Fighter,
     1939,
     292.0f,
     3300.0f, // est.
     65.0f,   // est.
     12.0f,
     1.8f, // est.
     60.0f,
     1,
     {{{Calibre::Rifle, 850.0f, 500, -0.95f, Mount::Fixed, 1, false, GunType::Type89, true},
       {Calibre::Rifle, 850.0f, 500, 0.95f, Mount::Fixed, 1, false, GunType::Type89, true}}},
     2,
     0.0f,
     0,
     40.0f,
     36.0f,
     54.0f,
     27.0f,
     ModelId::Ki27,
     0.0f,
     1.0f,
     0.0f,
     32900.0f},
    // Mitsubishi A6M2 Model 21, Japanese Navy carrier fighter, late 1940 (design/planes/a6m2.md):
    // two 20 mm Type 99 Mark 1 in the wings with a 60-round drum each, two synchronised 7.7 mm
    // Type 97 on the cowling. The Navy's top speed; a captured one's stall (flaps down) and
    // ceiling; the climb and the turn are est.
    {"a6m2",
     "Mitsubishi A6M2 Zero",
     Nation::Japan,
     Role::Fighter,
     1940,
     331.0f,
     3000.0f, // est.
     69.0f,
     14.0f, // est.
     5.5f,
     60.0f,
     1,
     {{{Calibre::Cannon20, 520.0f, 60, -4.9f, Mount::Fixed, 1, false, GunType::MgFf, false},
       {Calibre::Cannon20, 520.0f, 60, 4.9f, Mount::Fixed, 1, false, GunType::MgFf, false},
       {Calibre::Rifle, 850.0f, 700, -0.62f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 700, 0.62f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     4,
     0.0f,
     0,
     40.0f,
     34.0f,
     51.0f,
     25.5f,
     ModelId::A6M2,
     0.0f,
     1.0f,
     0.0f,
     38500.0f},
    // Nakajima Ki-43-I Otsu, Japanese Army fighter, 1941 (design/planes/ki43.md): one 12.7 mm
    // Ho-103 on the left (its synchronised rate est.) and one 7.7 mm Type 89, both in the nose.
    {"ki43",
     "Nakajima Ki-43-I Hayabusa",
     Nation::Japan,
     Role::Fighter,
     1941,
     308.0f,
     3200.0f, // est.
     61.0f,   // est.
     13.0f,   // est.
     5.1f,    // est.
     60.0f,
     1,
     {{{Calibre::Heavy, 675.0f, 270, -0.55f, Mount::Fixed, 1, false, GunType::Ho103, true},
       {Calibre::Rifle, 850.0f, 500, 0.55f, Mount::Fixed, 1, false, GunType::Type89, true}}},
     2,
     0.0f,
     0,
     40.0f,
     36.0f,
     54.0f,
     27.0f,
     ModelId::Ki43,
     0.0f,
     1.0f,
     0.0f,
     38500.0f},
    // Nakajima Ki-44-II Ko, the Japanese Army's interceptor, 1942 (design/planes/ki44.md): 605 km/h
    // at 5,200 m and 20 m/s by the published tables; two free-firing 12.7 mm Ho-103 in the wings,
    // outside the propeller, and two synchronised 7.7 mm Type 89 in the nose. No turning trial is
    // known: 19 s is from sums of 17 to 20. The endurance is its range over cruise. The stall
    // counts its factory butterfly flaps.
    {"ki44",
     "Nakajima Ki-44-II Shoki",
     Nation::Japan,
     Role::Fighter,
     1942,
     376.0f,
     3940.0f,
     93.0f,
     19.0f, // est.
     2.3f,  // est.
     60.0f,
     1,
     {{{Calibre::Heavy, 900.0f, 250, -4.53f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Heavy, 900.0f, 250, 4.53f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Rifle, 850.0f, 500, -0.61f, Mount::Fixed, 1, false, GunType::Type89, true},
       {Calibre::Rifle, 850.0f, 500, 0.61f, Mount::Fixed, 1, false, GunType::Type89, true}}},
     4,
     0.0f,
     0,
     40.0f,
     40.0f,
     60.0f,
     30.0f,
     ModelId::Ki44,
     0.0f,
     1.0f,
     0.0f,
     36745.0f},
    // Kawasaki Ki-45 KAI Ko, Japanese Army twin fighter, 1942 (design/planes/ki45.md): two 12.7 mm
    // Ho-103 in the nose, a 20 mm Ho-3 in the belly, and the observer's 7.92 mm Type 98 aft (its
    // real arc, from the US report on a captured one). Speed and ceiling as History of War and
    // Airpages give them, the climb at sea level from the US sheet; the stall, turn and endurance
    // are estimates. Hit size by its area, and 90% of a fighter's HP times that, each engine a
    // fighter's.
    {"ki45",
     "Kawasaki Ki-45 KAI Toryu",
     Nation::Japan,
     Role::Fighter,
     1942,
     340.0f,
     2500.0f,
     78.0f, // est.
     20.0f, // est.
     4.7f,  // est.
     60.0f,
     2,
     {{{Calibre::Heavy, 900.0f, 250, -0.36f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Heavy, 900.0f, 250, 0.36f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Cannon20, 400.0f, 100, 0.45f, Mount::Fixed, 1, false, GunType::Ho3, false},
       {Calibre::Rifle, 1000.0f, 1050, 0.0f, Mount::Dorsal, 1, false, GunType::Mg15, false}}},
     4,
     0.0f,
     0,
     40.0f,
     45.0f,
     67.5f,
     33.75f,
     ModelId::Ki45,
     0.0f,
     1.25f,
     0.0f,
     35200.0f,
     false,
     false,
     PanelKind::PreWar,
     0.0f,
     90.0f,
     80.0f,
     20.0f},
    // Kawasaki Ki-61-I Otsu Hien, Japanese Army fighter, 1943 (Ha-40, 1,175 hp): the variant with
    // four 12.7 mm Ho-103s, two in the wings and two on the nose synchronised at three quarters of
    // their free rate (est.), 250 rounds each (design/planes/ki61.md). 590 km/h and 3.65 h from the
    // Otsu's own table; climb and ceiling from the US data sheet 154A; stall est. from the US Navy
    // trial, at full weight with the flaps down; no turn time was found, so that is est. too.
    {"ki61",
     "Kawasaki Ki-61-I Hien",
     Nation::Japan,
     Role::Fighter,
     1943,
     367.0f,
     2440.0f,
     76.0f, // est.
     18.0f, // est.
     3.65f,
     60.0f,
     1,
     {{{Calibre::Heavy, 900.0f, 250, -5.84f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Heavy, 900.0f, 250, 5.84f, Mount::Fixed, 1, false, GunType::Ho103, false},
       {Calibre::Heavy, 675.0f, 250, -0.46f, Mount::Fixed, 1, false, GunType::Ho103, true},
       {Calibre::Heavy, 675.0f, 250, 0.46f, Mount::Fixed, 1, false, GunType::Ho103, true}}},
     4,
     0.0f,
     0,
     40.0f,
     36.0f,
     54.0f,
     27.0f,
     ModelId::Ki61,
     0.0f,
     1.0f,
     0.0f,
     35100.0f},
    // Mitsubishi A6M5 Model 52, Japanese Navy carrier fighter, 1943 (design/planes/a6m5.md): the
    // Navy's top speed at 6,000 m and its ceiling, the US climb at sea level, the stall as measured
    // in the US with the flaps down, brought up to its loaded weight. Two 20 mm Type 99 Mark 2 in
    // the wings, two synchronised 7.7 mm Type 97. Its racks are the bombs upgrade.
    {"a6m5",
     "Mitsubishi A6M5 Zero",
     Nation::Japan,
     Role::Fighter,
     1943,
     351.0f,
     3140.0f,
     71.0f,
     15.0f, // est.
     5.5f,  // est.
     60.0f,
     1,
     {{{Calibre::Cannon20, 480.0f, 100, -4.96f, Mount::Fixed, 1, false, GunType::Type99_2, false},
       {Calibre::Cannon20, 480.0f, 100, 4.96f, Mount::Fixed, 1, false, GunType::Type99_2, false},
       {Calibre::Rifle, 850.0f, 700, -0.55f, Mount::Fixed, 1, false, GunType::Vickers303, true},
       {Calibre::Rifle, 850.0f, 700, 0.55f, Mount::Fixed, 1, false, GunType::Vickers303, true}}},
     4,
     0.0f,
     0,
     40.0f,
     32.0f,
     48.0f,
     24.0f,
     ModelId::A6M5,
     0.0f,
     1.0f,
     0.0f,
     38500.0f},
    // Nakajima Ki-84-I Ko Hayate, the Japanese Army's Type 4 fighter, 1944 (design/planes/ki84.md,
    // design/japan.md): two 20 mm Ho-5 in the wings, two synchronised 12.7 mm Ho-103 over the
    // engine. Speed, turn and ceiling are its Army manual's, the stall a US measurement brought to
    // its loaded weight; the climb, the endurance and the Ho-103's rate are est. The owner's
    // confirmation is pending.
    {"ki84",
     "Nakajima Ki-84-I Hayate",
     Nation::Japan,
     Role::Fighter,
     1944,
     388.0f,
     3000.0f, // est.
     92.0f,
     18.5f,
     3.1f, // est.
     60.0f,
     1,
     {{{Calibre::Cannon20, 750.0f, 150, -5.02f, Mount::Fixed, 1, false, GunType::Ho5, false},
       {Calibre::Cannon20, 750.0f, 150, 5.02f, Mount::Fixed, 1, false, GunType::Ho5, false},
       {Calibre::Heavy, 675.0f, 350, -0.65f, Mount::Fixed, 1, false, GunType::Ho103, true},
       {Calibre::Heavy, 675.0f, 350, 0.65f, Mount::Fixed, 1, false, GunType::Ho103, true}}},
     4,
     0.0f,
     0,
     40.0f,
     36.0f,
     54.0f,
     27.0f,
     ModelId::Ki84,
     0.0f,
     1.0f,
     0.0f,
     36100.0f},
    // Kawanishi N1K2-J Shiden Kai, Japanese Navy land-based interceptor, 1945
    // (design/planes/n1k2.md): its handling manual's approximate top speed at 19,700 ft (330 knots)
    // and climb to 9,800 ft in 2 min 50 s; the stall and turn are (est.), from the N1K1-J's stall
    // and a turn sum. Four belt-fed 20 mm Type 99 Mark 2 in the wings, 200 rounds the inner and 250
    // the outer.
    {"n1k2",
     "Kawanishi N1K2-J Shiden Kai",
     Nation::Japan,
     Role::Fighter,
     1945,
     380.0f,
     3470.0f,
     90.0f, // est.
     18.0f, // est.
     3.5f,
     60.0f,
     1,
     {{{Calibre::Cannon20, 500.0f, 200, -5.68f, Mount::Fixed, 1, false, GunType::Type99_2, false},
       {Calibre::Cannon20, 500.0f, 200, 5.68f, Mount::Fixed, 1, false, GunType::Type99_2, false},
       {Calibre::Cannon20, 500.0f, 250, -6.45f, Mount::Fixed, 1, false, GunType::Type99_2, false},
       {Calibre::Cannon20, 500.0f, 250, 6.45f, Mount::Fixed, 1, false, GunType::Type99_2, false}}},
     4,
     0.0f,
     0,
     40.0f,
     34.0f,
     51.0f,
     25.5f,
     ModelId::N1K2,
     0.0f,
     1.0f,
     0.0f,
     35300.0f},
    // --- end of Japan's ---
    // XF-77 Starling, US easter egg, 1977 (internal id xwing): the game's fictional starfighter,
    // named for its own setting; its shape and figures are inspired by the Incom T-65B X-wing
    // (design/planes/xwing.md). Four L-7 laser cannons, one at each S-foil tip (two upper, two
    // lower), firing red laser bolts with the xwing-laser sound; four wing-pair engines (one
    // engine node a side, so a lost wing takes its pair), more hit points than a fighter's, no
    // bombs.
    {"xwing",
     "XF-77 Starling",
     Nation::US,
     Role::Fighter,
     1977,
     652.0f,   // 1,050 km/h, the maximum atmospheric speed
     40000.0f, // est.: the 3,700 G peak acceleration, kept inside the game's ceiling
     85.0f,    // est.
     8.0f,     // est.
     4.0f,     // est.: enough for a long sortie
     60.0f,
     2,
     {{{Calibre::Cannon20, 1000.0f, 200, -14.4f, Mount::Fixed, 1, true, GunType::XWingLaser, false,
        2.70f},
       {Calibre::Cannon20, 1000.0f, 200, 14.4f, Mount::Fixed, 1, true, GunType::XWingLaser, false,
        2.70f},
       {Calibre::Cannon20, 1000.0f, 200, -14.4f, Mount::Fixed, 1, true, GunType::XWingLaser, false,
        -2.70f},
       {Calibre::Cannon20, 1000.0f, 200, 14.4f, Mount::Fixed, 1, true, GunType::XWingLaser, false,
        -2.70f}}},
     4,
     0.0f,
     0,
     60.0f,
     60.0f,
     100.0f,
     50.0f,
     ModelId::XWing,
     0.0f,
     1.25f, // by area against the P-36A: sqrt((29.7 x 33.8) / (29 x 22)) = 1.25
     0.0f,
     65000.0f,
     true,
     true,
     PanelKind::Starling},
}};

// The lines (design/aircraft_roster.md), in order of the year each plane entered service.
// With the fighters of 1940-42 (#246): the US's P-40B, P-40E, F4F-4 and P-38F; Germany's Bf 109E-3,
// Bf 110C, Bf 109F-4, Fw 190A-3 and Ju 87D; the UK's Beaufighter I, Hurricane IIc and Spitfire Vb.
// With the fighters of 1943-45 (#247), every line is 12 long: the US's P-47D, F6F-3, P-51B, F4U-1D
// and P-51D; Germany's Bf 109G-6, Fw 190A-8, Fw 190F-8 (the A-8 first, by the month each entered
// service: owner, X7) and Fw 190D-9; the UK's Typhoon Ib, Spitfire IX, Mosquito FB.VI and Tempest
// V.
constexpr std::array<PlaneId, 12> kUsLine{
    PlaneId::P12E, PlaneId::P26A, PlaneId::P36A, PlaneId::P40B, PlaneId::P40E,  PlaneId::F4F4,
    PlaneId::P38F, PlaneId::P47D, PlaneId::F6F3, PlaneId::P51B, PlaneId::F4U1D, PlaneId::P51D};
constexpr std::array<PlaneId, 12> kGermanLine{PlaneId::Ar65E,   PlaneId::He51B,   PlaneId::Bf109B,
                                              PlaneId::Bf109E3, PlaneId::Bf110C,  PlaneId::Bf109F4,
                                              PlaneId::Fw190A3, PlaneId::Ju87D,   PlaneId::Bf109G6,
                                              PlaneId::Fw190A8, PlaneId::Fw190F8, PlaneId::Fw190D9};
constexpr std::array<PlaneId, 12> kUkLine{
    PlaneId::Fury1,     PlaneId::Gauntlet2,    PlaneId::Gladiator1,  PlaneId::Hurricane1,
    PlaneId::Spitfire1, PlaneId::Beaufighter1, PlaneId::Hurricane2c, PlaneId::Spitfire5b,
    PlaneId::Typhoon1b, PlaneId::Spitfire9,    PlaneId::Mosquito6,   PlaneId::Tempest5};
// Japan's (design/japan.md): the owner's confirmation is pending.
constexpr std::array<PlaneId, 12> kJapaneseLine{
    PlaneId::A2N3, PlaneId::Ki10, PlaneId::A5M4, PlaneId::Ki27b, PlaneId::A6M2, PlaneId::Ki43,
    PlaneId::Ki45, PlaneId::Ki44, PlaneId::Ki61, PlaneId::A6M5,  PlaneId::Ki84, PlaneId::N1K2};
static_assert(kUsLine.size() <= kMaxLine && kGermanLine.size() <= kMaxLine &&
              kUkLine.size() <= kMaxLine && kJapaneseLine.size() <= kMaxLine);
constexpr std::array<PlaneId, 2> kUsBombers{PlaneId::B6A, PlaneId::B10B};
constexpr std::array<PlaneId, 2> kGermanBombers{PlaneId::Do23G, PlaneId::He111B2};
constexpr std::array<PlaneId, 2> kUkBombers{PlaneId::Heyford, PlaneId::Blenheim1};

} // namespace

const char* nation_name(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return "United States";
    case Nation::UK:
        return "United Kingdom";
    case Nation::Germany:
        return "Germany";
    case Nation::Italy:
        return "Italy";
    case Nation::Japan:
        return "Japan";
    case Nation::USSR:
        return "Soviet Union";
    }
    return "?";
}

const char* nation_adjective(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return "US";
    case Nation::UK:
        return "UK";
    case Nation::Germany:
        return "GERMAN";
    case Nation::Italy:
        return "ITALIAN";
    case Nation::Japan:
        return "JAPANESE";
    case Nation::USSR:
        return "SOVIET";
    }
    return "?";
}

const char* calibre_name(Calibre c) noexcept {
    switch (c) {
    case Calibre::Rifle:
        return ".30";
    case Calibre::Heavy:
        return ".50";
    case Calibre::Cannon20:
        return "20mm";
    case Calibre::Cannon40:
        return "40mm";
    case Calibre::Cannon23:
        return "23mm";
    case Calibre::Cannon30:
    case Calibre::Cannon30L:
        return "30mm";
    case Calibre::Cannon37:
        return "37mm";
    case Calibre::Cannon57:
        return "57mm";
    }
    return "?";
}

const char* gun_type_id(GunType t) noexcept {
    switch (t) {
    case GunType::Browning303:
        return "browning-303";
    case GunType::Vickers303:
        return "vickers-303";
    case GunType::Lewis303:
        return "lewis-303";
    case GunType::VickersK:
        return "vickers-k";
    case GunType::Browning30:
        return "browning-30";
    case GunType::Browning50:
        return "browning-50";
    case GunType::Mg17:
        return "mg17";
    case GunType::Mg15:
        return "mg15";
    case GunType::Mg81:
        return "mg81";
    case GunType::Mg131:
        return "mg131";
    case GunType::MgFf:
        return "mg-ff";
    case GunType::Mg151_20:
        return "mg151-20";
    case GunType::HispanoII:
        return "hispano-ii";
    case GunType::HispanoV:
        return "hispano-v";
    case GunType::AnM2_20:
        return "an-m2-20";
    case GunType::Madsen23:
        return "madsen-23";
    case GunType::Mk108:
        return "mk108";
    case GunType::Mk101:
        return "mk101";
    case GunType::Bk37:
        return "bk37";
    case GunType::VickersS:
        return "vickers-s";
    case GunType::Molins57:
        return "molins-57";
    case GunType::M61a2:
        return "m61a2";
    case GunType::XWingLaser:
        return "xwing-laser";
    case GunType::Type89:
        return "type89";
    case GunType::Ho103:
        return "ho103";
    case GunType::Type3_13:
        return "type3-13";
    case GunType::Type99_2:
        return "type99-2";
    case GunType::Ho5:
        return "ho5";
    case GunType::Ho3:
        return "ho3";
    }
    return "?";
}

const PlaneType& plane_type(PlaneId id) noexcept {
    return kRoster[static_cast<std::size_t>(id)];
}

const PlaneType& plane_type(int index) noexcept {
    return kRoster[static_cast<std::size_t>(std::clamp(index, 0, kPlaneTypes - 1))];
}

std::string_view model_name(PlaneId id) noexcept {
    // The XF-77 Starling has no maker to leave off: its whole name is its designation and name.
    if (id == PlaneId::XWing) {
        return "XF-77 Starling";
    }
    std::string_view name = plane_type(id).name;
    // Nicknames the short name leaves off (#246): "P-40E", not "P-40E Warhawk".
    for (const std::string_view nickname :
         {std::string_view{" Warhawk"}, std::string_view{" Wildcat"},
          std::string_view{" Lightning"}, std::string_view{" Thunderbolt"},
          std::string_view{" Hellcat"}, std::string_view{" Mustang"}, std::string_view{" Corsair"},
          // Japan's (design/japan.md).
          std::string_view{" Zero"}, std::string_view{" Hayabusa"}, std::string_view{" Toryu"},
          std::string_view{" Shoki"}, std::string_view{" Hien"}, std::string_view{" Hayate"},
          std::string_view{" Shiden Kai"}}) {
        if (name.ends_with(nickname)) {
            name.remove_suffix(nickname.size());
        }
    }
    for (const std::string_view maker :
         {std::string_view{"Handley Page "}, std::string_view{"Lockheed Martin "},
          std::string_view{"de Havilland "}, std::string_view{"North American "}}) {
        if (name.starts_with(maker)) {
            return name.substr(maker.size());
        }
    }
    const auto space = name.find(' ');
    return space == std::string_view::npos ? name : name.substr(space + 1);
}

bool find_plane(std::string_view id, PlaneId& out) noexcept {
    for (int i = 0; i < kPlaneTypes; ++i) {
        if (kRoster[static_cast<std::size_t>(i)].id == id) {
            out = static_cast<PlaneId>(i);
            return true;
        }
    }
    return false;
}

Bombers bombers_of(Nation n) noexcept {
    return n == Nation::Germany || n == Nation::Japan ? Bombers{PlaneId::Do23G, PlaneId::He111B2}
           : n == Nation::UK ? Bombers{PlaneId::Heyford, PlaneId::Blenheim1}
                             : Bombers{PlaneId::B6A, PlaneId::B10B};
}

FighterLine fighter_line(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return kUsLine;
    case Nation::Germany:
        return kGermanLine;
    case Nation::UK:
        return kUkLine;
    case Nation::Japan:
        return kJapaneseLine;
    case Nation::Italy:
    case Nation::USSR:
        break;
    }
    return {};
}

int line_step(PlaneId id) noexcept {
    const FighterLine line = fighter_line(plane_type(id).nation);
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::span<const PlaneId> bomber_line(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return kUsBombers;
    case Nation::Germany:
        return kGermanBombers;
    case Nation::UK:
        return kUkBombers;
    case Nation::Italy:
    case Nation::Japan:
    case Nation::USSR:
        break;
    }
    return {};
}

Alliance alliance_of(Nation n) noexcept {
    switch (n) {
    case Nation::US:
    case Nation::UK:
    case Nation::USSR:
        return Alliance::Allied;
    case Nation::Germany:
    case Nation::Italy:
    case Nation::Japan:
        break;
    }
    return Alliance::Axis;
}

bool playable(Nation n) noexcept {
    return !fighter_line(n).empty();
}

Nation next_playable(Nation n, int dir) noexcept {
    constexpr auto count = static_cast<int>(kRosterNations.size());
    int at = 0;
    for (int i = 0; i < count; ++i) {
        at = kRosterNations[static_cast<std::size_t>(i)] == n ? i : at;
    }
    for (int step = 1; step <= count; ++step) {
        const int i = ((at + (dir < 0 ? -step : step)) % count + count) % count;
        if (playable(kRosterNations[static_cast<std::size_t>(i)])) {
            return kRosterNations[static_cast<std::size_t>(i)];
        }
    }
    return n;
}

Foes foes_of(Nation home) noexcept {
    Foes out;
    for (const Nation n : kRosterNations) {
        if (playable(n) && alliance_of(n) != alliance_of(home)) {
            out.nations[static_cast<std::size_t>(out.count++)] = n;
        }
    }
    return out;
}

Nation pick_enemy(Nation home, Rng& rng) noexcept {
    const Foes foes = foes_of(home);
    if (foes.count <= 0) { // nobody to fight: can't happen while the US and Germany are in
        return alliance_of(home) == Alliance::Axis ? Nation::US : Nation::Germany;
    }
    const std::uint32_t i =
        foes.count > 1 ? rng.next_below(static_cast<std::uint32_t>(foes.count)) : 0u;
    return foes.nations[static_cast<std::size_t>(i)];
}

} // namespace wof
