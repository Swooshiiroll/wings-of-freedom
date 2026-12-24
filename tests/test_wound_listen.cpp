#include "core/wound_listen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_sound.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_listen.hpp"
#include "core/net_play.hpp"
#include "core/seats.hpp"
#include "core/tuning.hpp"
#include "core/world.hpp"
#include "core/wound_flight.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

struct Wounded {
    SoundParams p;
    std::vector<Body> bodies = std::vector<Body>(2); // you, and a teammate
    WoundListen listen;
    HearMode mode = HearMode::Arcade;
    std::uint32_t tick = 100;
    int eye = 0;

    WoundHearing frame(std::uint32_t passed = 1) {
        tick += passed;
        return at(GunClocks::world(tick));
    }
    WoundHearing at(const GunClocks& clocks) {
        Listener l;
        l.you = 0;
        l.eye = eye;
        l.view_w = 640.0f;
        l.mode = mode;
        return listen.plan(bodies, l, p, clocks);
    }
    WoundHearing wound(int more = 1) {
        bodies[0].damage.wounds += more;
        return frame();
    }
    // Seconds until the shock's over, from now.
    double clears() {
        for (int t = 1; t < 1'200; ++t) {
            (void)frame();
            if (listen.shock() == 0) {
                return t / 60.0;
            }
        }
        return -1.0;
    }
};

bool clear(const WoundHearing& h) {
    return h == WoundHearing{};
}

} // namespace

TEST_CASE(
    "The shock: a wound drops everything at once to a murmur, and it clears over four seconds, the "
    "second's over five") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        CAPTURE(static_cast<int>(mode));
        Wounded a;
        a.mode = mode;
        CHECK(clear(a.frame()));
        WoundHearing h = a.wound();
        CHECK(a.listen.shock() == 1);
        CHECK(h.ears.hz == doctest::Approx(500.0f));
        CHECK(20.0f * std::log10(h.ears.gain) == doctest::Approx(-8.0f).epsilon(0.001));
        CHECK(h.ringing > 0.0f);
        // Clearer and clearer, never back.
        WoundHearing last = h;
        int ticks = 0;
        while (a.listen.shock() != 0) {
            h = a.frame();
            ++ticks;
            CHECK(h.ears.hz >= last.ears.hz);
            CHECK(h.ears.gain >= last.ears.gain);
            CHECK(h.ringing <= last.ringing);
            last = h;
        }
        CHECK(ticks == 240);
        CHECK(h.ringing == 0.0f);
        CHECK(h.ears.gain == 1.0f);
        // Then the second, from what the first left.
        h = a.wound();
        CHECK(a.listen.shock() == 2);
        CHECK(h.ears.hz == doctest::Approx(500.0f));
        CHECK(a.clears() == doctest::Approx(5.0).epsilon(0.01));
    }
    // Two at once are the second's; one landing in the middle of another's starts it afresh.
    Wounded b;
    (void)b.frame();
    (void)b.wound(2);
    CHECK(b.listen.shock() == 2);
    Wounded c;
    (void)c.frame();
    (void)c.wound();
    for (int t = 0; t < 120; ++t) {
        (void)c.frame();
    }
    CHECK(c.wound().ears.hz == doctest::Approx(500.0f));
    CHECK(c.clears() == doctest::Approx(5.0).epsilon(0.01));
    CHECK(shock_left(0.0f) == 1.0f);
    CHECK(shock_left(1.0f) == 0.0f);
    CHECK(shock_left(0.25f) > 0.8f); // (it holds a moment)
}

