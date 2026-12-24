#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/flak_listen.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_listen.hpp"
#include "core/iso.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The standard for every sound (#463, design/sound.md): what's outside your plane plays at one
// level, the same in both Sound Modes, fades with distance, and in SIMULATION goes through your
// canopy or open cockpit. One battle with every kind of it, by every planner there is. A new sound
// in any of them turns up here by a name that isn't expected, and a new planner fails the last
// test.

namespace {

struct Heard {
    float level = 0.0f; // the loudest it was: its gain and trim
    float hz = 0.0f;    // the brightest
};
using Sounds = std::map<std::string, Heard>;

constexpr int kCrashAt = 10;
constexpr int kCollideAt = 300;
constexpr int kTicks = 600;

// The plane the camera rides with: its engine, and its wind as it glides, keep your own engine's
// level in each Sound Mode; nothing else of it does.
const std::string kWatchedEngine = "the watched plane's engine";
const std::string kWatchedWind = "the watched plane's wind";
const std::string kWatchedGuns = "the watched plane's guns";
const std::string kWatchedHits = "hits on the watched plane";

// Within a hundredth of `level`, however quiet that is. (By itself doctest's Approx counts from 1,
// so anything near 0 would pass for anything else there.)
doctest::Approx as_loud_as(float level) {
    return doctest::Approx(level).scale(0.0).epsilon(0.01);
}

struct Battle {
    SoundParams p;
    HearMode mode = HearMode::Arcade;
    PlaneId you = PlaneId::Hurricane1; // a closed canopy
    float apart = 1.0f;                // everything this many times as far off
    bool watching = false;             // you're down, the camera on body 2, firing and struck
    bool watched_runs = true;          // its engine; else it glides

    Battle() { // (the ceilings on a crowd turn the nearest down the least: not looked at here)
        p.engine_crowd_db = 20.0f;
        p.gun_crowd_db = 20.0f;
        p.engine_voices = 16;
    }

