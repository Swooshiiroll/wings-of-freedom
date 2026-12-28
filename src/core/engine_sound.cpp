#include "core/engine_sound.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/world.hpp"

namespace wof {
namespace {

using F = EngineFamily;
using P = PlaneId;

struct FamilyWords {
    const char* id;
    const char* name;
};
constexpr std::array<FamilyWords, kEngineFamilies> kFamilies{{
    {"kestrel", "KESTREL"},
    {"merlin", "MERLIN"},
    {"merlin-2stage", "MERLIN TWO-STAGE"},
    {"mercury", "MERCURY"},
    {"hercules", "HERCULES"},
    {"sabre", "SABRE"},
    {"bmw6", "BMW VI"},
    {"jumo", "JUMO 210/211"},
    {"jumo-213", "JUMO 213"},
    {"db60x", "DB 60X"},
    {"bmw801", "BMW 801"},
    {"allison", "ALLISON V-1710"},
    {"allison-turbo", "ALLISON TURBO"},
    {"wasp", "WASP"},
    {"twin-wasp", "TWIN WASP"},
    {"double-wasp", "DOUBLE WASP"},
    {"double-wasp-turbo", "DOUBLE WASP TURBO"},
    {"cyclone", "CYCLONE"},
    {"kotobuki", "KOTOBUKI"},
    {"sakae", "SAKAE"},
    {"sakae-stacks", "SAKAE STACKS"},
    {"ha109", "HA-109"},
    {"homare", "HOMARE"},
    {"jet", "JET"},
}};

constexpr std::string_view kRecipePrefix = "engine-";

constexpr EngineEntry at(P plane, int step, const char* engine, F family, int rpm, int blades,
                         int reduction, int prop_mm) noexcept {
    return {plane, step, {engine, family, rpm, blades, reduction, 1, prop_mm, false}};
}
// The same, with flame-damping shrouds over its exhausts (decided 44: the Mosquito's).
constexpr EngineEntry shrouded(P plane, int step, const char* engine, F family, int rpm, int blades,
                               int reduction, int prop_mm) noexcept {
    return {plane, step, {engine, family, rpm, blades, reduction, 1, prop_mm, true}};
}

// Every plane and engine step (design/sound_engines.md, Every plane and engine fit, where each
// figure's source is, and which are not confirmed). A boost, fuel or prop step names the engine
// it's fitted to and repeats its figures but a prop's own blades (owner, 2026-12-19). The last
// figure is the prop's diameter, mm (#419, decided 9): its plane doc's (design/planes/) where it
// gives one for this prop (the P-40B's 3.36 m, the Hurricane I's and Spitfire IX's 10 ft 9 in, the
// Bf 109E's 3.1 m, the Fw 190D's 3.5 m, the Mosquito's 12 ft, the Typhoon's three-blade and the
// Tempest's 14 ft, the P-47D's 12 ft 2 in Curtiss and its 13 ft paddle blades from step 1, ...),
// else typical_prop_mm for its blades (the Spitfire I and V, whose docs give none; a step whose
// prop has other blades than the doc's, as the F6F's and F4U's four-blade R-2800-18W).
constexpr std::array kEntries{
    // The US.
    at(P::P12E, 0, "R-1340-17 WASP", F::Wasp, 2250, 2, 10000, 3000),
    at(P::P12E, 1, "R-1340-19 WASP", F::Wasp, 2250, 2, 10000, 3000),
    at(P::P26A, 0, "R-1340-27 WASP", F::Wasp, 2250, 2, 10000, 3000),
    at(P::P26A, 1, "R-1340-33 WASP", F::Wasp, 2250, 2, 10000, 3000),
    at(P::P36A, 0, "R-1830-13 TWIN WASP", F::TwinWasp, 2700, 3, 5625, 3280),
    at(P::P36A, 1, "V-1710-11 TURBO", F::AllisonTurbo, 3000, 3, 5000, 3280),
    at(P::P36A, 2, "R-1830-17 TWIN WASP", F::TwinWasp, 2700, 3, 5625, 3280),
    at(P::P36A, 3, "R-1820-95 CYCLONE", F::Cyclone, 2500, 3, 5625, 3280),
    at(P::P40B, 0, "V-1710-33", F::Allison, 3000, 3, 5000, 3360),
    at(P::P40B, 1, "V-1710-39", F::Allison, 3000, 3, 5000, 3360),
    at(P::P40E, 0, "V-1710-39", F::Allison, 3000, 3, 5000, 3353),
    at(P::P40E, 1, "V-1650-1 MERLIN", F::Merlin, 3000, 3, 4770, 3353),
    at(P::P40E, 2, "V-1710-73", F::Allison, 3000, 3, 5000, 3353),
    at(P::P40E, 3, "V-1710-81", F::Allison, 3000, 3, 5000, 3353),
    at(P::P40E, 4, "V-1710-121", F::Allison, 3000, 4, 5000, 3400),
    at(P::F4F4, 0, "R-1830-86 TWIN WASP", F::TwinWasp, 2700, 3, 5625, 2972),
    at(P::F4F4, 1, "R-1820-56 CYCLONE", F::Cyclone, 2700, 3, 5625, 2972),
    at(P::P38F, 0, "V-1710-49/53", F::AllisonTurbo, 3000, 3, 5000, 3505),
    at(P::P38F, 1, "V-1710-89/91", F::AllisonTurbo, 3000, 3, 5000, 3505),
    at(P::P38F, 2, "V-1710-89/91", F::AllisonTurbo, 3000, 3, 5000, 3505),
    at(P::P38F, 3, "V-1710-75/77", F::AllisonTurbo, 3000, 3, 5000, 3505),
    at(P::P47D, 0, "R-2800-63", F::DoubleWaspTurbo, 2700, 4, 5000, 3708),
    at(P::P47D, 1, "R-2800-63", F::DoubleWaspTurbo, 2700, 4, 5000, 3962),
    at(P::P47D, 2, "R-2800-63", F::DoubleWaspTurbo, 2700, 4, 5000, 3962),
    at(P::P47D, 3, "R-2800-57", F::DoubleWaspTurbo, 2800, 4, 5000, 3962),
    at(P::F6F3, 0, "R-2800-10", F::DoubleWasp, 2700, 3, 5000, 3988),
    at(P::F6F3, 1, "R-2800-10W", F::DoubleWasp, 2700, 3, 5000, 3988),
    at(P::F6F3, 2, "R-2800-18W", F::DoubleWasp, 2800, 4, 5000, 3400),
    at(P::F4U1D, 0, "R-2800-8W", F::DoubleWasp, 2700, 3, 5000, 3988),
    at(P::F4U1D, 1, "R-2800-18W", F::DoubleWasp, 2800, 4, 5000, 3400),
    at(P::P51B, 0, "V-1650-3", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51B, 1, "V-1650-7", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51B, 2, "V-1650-7", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51B, 3, "MERLIN 100", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51B, 4, "V-1650-3", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51D, 0, "V-1650-7", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51D, 1, "V-1650-7", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::P51D, 2, "V-1650-7", F::Merlin2Stage, 3000, 4, 4790, 3404),
    at(P::B6A, 0, "R-1820-1 CYCLONE", F::Cyclone, 1900, 2, 10000, 3000),
    at(P::B10B, 0, "R-1820-33 CYCLONE", F::Cyclone, 2200, 3, 5625, 3280),
    at(P::F22A, 0, "F119-PW-100", F::Jet, 0, 0, 0, 0),
    at(P::XWing, 0, "4L4 FUSIAL", F::Jet, 0, 0, 0, 0),
    // Germany.
    at(P::Ar65E, 0, "BMW VI 7.3Z", F::BmwVI, 1700, 2, 10000, 3000),
    at(P::Ar65E, 1, "BMW VI 7.3Z", F::BmwVI, 1700, 2, 10000, 3000),
    at(P::He51B, 0, "BMW VI 7.3Z", F::BmwVI, 1700, 2, 10000, 3000),
    at(P::He51B, 1, "BMW VI 7.3Z", F::BmwVI, 1700, 2, 10000, 3000),
    at(P::Bf109B, 0, "JUMO 210D", F::Jumo, 2700, 2, 6450, 3000),
    at(P::Bf109B, 1, "KESTREL VI", F::Kestrel, 2700, 2, 5530, 3000),
    at(P::Bf109B, 2, "JUMO 210D", F::Jumo, 2700, 2, 6450, 3000),
    at(P::Bf109B, 3, "JUMO 210GA", F::Jumo, 2700, 2, 6450, 3000),
    at(P::Bf109E3, 0, "DB 601A", F::Db60x, 2400, 3, 6450, 3100),
    at(P::Bf109E3, 1, "DB 601AA", F::Db60x, 2500, 3, 6450, 3100),
    at(P::Bf109E3, 2, "DB 601N", F::Db60x, 2600, 3, 6450, 3100),
    at(P::Bf109E3, 3, "DB 601N", F::Db60x, 2600, 3, 6450, 3100),
    at(P::Bf109F4, 0, "DB 601E", F::Db60x, 2700, 3, 6450, 3000),
    at(P::Bf109F4, 1, "DB 601E", F::Db60x, 2700, 3, 6450, 3000),
    at(P::Bf109F4, 2, "DB 601E", F::Db60x, 2700, 3, 6450, 3000),
    at(P::Fw190A3, 0, "BMW 801D-2", F::Bmw801, 2450, 3, 5430, 3300),
    // 1.42 ata: cleared for 2,700 rpm, take-off and emergency (owner's choice, 2026-12-19).
    at(P::Fw190A3, 1, "BMW 801D-2", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190A3, 2, "DB 603A", F::Db60x, 2700, 3, 5170, 3300),
    at(P::Bf110C, 0, "DB 601A", F::Db60x, 2400, 3, 6450, 3280),
    at(P::Bf110C, 1, "DB 601N", F::Db60x, 2600, 3, 6450, 3280),
    at(P::Bf110C, 2, "DB 601F", F::Db60x, 2700, 3, 6450, 3280),
    at(P::Bf110C, 3, "DB 605B", F::Db60x, 2800, 3, 5940, 3280),
    at(P::Bf110C, 4, "DB 605B", F::Db60x, 2800, 3, 5940, 3280),
    at(P::Ju87D, 0, "JUMO 211J", F::Jumo, 2600, 3, 5950, 3400),
    at(P::Ju87D, 1, "JUMO 211P", F::Jumo, 2700, 3, 5950, 3400),
    at(P::Bf109G6, 0, "DB 605A-1", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Bf109G6, 1, "DB 605A-1", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Bf109G6, 2, "DB 605AM", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Bf109G6, 3, "DB 605AS", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Bf109G6, 4, "DB 605DB", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Bf109G6, 5, "DB 605DC", F::Db60x, 2800, 3, 5940, 3000),
    at(P::Fw190A8, 0, "BMW 801D-2", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190A8, 1, "BMW 801D-2", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190A8, 2, "BMW 801 TS", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190F8, 0, "BMW 801D-2", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190F8, 1, "BMW 801 TS", F::Bmw801, 2700, 3, 5430, 3300),
    at(P::Fw190D9, 0, "JUMO 213A", F::Jumo213, 3250, 3, 4170, 3500),
    at(P::Fw190D9, 1, "JUMO 213A", F::Jumo213, 3250, 3, 4170, 3500),
    at(P::Fw190D9, 2, "JUMO 213A", F::Jumo213, 3250, 3, 4170, 3500),
    at(P::Do23G, 0, "BMW VI U", F::BmwVI, 1700, 2, 6250, 3000),
    at(P::He111B2, 0, "DB 600C", F::Db60x, 2400, 3, 6450, 3280),
    // The UK.
    at(P::Fury1, 0, "KESTREL IIS", F::Kestrel, 2750, 2, 5530, 3000),
    at(P::Fury1, 1, "KESTREL S", F::Kestrel, 2750, 2, 5530, 3000),
    at(P::Fury1, 2, "KESTREL VI", F::Kestrel, 2700, 2, 5530, 3000),
    at(P::Fury1, 3, "KESTREL XVI", F::Kestrel, 3000, 2, 5530, 3000),
    at(P::Gauntlet2, 0, "MERCURY VI S2", F::Mercury, 2750, 2, 5000, 3000),
    at(P::Gauntlet2, 1, "MERCURY VI S2", F::Mercury, 2750, 3, 5000, 3280),
    at(P::Gladiator1, 0, "MERCURY IX", F::Mercury, 2750, 2, 5000, 3000),
    at(P::Gladiator1, 1, "MERCURY VIIIA", F::Mercury, 2750, 3, 5000, 3280),
    at(P::Hurricane1, 0, "MERLIN III", F::Merlin, 3000, 3, 4770, 3277),
    at(P::Hurricane1, 1, "MERLIN III", F::Merlin, 3000, 3, 4770, 3277),
    at(P::Hurricane1, 2, "MERLIN III", F::Merlin, 3000, 3, 4770, 3277),
    at(P::Hurricane1, 3, "PACKARD MERLIN 29", F::Merlin, 3000, 3, 4770, 3277),
    at(P::Spitfire1, 0, "MERLIN III", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Spitfire1, 1, "MERLIN III", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Spitfire1, 2, "MERLIN XX", F::Merlin, 3000, 3, 4200, 3280),
    at(P::Spitfire1, 3, "MERLIN XII", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Beaufighter1, 0, "HERCULES XI", F::Hercules, 2800, 3, 4440, 3886),
    at(P::Beaufighter1, 1, "HERCULES VI", F::Hercules, 2800, 3, 4440, 3886),
    at(P::Hurricane2c, 0, "MERLIN XX", F::Merlin, 3000, 3, 4200, 3280),
    at(P::Hurricane2c, 1, "MERLIN XX", F::Merlin, 3000, 3, 4200, 3280),
    at(P::Spitfire5b, 0, "MERLIN 45", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Spitfire5b, 1, "MERLIN 45", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Spitfire5b, 2, "MERLIN 50M", F::Merlin, 3000, 3, 4770, 3280),
    at(P::Typhoon1b, 0, "SABRE II", F::Sabre, 3700, 3, 2740, 4267),
    at(P::Typhoon1b, 1, "SABRE II", F::Sabre, 3700, 3, 2740, 4267),
    at(P::Typhoon1b, 2, "SABRE IV", F::Sabre, 4000, 4, 2740, 3400),
    at(P::Typhoon1b, 3, "SABRE IIB", F::Sabre, 3850, 4, 2740, 3400),
    at(P::Spitfire9, 0, "MERLIN 61", F::Merlin2Stage, 3000, 4, 4770, 3277),
    at(P::Spitfire9, 1, "MERLIN 66", F::Merlin2Stage, 3000, 4, 4770, 3277),
    at(P::Spitfire9, 2, "MERLIN 70", F::Merlin2Stage, 3000, 4, 4770, 3277),
    at(P::Spitfire9, 3, "MERLIN 66", F::Merlin2Stage, 3000, 4, 4770, 3277),
    shrouded(P::Mosquito6, 0, "MERLIN 25", F::Merlin, 3000, 3, 4200, 3658),
    shrouded(P::Mosquito6, 1, "MERLIN 72", F::Merlin2Stage, 3000, 3, 4200, 3658),
    shrouded(P::Mosquito6, 2, "MERLIN 25", F::Merlin, 3000, 3, 4200, 3658),
    at(P::Tempest5, 0, "SABRE IIA", F::Sabre, 3700, 4, 2740, 4267),
    at(P::Tempest5, 1, "SABRE IV", F::Sabre, 4000, 4, 2740, 4267),
    at(P::Tempest5, 2, "SABRE IIB", F::Sabre, 3850, 4, 2740, 4267),
    at(P::Heyford, 0, "KESTREL IIIS", F::Kestrel, 2700, 2, 5530, 3000),
    at(P::Blenheim1, 0, "MERCURY VIII", F::Mercury, 2750, 3, 5000, 3280),
    // Japan (2026-12-22). The engines' figures are from their own manuals where one is found
    // (design/sound_engines.md, Japan's engines). The Ki-45's Ha-102 is a Mitsubishi, but the
    // Sakae's twin in size, speed and firing order, so it plays the Sakae's; the A6M5's Sakae 21
    // has thrust stacks in place of the collector ring, so a family of its own. The Ki-10's and
    // Ki-61's are licence-built BMW VI and DB 601 lines. The Ki-84 and the N1K2-J as built are held
    // to 2,900 rpm of their engine's 3,000, as service aircraft flew it (design/ladders/).
    at(P::A2N3, 0, "KOTOBUKI 2", F::Kotobuki, 2300, 2, 10000, 2650),
    at(P::A2N3, 1, "HIKARI 1", F::Cyclone, 2150, 2, 10000, 2650),
    at(P::Ki10, 0, "HA-9-II", F::BmwVI, 2000, 3, 10000, 2900),
    at(P::Ki10, 1, "HA-9-II OTSU", F::BmwVI, 2000, 3, 10000, 2900),
    at(P::A5M4, 0, "KOTOBUKI 41", F::Kotobuki, 2600, 3, 6875, 2980),
    at(P::A5M4, 1, "BOOSTED KOTOBUKI 41", F::Kotobuki, 2600, 3, 6875, 2980),
    at(P::Ki27b, 0, "HA-1B", F::Kotobuki, 2600, 2, 6875, 2900),
    at(P::Ki27b, 1, "HA-25", F::Sakae, 2700, 2, 6875, 2900),
    at(P::A6M2, 0, "SAKAE 12", F::Sakae, 2550, 3, 6875, 2900),
    at(P::A6M2, 1, "SAKAE 21", F::Sakae, 2750, 3, 5833, 3050),
    at(P::Ki43, 0, "HA-25", F::Sakae, 2700, 2, 6875, 2900),
    at(P::Ki43, 1, "HA-115", F::Sakae, 2800, 3, 6875, 2800),
    at(P::Ki43, 2, "HA-115-II", F::SakaeStacks, 2800, 3, 6875, 2800),
    at(P::Ki44, 0, "HA-109", F::Ha109, 2650, 3, 6875, 3000),
    at(P::Ki44, 1, "HA-109", F::Ha109, 2650, 3, 6875, 3000),
    at(P::Ki44, 2, "HA-145", F::Homare, 3000, 3, 5000, 3050), // 3 blades, as the plane is drawn
    at(P::Ki45, 0, "HA-102", F::Sakae, 2700, 3, 6875, 2950),  // its gear (est.): the Ha-26's
    at(P::Ki45, 1, "HA-102", F::SakaeStacks, 2700, 3, 6875, 2950),
    at(P::Ki45, 2, "HA-112-II", F::Sakae, 2600, 3, 6330, 3000),
    at(P::Ki61, 0, "HA-40", F::Db60x, 2500, 3, 6450, 3140),
    at(P::Ki61, 1, "HA-140", F::Db60x, 2750, 3, 6450, 3140),
    at(P::A6M5, 0, "SAKAE 21", F::SakaeStacks, 2750, 3, 5833, 3050),
    at(P::A6M5, 1, "KINSEI 62", F::SakaeStacks, 2600, 3, 6330, 3000),
    at(P::Ki84, 0, "HA-45-21", F::Homare, 2900, 4, 5000, 3050),
    at(P::Ki84, 1, "HA-45-21", F::Homare, 3000, 4, 5000, 3050),
    at(P::N1K2, 0, "HOMARE 21", F::Homare, 2900, 4, 5000, 3300),
    at(P::N1K2, 1, "HOMARE 21", F::Homare, 3000, 4, 5000, 3300),
    at(P::N1K2, 2, "HOMARE 23", F::Homare, 3000, 4, 5000, 3300),
};

constexpr Cockpit kOpen = Cockpit::Open;
constexpr Cockpit kClosed = Cockpit::Closed;

// Every plane's cockpit as built, its pilot's for a bomber (design/sound_engines.md, Each plane's
// cockpit, where each one's source is). The Do 23G's is the owner's choice: open, as researched,
// though no source says outright whether its pilots' place was roofed.
constexpr std::array<CockpitEntry, kPlaneTypes> kCockpits{{
    // The US.
    {P::P12E, kOpen},
    {P::P26A, kOpen},
    {P::P36A, kClosed},
    {P::P40B, kClosed},
    {P::P40E, kClosed},
    {P::F4F4, kClosed},
    {P::P38F, kClosed},
    {P::P47D, kClosed},
    {P::F6F3, kClosed},
    {P::F4U1D, kClosed},
    {P::P51B, kClosed},
    {P::P51D, kClosed},
    {P::B6A, kOpen},
    {P::B10B, kClosed},
    {P::F22A, kClosed},
    {P::XWing, kClosed},
    // Germany.
    {P::He51B, kOpen},
    {P::Ar65E, kOpen},
    {P::Bf109B, kClosed},
    {P::Bf109E3, kClosed},
    {P::Bf109F4, kClosed},
    {P::Fw190A3, kClosed},
    {P::Bf110C, kClosed},
    {P::Ju87D, kClosed},
    {P::Bf109G6, kClosed},
    {P::Fw190A8, kClosed},
    {P::Fw190F8, kClosed},
    {P::Fw190D9, kClosed},
    {P::Do23G, kOpen}, // open as researched: the owner's choice, 2026-12-19
    {P::He111B2, kClosed},
    // The UK.
    {P::Fury1, kOpen},
    {P::Gauntlet2, kOpen},
    {P::Gladiator1, kClosed},
    {P::Hurricane1, kClosed},
    {P::Spitfire1, kClosed},
    {P::Beaufighter1, kClosed},
    {P::Hurricane2c, kClosed},
    {P::Spitfire5b, kClosed},
    {P::Typhoon1b, kClosed},
    {P::Spitfire9, kClosed},
    {P::Mosquito6, kClosed},
    {P::Tempest5, kClosed},
    {P::Heyford, kOpen},
    {P::Blenheim1, kClosed},
    // Japan.
    {P::A2N3, kOpen},
    {P::Ki10, kOpen},
    {P::A5M4, kOpen},
    {P::Ki27b, kClosed},
    {P::A6M2, kClosed},
    {P::Ki43, kClosed},
    {P::Ki44, kClosed},
    {P::Ki45, kClosed},
    {P::Ki61, kClosed},
    {P::A6M5, kClosed},
    {P::Ki84, kClosed},
    {P::N1K2, kClosed},
}};

} // namespace

const char* family_id(EngineFamily f) noexcept {
    return kFamilies[static_cast<std::size_t>(f)].id;
}

std::string family_recipe(EngineFamily f) {
    return std::string(kRecipePrefix) + family_id(f);
}

const char* family_name(EngineFamily f) noexcept {
    return kFamilies[static_cast<std::size_t>(f)].name;
}

bool family_of_recipe(std::string_view recipe, EngineFamily& out) noexcept {
    if (!recipe.starts_with(kRecipePrefix)) {
        return false;
    }
    const std::string_view id = recipe.substr(kRecipePrefix.size());
    for (std::size_t i = 0; i < kFamilies.size(); ++i) {
        if (id == kFamilies[i].id) {
            out = static_cast<EngineFamily>(i);
            return true;
        }
    }
    return false;
}

std::span<const EngineEntry> engine_entries() noexcept {
    return kEntries;
}

const EngineEntry* engine_entry(PlaneId plane, int step) noexcept {
    const auto it = std::find_if(kEntries.begin(), kEntries.end(), [&](const EngineEntry& e) {
        return e.plane == plane && e.step == step;
    });
    return it != kEntries.end() ? &*it : nullptr;
}

EngineSound engine_sound(PlaneId plane, const Outfit& outfit) noexcept {
    const EngineEntry* e = engine_entry(plane, outfit.at(FitPart::Engine));
    if (e == nullptr) {
        e = engine_entry(plane, 0);
    }
    EngineSound s = e != nullptr ? e->sound : EngineSound{};
    s.engines = std::max(1, plane_type(plane).engines);
    return s;
}

EngineSound engine_sound(const Fit& fit) noexcept {
    return engine_sound(fit.type, fit.outfit);
}

EngineRow engine_row(const EngineSound& e) noexcept {
    return {e.rpm, e.blades, e.reduction, e.prop_mm, e.shroud};
}

std::int32_t blade_pass_mhz(const EngineSound& e) noexcept {
    if (e.rpm <= 0 || e.blades <= 0 || e.reduction <= 0) {
        return 0;
    }
    // rpm / 60 turns a second, times reduction / 10000, times the blades, in milli-Hz.
    return static_cast<std::int32_t>((std::int64_t{e.rpm} * e.reduction * e.blades + 300) / 600);
}

std::int32_t rpm_factor(const EngineSound& e, const Recipe& recipe) noexcept {
    if (e.rpm <= 0) {
        return kUnity;
    }
    const std::int64_t of = recipe_rpm(recipe);
    return static_cast<std::int32_t>((std::int64_t{e.rpm} * kUnity + of / 2) / of);
}

std::int32_t highcut_q16(float scale) noexcept {
    const float lo = static_cast<float>(kMinHighcutScale) / static_cast<float>(kUnity);
    const float hi = static_cast<float>(kMaxHighcutScale) / static_cast<float>(kUnity);
    return static_cast<std::int32_t>(
        std::lround(std::clamp(scale, lo, hi) * static_cast<float>(kUnity)));
}

EngineTune engine_tune(const EngineSound& e, const Recipe& recipe, float detune,
                       float highcut) noexcept {
    EngineTune t;
    t.rpm_factor = rpm_factor(e, recipe);
    t.prop_mhz = blade_pass_mhz(e);
    t.engines = std::clamp(e.engines, 1, kMaxEngines);
    t.detune =
        t.engines > 1
            ? static_cast<std::int32_t>(std::lround(std::clamp(detune, 0.0f, 0.5f) * 65536.0f))
            : 0;
    t.highcut = highcut_q16(highcut);
    return t;
}

std::span<const CockpitEntry> cockpit_entries() noexcept {
    return kCockpits;
}

Cockpit cockpit_of(PlaneId plane) noexcept {
    const auto it = std::find_if(kCockpits.begin(), kCockpits.end(),
                                 [plane](const CockpitEntry& c) { return c.plane == plane; });
    return it != kCockpits.end() ? it->cockpit : Cockpit::Closed;
}

const char* cockpit_name(Cockpit c) noexcept {
    return c == Cockpit::Open ? "OPEN COCKPIT" : "CLOSED CANOPY";
}

} // namespace wof