TEST_CASE(
    "What stays: in ARCADE everything a little duller for each wound, in SIMULATION the cockpit's "
    "own cutoffs half an octave down") {
    Wounded a;
    (void)a.frame();
    (void)a.wound();
    (void)a.clears();
    CHECK(a.frame().ears == Muffle{7000.0f, 1.0f});
    (void)a.wound();
    (void)a.clears();
    CHECK(a.frame().ears == Muffle{2500.0f, 1.0f});
    CHECK(a.listen.heard_with(a.p, HearMode::Arcade) == a.p);
    // SIMULATION: nothing on the whole, and each cutoff of the cockpit's lower.
    Wounded s;
    s.mode = HearMode::Simulation;
    CHECK(s.listen.heard_with(s.p, s.mode) == s.p);
    (void)s.frame();
    for (int wounds = 1; wounds <= 2; ++wounds) {
        CAPTURE(wounds);
        (void)s.wound();
        const SoundParams dull = s.listen.heard_with(s.p, s.mode); // (from the wound on)
        const float down = std::exp2(-0.5f * static_cast<float>(wounds));
        CHECK(dull.canopy_hz == doctest::Approx(s.p.canopy_hz * down));
        CHECK(dull.open_cockpit_hz == doctest::Approx(s.p.open_cockpit_hz * down));
        CHECK(dull.sim_own_canopy_hz == doctest::Approx(s.p.sim_own_canopy_hz * down));
        CHECK(dull.sim_own_open_cockpit_hz == doctest::Approx(s.p.sim_own_open_cockpit_hz * down));
        SoundParams back = dull; // and nothing else
        back.canopy_hz = s.p.canopy_hz;
        back.open_cockpit_hz = s.p.open_cockpit_hz;
        back.sim_own_canopy_hz = s.p.sim_own_canopy_hz;
        back.sim_own_open_cockpit_hz = s.p.sim_own_open_cockpit_hz;
        back.own_hits_hz = s.p.own_hits_hz; // (below)
        CHECK(back == s.p);
        (void)s.clears();
        CHECK(clear(s.frame()));
    }
    // The tuning turns the ringing off, and nothing else.
    Wounded quiet;
    quiet.p.wound_ringing = 0.0f;
    (void)quiet.frame();
    const WoundHearing h = quiet.wound();
    CHECK(h.ringing == 0.0f);
    CHECK(h.ears.hz == doctest::Approx(500.0f));
}

TEST_CASE("In SIMULATION hits on you are duller for each wound too, and the shock opens to just "
          "there, so nothing jumps as it ends; yours on others go with the rest of the outside") {
    // (a closed canopy, and an open cockpit)
    for (const PlaneId plane : {PlaneId::Spitfire1, PlaneId::Gladiator1}) {
        CAPTURE(static_cast<int>(plane));
        Wounded a;
        a.mode = HearMode::Simulation;
        a.bodies[0].type = static_cast<std::uint8_t>(plane);
        (void)a.frame();
        // Unhurt they're open, as ever.
        CHECK(hits_on_you_heard(a.mode, a.listen.heard_with(a.p, a.mode)).muffle_hz == kOpenHz);
        const auto on_others = [&] {
            const SoundParams with = a.listen.heard_with(a.p, a.mode);
            return outside_hits_heard(HitsBy::You, 0.0f, cockpit_muffle(cockpit_of(plane), with),
                                      with)
                .muffle_hz;
        };
        const float whole = on_others();
        CHECK(whole == cockpit_muffle(cockpit_of(plane), a.p).hz);
        float before = kOpenHz;
        for (int wounds = 1; wounds <= 2; ++wounds) {
            CAPTURE(wounds);
            (void)a.wound();
            const SoundParams dull = a.listen.heard_with(a.p, a.mode);
            const float hz = hits_on_you_heard(a.mode, dull).muffle_hz;
            CHECK(on_others() ==
                  doctest::Approx(whole * std::exp2(-0.5f * static_cast<float>(wounds))));
            CHECK(hz ==
                  doctest::Approx(2.0f * own_engine_muffle(a.mode, cockpit_of(plane), dull).hz));
            CHECK(hz < before);
            CHECK((wounds == 1 || hz == doctest::Approx(before * std::exp2(-0.5f))));
            before = hz;
            // The last of the shock is at that cutoff: let go there, it takes nothing off them.
            WoundHearing last;
            while (a.listen.shock() != 0) {
                const WoundHearing h = a.frame();
                last = a.listen.shock() != 0 ? h : last;
            }
            CHECK(last.ears.hz == doctest::Approx(hz).epsilon(0.02));
            CHECK(last.ears.gain == doctest::Approx(1.0f).epsilon(0.02));
        }
        // From the camera, or patched up: open again.
        a.bodies[0].damage = Damage{};
        (void)a.frame();
        CHECK(a.listen.heard_with(a.p, a.mode).own_hits_hz == kOpenHz);
    }
    // With nothing to stay (sound.wound_cockpit 0) they're left open, and the shock clears to that.
    Wounded none;
    none.mode = HearMode::Simulation;
    none.p.wound_cockpit = 0.0f;
    (void)none.frame();
    (void)none.wound();
    CHECK(none.listen.heard_with(none.p, none.mode) == none.p);
    // In ARCADE everything of the world is duller at once, theirs with it.
    CHECK(none.listen.heard_with(none.p, HearMode::Arcade).own_hits_hz == kOpenHz);
}