    [[nodiscard]] Sounds hear() const {
        const Rules rules;
        std::array<Recipe, kEngineFamilies + 1> kept{};
        EngineRecipes recipes;
        for (std::size_t k = 0; k < kept.size(); ++k) {
            kept[k].loop = true;
            recipes.recipe[k] = &kept[k];
        }
        World w;
        const auto add = [&](PlaneId type, float x, float y, bool runs) {
            Body b;
            b.type = static_cast<std::uint8_t>(type);
            b.x = x * apart;
            b.y = y * apart;
            b.z = 10.0f * apart;
            b.throttle = 1.0f;
            b.speed_u_s = 200.0f;
            repair(b, plane_of(rules, b).damage);
            b.engine_on = runs;
            w.bodies.push_back(b);
        };
        add(you, 0.0f, 0.0f, true);
        add(PlaneId::Bf109E3, 0.0f, 300.0f, true); // 1: flies, fires and is hit
        // 2: hits it too; the camera's
        add(PlaneId::Spitfire1, -120.0f, 0.0f, watching && watched_runs);
        add(PlaneId::Bf109E3, 0.0f, -300.0f, false);   // 3: falls, its engine howling
        add(PlaneId::Bf109E3, 200.0f, -200.0f, false); // 4: falls with none
        add(PlaneId::Bf109E3, -200.0f, 200.0f, true);  // 5: its engine's shot out
        add(PlaneId::Bf109E3, 250.0f, 0.0f, false);    // 6: crashes
        add(PlaneId::Bf109E3, -250.0f, 0.0f, false);   // 7 and 8: collide
        add(PlaneId::Spitfire1, -250.0f, 0.0f, false);
        for (const std::size_t falls : {std::size_t{3}, std::size_t{4}}) {
            w.bodies[falls].damage.going_down = true;
        }
        w.bodies[4].damage.engine = 0.0f;
        if (watching) {
            w.bodies[0].outcome = Outcome::Crashed;
        }
        const int eye = watching ? 2 : 0;
        const auto flak = [&](FlakKind kind, float x, float y) {
            FlakGun g;
            g.kind = kind;
            g.x = x * apart;
            g.y = y * apart;
            w.flak.guns.push_back(g);
        };
        flak(FlakKind::MachineGun, 100.0f, 50.0f);
        flak(FlakKind::Heavy, 50.0f, 0.0f);
        Bomb bomb;
        bomb.x = 90.0f * apart;
        bomb.y = -60.0f * apart;
        bomb.z = 9.0f * apart;
        bomb.vy = 200.0f;
        bomb.vz = -30.0f;
        bomb.owner = 1;
        bomb.radius_u = blast_of(500.0f, rules.weapon).radius_u;
        bomb.born = 1;
        w.bombs.push_back(bomb);

        EngineListen engines;
        GunListen guns;
        OtherGuns others;
        HitListen hits;
        BlastListen blasts;
        FlakGuns light;
        GlideListen glide;
        Sounds all;
        const auto note = [&all](const std::string& name, const VoiceParams& v) {
            Heard& h = all[name];
            h.level = std::max(h.level, v.gain * v.trim);
            h.hz = std::max(h.hz, v.muffle_hz);
        };
        for (int tick = 1; tick <= kTicks; ++tick) {
            const std::vector<Body> before = w.bodies;
            w.tick = static_cast<std::uint32_t>(tick);
            w.events.clear();
            for (FlakGun& g : w.flak.guns) {
                const bool fires = g.kind == FlakKind::Heavy ? tick == kCrashAt : tick % 6 == 0;
                g.since_fired_s = fires ? 0.0f : g.since_fired_s + kTickSeconds;
            }
            w.bodies[1].loadout.guns[0].fired += tick % 2;
            w.bodies[2].loadout.guns[0].fired += watching ? tick % 2 : 0;
            const auto struck = [&w](int who, int by) {
                Event e;
                e.kind = EventKind::RoundHitPlane;
                e.who = who;
                e.by = by;
                e.part = static_cast<std::int8_t>(Part::Fuselage);
                e.gun = 0;
                w.events.push_back(e);
            };
            if (tick % 10 == 0) {
                struck(1, 0);
                struck(1, 2);
                if (watching) {
                    struck(2, 1);
                }
            }
            if (tick == kCrashAt) {
                Event e;
                e.kind = EventKind::Blast;
                e.x = 60.0f * apart;
                e.damage = bomb.radius_u;
                w.events.push_back(e);
                e.kind = EventKind::FlakBurst;
                e.y = 100.0f * apart;
                e.z = 12.0f * apart;
                w.events.push_back(e);
                w.bodies[5].damage.engine = 0.0f;
                w.bodies[5].damage.stopped = EngineStop::ShotOut;
                w.bodies[5].engine_on = false;
                w.bodies[6].outcome = Outcome::Crashed;
                w.bodies[6].z = 0.0f;
            }
            if (tick == kCollideAt) {
                Event e;
                e.kind = EventKind::Collision;
                e.who = 7;
                e.by = 8;
                e.x = w.bodies[7].x;
                e.y = w.bodies[7].y;
                e.z = w.bodies[7].z;
                w.events.push_back(e);
            }
            const Body& from = w.bodies[static_cast<std::size_t>(eye)];
            Listener l;
            l.you = 0;
            l.eye = eye;
            l.xf = make_view(to_screen(from.x, from.y, from.z), from.z, 600.0f, 0.25f, 640, 360);
            l.view_w = 640.0f;
            l.mode = mode;
            const auto now = static_cast<std::uint32_t>(tick);
            const GunClocks clocks = GunClocks::world(now);

            hits.collect(w, rules, 0, eye, clocks);
            BlastListen::Tick taken;
            taken.you = 0;
            taken.radius_100lb_u = rules.weapon.blast_radius_u;
            blasts.collect(w, before, clocks, taken);
            light.collect(w, clocks);

            // (what's yours has its own places in each planner: everything else is outside. From
            // the camera only the plane it rides with has any of those places.)
            std::vector<EngineAction> e;
            engines.plan(w.bodies, rules, l, recipes, p, e, RevsClocks::world(now), RevsParams{},
                         48);
            for (const EngineAction& a : e) {
                if (a.kind != EngineAction::Kind::Stop && (watching || a.body != 0)) {
                    note(a.body == 1   ? "an engine"
                         : a.body == 2 ? kWatchedEngine
                         : a.body == 3 ? "an engine howling down"
                         : a.body == 5 ? "an engine dying"
                                       : "engine " + std::to_string(a.body),
                         a.params);
                }
            }
            std::vector<GunVoiceAction> g;
            guns.plan(w.bodies, rules, l, p, clocks, true, g);
            others.plan(GunScene{w.bodies, w.bodies, w.rounds}, rules, l, p, clocks, true, 48,
                        false, g);
            for (const GunVoiceAction& a : g) {
                if (a.voice != kOwnGuns && (a.kind == GunVoiceAction::Kind::Start ||
                                            a.kind == GunVoiceAction::Kind::Set)) {
                    note(a.body == 1   ? "a plane's guns"
                         : a.body == 2 ? kWatchedGuns
                                       : "guns " + std::to_string(a.body),
                         a.params);
                }
            }
            std::vector<HitStreamAction> h;
            hits.plan(w.bodies, l, p, clocks, true, 48, false, h);
            for (const HitStreamAction& a : h) {
                if (a.stream != kHitsOnYou && (a.kind == HitStreamAction::Kind::Start ||
                                               a.kind == HitStreamAction::Kind::Set)) {
                    note(a.stream <= kMaxYourTargets ? "your hits"
                         : a.body == 1               ? "others' hits"
                         : a.body == 2               ? kWatchedHits
                                                     : "hits on " + std::to_string(a.body),
                         a.params);
                }
            }
            std::vector<BlastAction> b;
            blasts.plan(w.bodies, w.bombs, clocks, l, p,
                        {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u},
                        true, 48, false, b);
            for (const BlastAction& a : b) {
                switch (a.kind) {
                case BlastAction::Kind::Blast:
                    note("a bomb's blast", a.params);
                    break;
                case BlastAction::Kind::Crash:
                    note(a.slot == kOwnCrashSlot ? "your crash"
                         : tick < kCollideAt     ? "a crash"
                                                 : "a collision",
                         a.params);
                    break;
                case BlastAction::Kind::Burst:
                    note("a heavy flak burst", a.params);
                    break;
                case BlastAction::Kind::Fire:
                    note("a heavy flak gun", a.params);
                    break;
                case BlastAction::Kind::Rush:
                    note("a bomb's rush", a.params);
                    break;
                case BlastAction::Kind::Set:
                    if (a.slot >= kMaxBlastVoices && a.slot < kOwnCrashSlot) {
                        note("a bomb's rush", a.params); // (it comes in from nothing)
                    }
                    break;
                case BlastAction::Kind::Stop:
                    break;
                }
            }
            std::vector<GunVoiceAction> f;
            light.plan(w.bodies, w, clocks, l, p, true, 48, false, f);
            for (const GunVoiceAction& a : f) {
                if (a.kind == GunVoiceAction::Kind::Start || a.kind == GunVoiceAction::Kind::Set) {
                    note("a light flak gun", a.params);
                }
            }
            std::vector<GlideAction> d;
            glide.plan(w.bodies, rules, l, p, now, true, true, 8, 48, false, d);
            for (const GlideAction& a : d) {
                const bool ridden = a.slot == kGlideWind || a.slot == kGlideProp;
                if (a.kind != GlideAction::Kind::Stop && (watching || !ridden)) {
                    note(a.slot == kGlideWind   ? kWatchedWind
                         : a.slot == kGlideProp ? "a propeller"
                                                : "a falling plane's wind",
                         a.params);
                }
            }
        }
        return all;
    }
};

std::set<std::string> names(const Sounds& s) {
    std::set<std::string> all;
    for (const auto& [name, heard] : s) {
        all.insert(name);
    }
    return all;
}

const std::set<std::string> kOutside{"an engine",
                                     "an engine howling down",
                                     "an engine dying",
                                     "a plane's guns",
                                     "your hits",
                                     "others' hits",
                                     "a bomb's blast",
                                     "a bomb's rush",
                                     "a crash",
                                     "a collision",
                                     "a heavy flak burst",
                                     "a heavy flak gun",
                                     "a light flak gun",
                                     "a falling plane's wind"};

} // namespace

TEST_CASE(
    "The standard: every sound outside your plane is at ARCADE's level in SIMULATION too, and "
    "then through your cockpit: quieter still, and duller") {
    for (const PlaneId you : {PlaneId::Hurricane1, PlaneId::Fury1}) { // (a canopy; open)
        Battle b;
        b.you = you;
        const Sounds arcade = b.hear();
        CHECK(names(arcade) == kOutside);
        b.mode = HearMode::Simulation;
        const Sounds sim = b.hear();
        CHECK(names(sim) == kOutside);
        // Whatever your own engine and guns are turned to there.
        b.p.sim_own_engine = 2.0f;
        b.p.sim_own_guns = 2.0f;
        const Sounds loud = b.hear();
        const Muffle through = cockpit_muffle(cockpit_of(you), b.p);
        for (const auto& [name, heard] : arcade) {
            CAPTURE(name);
            CAPTURE(static_cast<int>(you));
            REQUIRE(sim.count(name) == 1);
            REQUIRE(loud.count(name) == 1);
            CHECK(heard.level > 0.0f);
            CHECK(sim.at(name).level == as_loud_as(heard.level * through.gain));
            CHECK(sim.at(name).hz <= through.hz * 1.001f);
            CHECK(loud.at(name).level == as_loud_as(sim.at(name).level));
        }
    }
}