TEST_CASE("In SIMULATION nothing you hear from your cockpit slips round the dullness") {
    const Rules rules;
    const SoundParams p;
    std::array<Recipe, kEngineFamilies + 1> kept{};
    EngineRecipes recipes;
    for (std::size_t k = 0; k < kept.size(); ++k) {
        kept[k].loop = true;
        recipes.recipe[k] = &kept[k];
    }
    // Every planner's voices in the busiest scene, wounded and unhurt: the brightest each starts.
    struct Brightest {
        float engines = 0.0f, glide = 0.0f, guns = 0.0f, hits = 0.0f, blasts = 0.0f;
    };
    const auto fly = [&](bool wounded, bool engine) {
        WoundFlight f(rules, WoundScene::Busy);
        WoundListen wounds;
        EngineListen engines;
        GlideListen glide;
        GunListen guns;
        OtherGuns others;
        HitListen hits;
        BlastListen blasts;
        Brightest most;
        const auto heard = [&](float& m, const auto& actions) {
            for (const auto& a : actions) {
                using Kind = typename std::decay_t<decltype(a)>::Kind;
                m = a.kind == Kind::Stop ? m : std::max(m, a.params.muffle_hz);
            }
        };
        while (f.seconds() < f.length_s(p)) {
            f.tick();
            const World& w = f.world();
            std::vector<Body> bodies = w.bodies;
            bodies[0].damage.wounds = wounded ? 1 : 0;
            bodies[0].engine_on = engine;
            const GunClocks clocks = GunClocks::world(f.clock());
            const Listener l = f.listener(HearMode::Simulation);
            const LookParams look;
            hits.collect(w, rules, 0, 0, clocks);
            blasts.collect(
                w, f.before(), clocks,
                {0, rules.weapon.blast_radius_u, look.wreck_steep_deg, look.wreck_shallow_deg, {}});
            (void)wounds.plan(bodies, l, p, clocks);
            const SoundParams heard_with = wounds.heard_with(p, HearMode::Simulation);
            std::vector<EngineAction> e;
            engines.plan(bodies, rules, l, recipes, heard_with, e, RevsClocks::world(f.clock()),
                         RevsParams{}, 48);
            heard(most.engines, e);
            std::vector<GlideAction> g;
            glide.plan(bodies, rules, l, heard_with, f.clock(), true, true, 4, 48, false, g);
            heard(most.glide, g);
            std::vector<GunVoiceAction> s;
            guns.plan(bodies, rules, l, heard_with, clocks, true, s);
            others.plan(GunScene{bodies, bodies, w.rounds}, rules, l, heard_with, clocks, true, 48,
                        false, s);
            for (const GunVoiceAction& a : s) {
                if (a.kind == GunVoiceAction::Kind::Start || a.kind == GunVoiceAction::Kind::Set) {
                    most.guns = std::max(most.guns, a.params.muffle_hz);
                }
            }
            std::vector<HitStreamAction> h;
            hits.plan(bodies, l, heard_with, clocks, true, 48, false, h);
            for (const HitStreamAction& a : h) {
                if (a.kind == HitStreamAction::Kind::Start ||
                    a.kind == HitStreamAction::Kind::Set) {
                    most.hits = std::max(most.hits, a.params.muffle_hz);
                }
            }
            std::vector<BlastAction> b;
            blasts.plan(bodies, w.bombs, clocks, l, heard_with,
                        {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u},
                        true, 48, false, b);
            heard(most.blasts, b);
        }
        return most;
    };
    for (const bool engine : {true, false}) { // (gliding too)
        CAPTURE(engine);
        const Brightest whole = fly(false, engine);
        const Brightest hurt = fly(true, engine);
        const auto duller = [](float was, float now) {
            CHECK(was > 0.0f); // (it's in the scene)
            CHECK(now > 0.0f);
            // (half an octave, or less for what the air has already cut lower: a far blast)
            CHECK(now < was * 0.95f);
        };
        duller(whole.engines, hurt.engines);
        duller(whole.guns, hurt.guns);
        duller(whole.hits, hurt.hits);
        duller(whole.blasts, hurt.blasts);
        if (!engine) {
            duller(whole.glide, hurt.glide);
        }
    }
}