TEST_CASE(
    "The standard: every sound outside your plane is quieter the farther it is, in both Sound "
    "Modes") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        Battle b;
        b.mode = mode;
        const Sounds here = b.hear();
        b.apart = 3.0f;
        const Sounds far = b.hear();
        CHECK(names(far) == kOutside);
        for (const auto& [name, heard] : here) {
            CAPTURE(name);
            REQUIRE(far.count(name) == 1);
            CHECK(far.at(name).level < 0.75f * heard.level);
            CHECK(far.at(name).hz <= heard.hz);
        }
    }
}

TEST_CASE(
    "The standard: from the camera there's no cockpit, so what's outside is the same in both "
    "Sound Modes, the guns of the plane you watch and the hits on it too; only its engine, and "
    "its wind as it glides, are at your own engine's level in each") {
    for (const bool runs : {true, false}) {
        CAPTURE(runs);
        Battle b;
        b.watching = true;
        b.watched_runs = runs;
        const Sounds arcade = b.hear();
        b.mode = HearMode::Simulation;
        const Sounds sim = b.hear();
        const std::string yours = runs ? kWatchedEngine : kWatchedWind;
        std::set<std::string> from_there = kOutside;
        from_there.erase("your hits"); // (heard as anyone's, from there)
        from_there.insert({yours, kWatchedGuns, kWatchedHits});
        CHECK(names(arcade) == from_there);
        CHECK(names(sim) == from_there);
        const float louder =
            own_engine_gain(HearMode::Simulation, b.p) / own_engine_gain(HearMode::Arcade, b.p);
        CHECK(louder > 1.5f);
        for (const auto& [name, heard] : arcade) {
            CAPTURE(name);
            REQUIRE(sim.count(name) == 1);
            CHECK(heard.level > 0.0f);
            CHECK(sim.at(name).level == as_loud_as(heard.level * (name == yours ? louder : 1.0f)));
            CHECK(sim.at(name).hz == heard.hz);
        }
        // Right beside you, as loud as any other's would be there.
        CHECK(arcade.at(kWatchedHits).level == as_loud_as(b.p.other_hits * b.p.own_guns));
    }
}

TEST_CASE("The standard: every planner of sounds is in the battle above") {
    // A new one: play its sounds in Battle::hear, name them in kOutside, and add it here.
    // (wound_listen plays nothing outside: it's your own hearing.)
    const std::set<std::string> known{"blast", "engine", "flak", "glide", "gun", "hit", "wound"};
    std::set<std::string> found;
    const std::string ending = "_listen.hpp";
    for (const auto& file : std::filesystem::directory_iterator(WOF_CORE_DIR)) {
        const std::string name = file.path().filename().string();
        if (name.size() > ending.size() &&
            name.compare(name.size() - ending.size(), ending.size(), ending) == 0) {
            found.insert(name.substr(0, name.size() - ending.size()));
        }
    }
    CHECK(found == known);
}