TEST_CASE("The last wound is heard clear, from outside: no shock, no ringing, and nothing dull") {
    Wounded a;
    (void)a.frame();
    (void)a.wound();
    (void)a.wound();
    CHECK_FALSE(clear(a.frame()));
    a.bodies[0].engine_on = false;
    a.bodies[0].damage.going_down = true;
    CHECK(clear(a.wound()));
    CHECK(a.listen.heard_with(a.p, HearMode::Simulation) == a.p);
    a.bodies[0].outcome = Outcome::PilotKilled;
    CHECK(clear(a.frame()));
    // Shot down some other way in the middle of a shock: the same.
    Wounded b;
    (void)b.frame();
    (void)b.wound();
    b.bodies[0].damage.going_down = true;
    CHECK(clear(b.frame()));
}

TEST_CASE(
    "Only yours: a teammate's wounds change nothing, watching them included; gliding, your own "
    "cockpit is still yours") {
    Wounded a;
    (void)a.frame();
    a.bodies[1].damage.wounds = 2;
    CHECK(clear(a.frame()));
    a.eye = 1; // (you're down, watching)
    a.bodies[0].outcome = Outcome::Crashed;
    (void)a.frame();
    a.bodies[1].damage.wounds = 1;
    (void)a.frame();
    a.bodies[1].damage.wounds = 2;
    CHECK(clear(a.frame()));
    Wounded g;
    g.bodies[0].engine_on = false;
    (void)g.frame();
    CHECK(g.wound().ears.hz == doctest::Approx(500.0f));
}

TEST_CASE("It clears wherever it should, in the middle of a shock and long after: a repair, F7, a "
          "landing, a Restart, a new battle, a respawn, the title and the hangar") {
    using Way = std::pair<const char*, std::function<void(Wounded&)>>;
    const auto whole = [](Wounded& a) { a.bodies[0] = Body{}; };
    const std::vector<Way> ways{
        {"a repair, or F7", [&](Wounded& a) { a.bodies[0].damage = Damage{}; }},
        {"landed, patched up, off again",
         [&](Wounded& a) {
             a.bodies[0].outcome = Outcome::ReturnedHome;
             CHECK(clear(a.at(GunClocks::world(a.tick))));
             whole(a);
         }},
        {"a Restart",
         [&](Wounded& a) {
             whole(a);
             a.tick = 0;
         }},
        {"down, watching a teammate, and back",
         [&](Wounded& a) {
             a.bodies[0].outcome = Outcome::Crashed;
             a.eye = 1;
             CHECK(clear(a.frame()));
             whole(a);
             a.eye = 0;
         }},
        {"the title or the hangar",
         [&](Wounded& a) {
             a.listen.reset();
             whole(a);
         }},
        {"another game's clocks", [&](Wounded& a) { whole(a); }},
    };
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        for (const auto& [name, happens] : ways) {
            for (const int into : {30, 600}) {
                CAPTURE(name);
                CAPTURE(into);
                Wounded a;
                a.mode = mode;
                (void)a.frame();
                (void)a.wound();
                for (int t = 0; t < into; ++t) {
                    (void)a.frame();
                }
                happens(a);
                CHECK(clear(a.frame()));
                CHECK(a.listen.heard_with(a.p, mode) == a.p);
                // And the next wound is a first one again.
                (void)a.wound();
                CHECK(a.listen.shock() == 1);
            }
        }
    }
    // Another battle begun already wounded, in the middle of the last one's shock: the dullness,
    // and no shock left over.
    Wounded b;
    (void)b.frame();
    (void)b.wound();
    b.tick = 5;
    const WoundHearing h = b.frame();
    CHECK(h.ears == Muffle{7000.0f, 1.0f});
    CHECK(h.ringing == 0.0f);
    // And a game joined, whose clocks happen to follow on from this one's.
    Wounded c;
    (void)c.frame();
    (void)c.wound();
    CHECK(c.at(GunClocks::client(c.tick + 2, c.tick + 2, c.tick)).ringing == 0.0f);
    CHECK(c.listen.shock() == 0);
}

TEST_CASE("The game held, the shock holds with it, and goes on after") {
    Wounded a;
    (void)a.frame();
    (void)a.wound();
    for (int t = 0; t < 60; ++t) {
        (void)a.frame();
    }
    const WoundHearing held = a.frame();
    for (int t = 0; t < 2'000; ++t) { // a menu: frames, and no ticks
        CHECK(a.frame(0) == held);
    }
    CHECK(a.clears() == doctest::Approx(4.0 - 61.0 / 60.0).epsilon(0.02));
}

TEST_CASE(
    "Joining or taking off wounded, and news over half a second late, leave the dullness and no "
    "shock") {
    Wounded joins;
    joins.bodies[0].damage.wounds = 1;
    WoundHearing h = joins.frame();
    CHECK(joins.listen.shock() == 0);
    CHECK(h.ears == Muffle{7000.0f, 1.0f});
    CHECK(h.ringing == 0.0f);
    CHECK(joins.wound().ringing > 0.0f); // the next is heard
    // The news of you, held up: your own clock went on by itself.
    for (const std::uint32_t gap : {std::uint32_t{20}, std::uint32_t{45}}) {
        CAPTURE(gap);
        Wounded a;
        std::uint32_t own = 1'000;
        const std::uint32_t newest = 900;
        (void)a.at(GunClocks::client(own, newest, newest - 6));
        for (std::uint32_t t = 0; t < gap; ++t) { // no snapshot
            (void)a.at(GunClocks::client(++own, newest, newest));
        }
        a.bodies[0].damage.wounds = 1;
        h = a.at(GunClocks::client(++own, newest + gap, newest));
        CHECK((a.listen.shock() == 1) == (gap == 20));
        CHECK((h.ringing > 0.0f) == (gap == 20));
        CHECK(h.ears.hz < 7001.0f);
    }
}

TEST_CASE("A joined game hears its wounds as the host deals them, once each, through lost and late "
          "snapshots, and none of the last game's") {
    Rules rules;
    World w;
    for (int s = 0; s < 2; ++s) {
        rules.add_fit(Fit{PlaneId::Spitfire1, Outfit{}});
    }
    const auto begin = [&] {
        w = World{};
        start_seats(w, rules, 2, 0b11u);
        for (Body& b : w.bodies) {
            b.z = 150.0f;
        }
    };
    begin();
    GameStart start;
    start.seed = 5;
    start.occupied = 0b11u;
    start.rules = w.match.rules;
    start.fits = rules.fits;
    Rules theirs;
    add_fits(theirs, start);
    HostSync host(2);
    WoundListen listen; // the player's, kept from game to game as the front end keeps it
    std::vector<std::pair<int, std::vector<std::uint8_t>>> on_way;
    int sent = 0;
    struct Heard {
        int shocks = 0;
        int most = 0;
        bool ringing = false;
        WoundHearing last;
    };
    const auto run = [&](ClientSync& player, int from, int until, const auto& happens) {
        Heard heard;
        int was = 0;
        for (int t = from; t < until; ++t) {
            happens(t);
            host.inputs(1, player.tick(InputCommand{}, theirs));
            step(w, host.commands(InputCommand{}), rules);
            host.stepped(w);
            if (HostSync::snapshot_tick(w.tick, 30.0f) && ++sent % 5 != 0) {
                on_way.push_back({t + 3 + (sent % 3), encode(host.snapshot(w, 1))});
            }
            for (std::size_t i = 0; i < on_way.size();) {
                if (on_way[i].first > t) {
                    ++i;
                    continue;
                }
                Snapshot s;
                if (decode(on_way[i].second, s)) {
                    player.on_snapshot(s, theirs);
                }
                on_way.erase(on_way.begin() + static_cast<std::ptrdiff_t>(i));
            }
            const World& seen = player.world();
            if (seen.bodies.size() < 2) {
                continue;
            }
            Listener l;
            l.you = 1;
            l.eye = 1;
            l.view_w = 640.0f;
            heard.last =
                listen.plan(seen.bodies, l, {},
                            GunClocks::client(player.sequence(), player.newest(), player.shown()));
            // (a shock begins as its number goes up, or over)
            heard.shocks += listen.shock() > was ? 1 : 0;
            was = listen.shock();
            heard.most = std::max(heard.most, listen.wounds());
            heard.ringing = heard.ringing || heard.last.ringing > 0.0f;
        }
        return heard;
    };
    ClientSync first;
    first.start(start, 1, theirs);
    Heard h = run(first, 0, 500, [&](int t) {
        if (t == 60) {
            ++w.bodies[0].damage.wounds; // the host's own: nothing to you
        } else if (t == 100) {
            ++w.bodies[1].damage.wounds;
        }
    });
    CHECK(h.shocks == 1);
    CHECK(h.ringing);
    CHECK(h.most == 1);
    CHECK(h.last.ears == Muffle{7000.0f, 1.0f});
    // Joining late, already wounded: duller, no shock.
    listen = WoundListen{};
    ClientSync late;
    late.start(start, 1, theirs);
    on_way.clear();
    h = run(late, 500, 600, [](int) {});
    CHECK(h.shocks == 0);
    CHECK(h.last.ears == Muffle{7000.0f, 1.0f});
    // A second game after it, the listener as that one left it: clear, and its own first wound.
    begin();
    host = HostSync(2);
    ClientSync second;
    second.start(start, 1, theirs);
    on_way.clear();
    h = run(second, 0, 120, [](int) {});
    CHECK(h.shocks == 0);
    CHECK(h.most == 0);
    CHECK(clear(h.last));
    h = run(second, 120, 200, [&](int t) {
        if (t == 130) {
            ++w.bodies[1].damage.wounds;
        }
    });
    CHECK(h.shocks == 1);
}

TEST_CASE("In a joined game the news of a wound can come between two ticks, as it does on a quick "
          "screen: held up, it still gives no shock, and in time, one") {
    for (const int held_up : {12, 45, 120}) {
        for (const bool between : {false, true}) {
            CAPTURE(held_up);
            CAPTURE(between);
            Rules rules;
            World w;
            for (int s = 0; s < 2; ++s) {
                rules.add_fit(Fit{PlaneId::Spitfire1, Outfit{}});
            }
            start_seats(w, rules, 2, 0b11u);
            for (Body& b : w.bodies) {
                b.z = 150.0f;
            }
            GameStart start;
            start.seed = 5;
            start.occupied = 0b11u;
            start.rules = w.match.rules;
            start.fits = rules.fits;
            Rules theirs;
            add_fits(theirs, start);
            HostSync host(2);
            ClientSync player;
            player.start(start, 1, theirs);
            WoundListen listen;
            int shocks = 0;
            int was = 0;
            // What a frame of the game gives them: your plane and the clocks as the link has them.
            const auto frame = [&] {
                Listener l;
                l.you = 1;
                l.eye = 1;
                l.view_w = 640.0f;
                (void)listen.plan(
                    player.world().bodies, l, {},
                    GunClocks::client(player.sequence(), player.newest(), player.shown()));
                shocks += listen.shock() > was ? 1 : 0;
                was = listen.shock();
            };
            constexpr int kStalls = 100;
            for (int t = 0; t < 300; ++t) {
                const bool stalled = t >= kStalls && t < kStalls + held_up;
                if (t == kStalls + 2) {
                    ++w.bodies[1].damage.wounds;
                }
                host.inputs(1, player.tick(InputCommand{}, theirs));
                step(w, host.commands(InputCommand{}), rules);
                host.stepped(w);
                Snapshot s;
                const bool news = HostSync::snapshot_tick(w.tick, 30.0f) && !stalled &&
                                  decode(encode(host.snapshot(w, 1)), s);
                if (between) {
                    frame(); // the tick's own
                }
                if (news) {
                    player.on_snapshot(s, theirs);
                }
                frame(); // after the news, and before the next tick
            }
            CHECK(listen.wounds() == 1);
            CHECK(shocks == (held_up < 30 ? 1 : 0));
        }
    }
}

TEST_CASE("The wound flight: each scene as the game leaves you, heard so") {
    const Rules rules;
    const SoundParams p;
    struct Case {
        WoundScene scene;
        int shocks;
        int wounds; // at the end, as heard
    };
    for (const Case& c : {Case{WoundScene::First, 1, 1}, Case{WoundScene::Second, 1, 2},
                          Case{WoundScene::AfterOne, 0, 1}, Case{WoundScene::AfterTwo, 0, 2},
                          Case{WoundScene::OnYou, 1, 1}, Case{WoundScene::Fatal, 0, 0},
                          Case{WoundScene::Unhurt, 0, 0}, Case{WoundScene::Busy, 1, 1}}) {
        CAPTURE(static_cast<int>(c.scene));
        WoundFlight f(rules, c.scene);
        WoundListen listen;
        int shocks = 0;
        int was = 0;
        int hits = 0;
        int fired = 0;
        while (f.seconds() < f.length_s(p)) {
            const int before = f.world().bodies[0].loadout.guns[0].fired;
            f.tick();
            fired += f.world().bodies[0].loadout.guns[0].fired - before;
            (void)listen.plan(f.world().bodies, f.listener(HearMode::Arcade), p,
                              GunClocks::world(f.clock()));
            shocks += listen.shock() > was ? 1 : 0;
            was = listen.shock();
            hits += static_cast<int>(
                std::count_if(f.world().events.begin(), f.world().events.end(),
                              [](const Event& e) { return e.kind == EventKind::RoundHitPlane; }));
        }
        CHECK(shocks == c.shocks);
        CHECK(listen.wounds() == c.wounds);
        CHECK((hits > 10) == (c.scene == WoundScene::OnYou || c.scene == WoundScene::Busy));
        CHECK(fired > 20);
        CHECK((f.world().bodies[0].outcome == Outcome::PilotKilled) ==
              (c.scene == WoundScene::Fatal));
    }
}
