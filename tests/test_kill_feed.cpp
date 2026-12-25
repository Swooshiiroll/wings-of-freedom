#include "core/kill_feed.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/bot_ai.hpp"
#include "core/damage.hpp"
#include "core/kill_feed_art.hpp"
#include "core/mp_screens.hpp"
#include "core/net_sync.hpp"
#include "core/pixel_font.hpp"
#include "core/seats.hpp"
#include "core/view.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's kill feed (#469, design/kill_feed.md).

namespace {

World game(Rules& r, int n, std::vector<PlaneId> types = {}) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < n; ++s) {
        const auto i = static_cast<std::size_t>(s);
        r.add_fit(Fit{i < types.size() ? types[i] : PlaneId::P51D, Outfit{}});
    }
    World w;
    start_seats(w, r, n, 0xffu);
    return w;
}

int enemy(World& w, const Rules& r, PlaneId type = PlaneId::Bf109G6, float dx = 3000.0f) {
    const int body = static_cast<int>(w.bodies.size());
    const Body& me = w.bodies.front();
    spawn_fighter(w, r, type, Style::Turn, Skill{}, me.x + dx, me.y + 400.0f, me.z, 180.0f);
    return body;
}

Body& body(World& w, int i) {
    return w.bodies[static_cast<std::size_t>(i)];
}

void tick(World& w, const Rules& r) {
    const std::vector<InputCommand> cmds(w.seats.size());
    step(w, cmds, r);
}

Event round_hit(int who, int by, float damage = 10.0f) {
    return Event{EventKind::RoundHitPlane, who, by, 0.0f, 0.0f, 0.0f, damage};
}

// One tick's seats as step() runs them: the hits, then the rest.
void hits(World& w, const Rules& r, std::vector<Event> events) {
    w.events = std::move(events);
    seats_hits(w, r);
    seats_tick(w, r);
}

// The losses told this tick.
std::vector<Loss> told(const World& w) {
    std::vector<Loss> out;
    for (const Event& e : w.events) {
        if (e.kind == EventKind::PlaneLost) {
            const auto l = loss_of(e);
            REQUIRE(l.has_value());
            out.push_back(*l);
        }
    }
    return out;
}

void fall(Body& b, Fall how, float spin = 1.0f) {
    b.damage.going_down = true;
    b.damage.fall = how;
    b.damage.spin = spin;
}

const std::vector<std::string> kNames{"SWOOSH", "OSPREY", "ROBIN"};

} // namespace

TEST_CASE("Every way a plane is lost has its own word") {
    Body b;
    const auto how = [&b] { return loss_how(b); };
    fall(b, Fall::Wing, -1.0f);
    CHECK(how() == LossHow::LeftWing);
    fall(b, Fall::Wing, 1.0f);
    CHECK(how() == LossHow::RightWing);
    fall(b, Fall::Tail);
    CHECK(how() == LossHow::Tail);
    fall(b, Fall::Pilot);
    CHECK(how() == LossHow::Pilot);
    fall(b, Fall::Engine);
    CHECK(how() == LossHow::Engine);
    b.damage.burned = true; // a fire dealt the blow, whatever part it took
    CHECK(how() == LossHow::Burned);

    // Into the ground without falling: what stopped its engine, or nothing.
    b = Body{};
    b.outcome = Outcome::Crashed;
    CHECK(how() == LossHow::Crashed);
    b.damage.stopped = EngineStop::ShotOut;
    CHECK(how() == LossHow::Engine);
    b.damage.stopped = EngineStop::BurnedOut;
    CHECK(how() == LossHow::Burned);
    b.damage.stopped = EngineStop::TankRuptured;
    CHECK(how() == LossHow::Tank);
    b.damage.stopped = EngineStop::OutOfFuel;
    CHECK(how() == LossHow::Crashed);

    CHECK(feed_words(LossHow::LeftWing, PlaneId::P51D) == "LEFT WING");
    CHECK(feed_words(LossHow::RightWing, PlaneId::P51D) == "RIGHT WING");
    CHECK(feed_words(LossHow::Tail, PlaneId::P51D) == "TAIL");
    CHECK(feed_words(LossHow::Pilot, PlaneId::P51D) == "PILOT");
    CHECK(feed_words(LossHow::Engine, PlaneId::P51D) == "ENGINE");
    CHECK(feed_words(LossHow::Engine, PlaneId::P38F) == "ENGINES"); // a twin's
    CHECK(feed_words(LossHow::Tank, PlaneId::P51D) == "FUEL TANK");
    CHECK(feed_words(LossHow::Burned, PlaneId::P51D) == "BURNED DOWN");
    CHECK(feed_words(LossHow::Crashed, PlaneId::P51D) == "CRASHED");
}

TEST_CASE("A loss crosses to the players' games whole, and nonsense is refused") {
    Body at;
    at.x = 12.0f;
    at.y = 34.0f;
    at.z = 56.0f;
    TickEvents sent;
    std::vector<Loss> losses;
    for (int how = 0; how < kLossHows; ++how) {
        for (int p = 0; p < kPlaneTypes; ++p) {
            Loss l;
            l.who = p;
            l.by = p % 3 == 0 ? kLossFlak : p % 3 == 1 ? kLossNobody : 200;
            l.how = static_cast<LossHow>(how);
            l.plane = static_cast<PlaneId>(p);
            if (l.by >= 0) {
                l.by_plane = static_cast<PlaneId>(kPlaneTypes - 1 - p);
                l.collision = p % 2 == 0;
                if (l.collision && how > 0) {
                    l.by_how = static_cast<LossHow>(kLossHows - how);
                }
            }
            losses.push_back(l);
            sent.events.push_back(loss_event(l, at));
        }
    }
    TickEvents got;
    REQUIRE(decode(encode(sent), got));
    REQUIRE(got.events.size() == losses.size());
    for (std::size_t i = 0; i < losses.size(); ++i) {
        CAPTURE(i);
        CHECK(got.events[i].z == 56.0f);
        CHECK(loss_of(got.events[i]) == losses[i]);
    }

    const Event good = sent.events.front();
    REQUIRE(loss_of(good).has_value());
    const auto refused = [&good](auto change) {
        Event e = good;
        change(e);
        return !loss_of(e).has_value();
    };
    CHECK(refused([](Event& e) { e.kind = EventKind::EnemyDown; }));
    CHECK(refused([](Event& e) { e.who = -1; }));
    CHECK(refused([](Event& e) { e.by = -3; }));
    CHECK(refused([](Event& e) { e.part = -1; }));
    CHECK(refused([](Event& e) { e.part = kLossHows; }));
    CHECK(refused([](Event& e) { e.part = 16; })); // a collision with nobody
    CHECK(refused([](Event& e) { e.part = 127; }));
    CHECK(refused([](Event& e) { e.damage = static_cast<float>(kPlaneTypes); }));
    CHECK(refused([](Event& e) { e.damage = 0.5f; }));
    CHECK(refused([](Event& e) { e.damage = -1.0f; }));
    CHECK(refused([](Event& e) { e.damage = 1e30f; }));
    CHECK(refused([](Event& e) { e.damage = std::numeric_limits<float>::infinity(); }));
    CHECK(refused([](Event& e) { e.damage = std::numeric_limits<float>::quiet_NaN(); }));
}

TEST_CASE("An enemy's loss is told as it starts to fall, once, to whoever's credited with it") {
    Rules r;
    World w = game(r, 2, {PlaneId::P51D, PlaneId::Spitfire9});
    for (Body& b : w.bodies) {
        b.unhurt = true;
    }
    const int e = enemy(w, r);
    Pilot& p = w.pilots.back();
    p.hurt = true;
    p.damage_by[0] = 10.0f;
    p.damage_by[1] = 50.0f;
    fall(body(w, e), Fall::Wing, -1.0f);
    tick(w, r);
    // With its points: the same tick's EnemyDown.
    CHECK(std::any_of(w.events.begin(), w.events.end(),
                      [](const Event& ev) { return ev.kind == EventKind::EnemyDown; }));
    const std::vector<Loss> losses = told(w);
    REQUIRE(losses.size() == 1);
    CHECK(losses[0] ==
          Loss{e, 1, LossHow::LeftWing, false, std::nullopt, PlaneId::Bf109G6, PlaneId::Spitfire9});
    // Not again, all the way down.
    for (int t = 0; t < 30 * kTicksPerSecond && body(w, e).outcome == Outcome::Flying; ++t) {
        tick(w, r);
        CHECK(told(w).empty());
    }
    CHECK(body(w, e).outcome != Outcome::Flying);
}

TEST_CASE("A player's loss goes to the hit that sent them down, a new one each life") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r);
    hits(w, r, {round_hit(0, 1, 60.0f)}); // a teammate hurt it more
    CHECK(told(w).empty());
    fall(body(w, 0), Fall::Pilot);
    hits(w, r, {round_hit(0, e, 5.0f)});
    REQUIRE(told(w).size() == 1);
    CHECK(told(w)[0].by == e);
    CHECK(told(w)[0].how == LossHow::Pilot);
    CHECK(told(w)[0].by_plane == PlaneId::Bf109G6);
    hits(w, r, {round_hit(0, 1, 60.0f)}); // still falling
    CHECK(told(w).empty());
    body(w, 0).outcome = Outcome::PilotKilled;
    hits(w, r, {});
    CHECK(told(w).empty());
    CHECK(w.seats[0].state == SeatState::Down);

    // Back up, and shot down by the teammate.
    w.seats[0].timer_s = 0.0f;
    w.seats[0].state = SeatState::Flying;
    body(w, 0) = new_plane(r, PlaneId::P51D, 0.0f, 500.0f, 200.0f, 0);
    fall(body(w, 0), Fall::Tail);
    hits(w, r, {round_hit(0, 1)});
    REQUIRE(told(w).size() == 1);
    CHECK(told(w)[0].by == 1);
    CHECK(told(w)[0].how == LossHow::Tail);
}

TEST_CASE("A player gliding is told only if they crash, with what stopped the engine") {
    for (const bool home : {true, false}) {
        CAPTURE(home);
        Rules r;
        World w = game(r, 2);
        const int e = enemy(w, r);
        body(w, 0).damage.engine = 0.0f;
        body(w, 0).damage.stopped = EngineStop::ShotOut;
        body(w, 0).engine_on = false;
        hits(w, r, {round_hit(0, e)});
        CHECK(told(w).empty());
        body(w, 0).outcome = home ? Outcome::ReturnedHome : Outcome::Crashed;
        hits(w, r, {});
        REQUIRE(told(w).size() == (home ? 0u : 1u));
        if (!home) {
            CHECK(told(w)[0].by == e);
            CHECK(told(w)[0].how == LossHow::Engine);
        }
    }
    // A tank leaked dry from a hit, not yet empty of hit points: still the tank, a plane's or
    // flak's.
    for (const bool flak : {false, true}) {
        CAPTURE(flak);
        Rules r;
        World w = game(r, 2);
        const int e = enemy(w, r);
        hits(w, r, {round_hit(0, flak ? -5 : e)});
        body(w, 0).damage.fuselage *= 0.5f;
        body(w, 0).damage.stopped = EngineStop::OutOfFuel;
        body(w, 0).fuel = 0.0f;
        hits(w, r, {});
        CHECK(told(w).empty());
        body(w, 0).outcome = Outcome::Crashed;
        hits(w, r, {});
        REQUIRE(told(w).size() == 1);
        CHECK(told(w)[0].by == (flak ? kLossFlak : e));
        CHECK(told(w)[0].how == LossHow::Tank);
    }
}

TEST_CASE("Flak, a pilot's own doing, and leaving") {
    const auto lost = [](auto change) {
        Rules r;
        World w = game(r, 2);
        static_cast<void>(enemy(w, r));
        change(w, r);
        return told(w);
    };
    // Flak: any gun (a `by` below nought).
    auto l = lost([](World& w, const Rules& r) {
        fall(body(w, 0), Fall::Wing, 1.0f);
        hits(w, r, {Event{EventKind::BlastHitPlane, 0, -5, 0.0f, 0.0f, 0.0f, 5.0f}});
    });
    REQUIRE(l.size() == 1);
    CHECK(l[0].by == kLossFlak);
    CHECK(l[0].how == LossHow::RightWing);
    // Flown into the ground, though an enemy had hit it before: nobody's (#423).
    l = lost([](World& w, const Rules& r) {
        hits(w, r, {round_hit(0, 2)});
        body(w, 0).outcome = Outcome::Crashed;
        hits(w, r, {});
    });
    REQUIRE(l.size() == 1);
    CHECK(l[0].by == kLossNobody);
    CHECK(l[0].how == LossHow::Crashed);
    // Its own bomb.
    l = lost([](World& w, const Rules& r) {
        fall(body(w, 0), Fall::Tail);
        hits(w, r, {Event{EventKind::BlastHitPlane, 0, 0, 0.0f, 0.0f, 0.0f, 50.0f}});
    });
    REQUIRE(l.size() == 1);
    CHECK(l[0].by == kLossNobody);
    // Out of the battle area, whatever hit it on the way.
    l = lost([](World& w, const Rules& r) {
        body(w, 0).damage.engine = 0.0f;
        hits(w, r, {round_hit(0, 2)});
        body(w, 0).outcome = Outcome::LeftArea;
        hits(w, r, {});
    });
    REQUIRE(l.size() == 1);
    CHECK(l[0].by == kLossNobody);
    CHECK(l[0].how == LossHow::Crashed);
    // Leaving the game in the air: nothing, then or as it crashes.
    l = lost([](World& w, const Rules& r) {
        leave_seat(w, r, 0);
        hits(w, r, {});
        CHECK(told(w).empty());
        body(w, 0).outcome = Outcome::PilotKilled;
        hits(w, r, {});
    });
    CHECK(l.empty());
}

TEST_CASE("An escort's loss is told too, to its last hit") {
    Rules r;
    World w = game(r, 1);
    const int e = enemy(w, r);
    const int friendly = enemy(w, r, PlaneId::P47D, 2000.0f);
    w.pilots.back().friendly = true;
    hits(w, r, {round_hit(friendly, e)});
    CHECK(told(w).empty());
    fall(body(w, friendly), Fall::Engine);
    hits(w, r, {});
    REQUIRE(told(w).size() == 1);
    CHECK(told(w)[0].who == friendly);
    CHECK(told(w)[0].by == e);
    const FeedRow row = feed_row(told(w)[0], w, 0, kNames);
    CHECK(row.lost.name == "ESCORT");
    CHECK(row.lost.side == FeedSide::Escort);
}

TEST_CASE("A collision that breaks both planes is one row, and one that breaks one says which") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r);
    // Both, the player's first: told as the enemy's, with how the player's went.
    for (const auto& [a, b] : {std::pair{0, e}, {e, 0}}) {
        body(w, a).damage.rammed = true;
        note_rammed(w, a, b);
    }
    fall(body(w, 0), Fall::Tail);
    fall(body(w, e), Fall::Wing, -1.0f);
    hits(w, r, {});
    REQUIRE(told(w).size() == 1);
    CHECK(told(w)[0].collision);
    CHECK(told(w)[0].who == e);
    CHECK(told(w)[0].by == 0);
    CHECK(told(w)[0].how == LossHow::LeftWing);
    CHECK(told(w)[0].by_how == LossHow::Tail);

    // One: the plane it ran into, not the one that shot at it earlier.
    World one = game(r, 2);
    const int foe = enemy(one, r);
    const int other = enemy(one, r, PlaneId::Fw190A8, 3500.0f);
    hits(one, r, {round_hit(0, other)});
    body(one, 0).damage.rammed = true;
    note_rammed(one, 0, foe);
    fall(body(one, 0), Fall::Tail);
    hits(one, r, {});
    REQUIRE(told(one).size() == 1);
    CHECK(told(one)[0].who == 0);
    CHECK(told(one)[0].by == foe);
    CHECK_FALSE(told(one)[0].by_how.has_value());
}

TEST_CASE("A real collision, through step(), is told as one") {
    Rules r;
    World w = game(r, 2);
    const int e = enemy(w, r);
    Body& foe = body(w, e);
    foe.x = w.bodies[0].x;
    foe.y = w.bodies[0].y + 2.0f;
    foe.z = w.bodies[0].z;
    foe.heading_deg = 0.0f;
    tick(w, r);
    const std::vector<Loss> losses = told(w);
    REQUIRE_FALSE(losses.empty());
    for (const Loss& l : losses) {
        CHECK(l.collision);
        CHECK(std::pair(std::min(l.who, l.by), std::max(l.who, l.by)) == std::pair(0, e));
    }
    CHECK(losses.size() == 1);
}

TEST_CASE("In a battle of bots, every plane lost is told once, and each kill with its points") {
    Rules r;
    World w = game(r, 6);
    w.rng = Rng{469u};
    for (int s = 0; s < 6; ++s) {
        seat_bot(w, r, s, BotSetup{});
    }
    std::vector<bool> down(6, false); // each seat's plane, this life
    std::vector<int> times(4096, 0);  // each enemy's
    int kills = 0;
    int lost = 0;
    for (int t = 0; t < 240 * kTicksPerSecond; ++t) {
        if (t % (4 * kTicksPerSecond) == 0) { // a steady stream of them, mixed in height
            const float up = static_cast<float>(t / (4 * kTicksPerSecond) % 3 - 1) * 15.0f;
            const Body& me = w.bodies[static_cast<std::size_t>(t / kTicksPerSecond % 6)];
            spawn_fighter(w, r, PlaneId::Fw190A8, Style::Turn, Skill{}, me.x + 250.0f,
                          me.y + 250.0f, std::max(60.0f, me.z + up), 225.0f);
        }
        std::vector<InputCommand> cmds(w.seats.size());
        fly_bots(w, r, cmds);
        const std::vector<SeatState> before = [&w] {
            std::vector<SeatState> v;
            for (const Seat& seat : w.seats) {
                v.push_back(seat.state);
            }
            return v;
        }();
        step(w, cmds, r);
        const std::vector<Loss> losses = told(w);
        const auto telling = [&losses](int who) {
            return std::count_if(losses.begin(), losses.end(), [who](const Loss& l) {
                return l.who == who || (l.by == who && l.by_how.has_value());
            });
        };
        for (const Event& e : w.events) {
            if (e.kind == EventKind::EnemyDown) {
                ++kills;
                CHECK(telling(e.who) == 1);
            }
        }
        for (int s = 0; s < 6; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const auto n = telling(s);
            CHECK(n <= (down[i] ? 0 : 1));
            down[i] = down[i] || n > 0;
            lost += static_cast<int>(n);
            if (before[i] == SeatState::Flying && w.seats[i].state == SeatState::Down) {
                CHECK(down[i]); // never down without a row
            }
            if (w.seats[i].state != SeatState::Flying) {
                down[i] = false; // a new life next
            }
        }
        for (const Loss& l : losses) {
            const auto i = static_cast<std::size_t>(l.who);
            REQUIRE(i < times.size());
            if (seat_of(w, l.who) < 0) {
                CHECK(++times[i] == 1);
            }
        }
        if (w.match.over) {
            break;
        }
    }
    CHECK(kills >= 10); // or the battle proved nothing
    CHECK(lost >= 3);
}

TEST_CASE("Singleplayer tells no losses") {
    Rules r;
    World w;
    w.bodies.push_back(new_plane(r, PlaneId::P51D, 0.0f, 500.0f, 200.0f));
    const int e = enemy(w, r);
    w.pilots.back().hurt = true;
    fall(body(w, e), Fall::Tail);
    const std::vector<InputCommand> cmds(1);
    step(w, cmds, r);
    CHECK(told(w).empty());
}

TEST_CASE("A row says who, in whose colours, and how") {
    Rules r;
    World w = game(r, 3, {PlaneId::P51D, PlaneId::Spitfire9, PlaneId::P47D});
    const int e = enemy(w, r);
    Loss l{e, 0, LossHow::Pilot, false, std::nullopt, PlaneId::Bf109G6, PlaneId::P51D};
    FeedRow row = feed_row(l, w, 0, kNames);
    CHECK(row.kind == FeedKind::Kill);
    CHECK(row.by == FeedPlane{"SWOOSH", FeedSide::You, PlaneId::P51D, std::nullopt});
    CHECK(row.lost == FeedPlane{std::string(model_name(PlaneId::Bf109G6)), FeedSide::Enemy,
                                PlaneId::Bf109G6, LossHow::Pilot});
    // The same kill, as a teammate sees it.
    CHECK(feed_row(l, w, 1, kNames).by.side == FeedSide::Teammate);
    // A teamkill: green on green (or your own white).
    l = Loss{2, 1, LossHow::Tail, false, std::nullopt, PlaneId::P47D, PlaneId::Spitfire9};
    row = feed_row(l, w, 0, kNames);
    CHECK(row.by.side == FeedSide::Teammate);
    CHECK(row.lost.side == FeedSide::Teammate);
    CHECK(row.lost.name == "ROBIN");
    // Flak, a crash and a collision.
    l = Loss{1, kLossFlak, LossHow::Engine, false, std::nullopt, PlaneId::Spitfire9, {}};
    CHECK(feed_row(l, w, 0, kNames).kind == FeedKind::Flak);
    l.by = kLossNobody;
    CHECK(feed_row(l, w, 0, kNames).kind == FeedKind::Crash);
    l = Loss{e, 1, LossHow::Tail, true, LossHow::LeftWing, PlaneId::Bf109G6, PlaneId::Spitfire9};
    row = feed_row(l, w, 0, kNames);
    CHECK(row.kind == FeedKind::Collision);
    CHECK(row.by.lost == LossHow::LeftWing);
    // A seat with no name yet.
    CHECK(feed_row(l, w, 0, {}).by.name == "PILOT 2");
}

TEST_CASE("Three rows at most, five seconds each, the newest on top") {
    KillFeed feed;
    const auto row = [](const char* name) {
        FeedRow f;
        f.lost.name = name;
        f.left_s = 0.0f; // add() gives it its time
        return f;
    };
    const auto names = [&feed] {
        std::string s;
        for (const FeedRow& f : feed.rows()) {
            s += f.lost.name;
        }
        return s;
    };
    CHECK(feed.rows().empty());
    feed.add(row("A"));
    feed.tick(1.0f);
    feed.add(row("B"));
    feed.tick(1.0f);
    feed.add(row("C"));
    CHECK(names() == "CBA");
    const std::uint32_t before = feed.version();
    feed.tick(1.0f);
    CHECK(feed.version() == before); // nothing came or went
    feed.add(row("D"));              // the oldest goes early
    CHECK(names() == "DCB");
    CHECK(feed.version() != before);
    feed.tick(2.9f); // B has had 4.9 s
    CHECK(names() == "DCB");
    feed.tick(0.2f);
    CHECK(names() == "DC");
    feed.tick(5.0f);
    CHECK(feed.rows().empty());
    feed.add(row("E"));
    feed.clear();
    CHECK(feed.rows().empty());
}

TEST_CASE("The sample rows for shots are ones the feed can hold") {
    CHECK(feed_sample(0).empty());
    CHECK(feed_sample(kFeedSamples + 1).empty());
    FeedArt art;
    for (int n = 1; n <= kFeedSamples; ++n) {
        const std::vector<FeedRow> rows = feed_sample(n);
        CHECK(rows.size() == static_cast<std::size_t>(kFeedRows));
        CHECK(art.draw(rows).width() > 0);
    }
}

TEST_CASE("Points just won show apart for two seconds, then add up") {
    PointsSum sum;
    sum.reset(1240);
    CHECK(sum.text() == "1,240");
    sum.tick(1360, 0.1f);
    CHECK(sum.text() == "1,240 + 120");
    sum.tick(1360, 1.5f);
    CHECK(sum.text() == "1,240 + 120");
    // More meanwhile joins them, and starts the time again.
    sum.tick(1440, 0.1f);
    CHECK(sum.text() == "1,240 + 200");
    sum.tick(1440, 1.9f);
    CHECK(sum.text() == "1,240 + 200");
    sum.tick(1440, 0.2f);
    CHECK(sum.text() == "1,440");
    CHECK(sum.added() == 0);
    // Banked or lost: at once.
    sum.tick(1500, 0.1f);
    sum.tick(0, 0.1f);
    CHECK(sum.text() == "0");
    sum.tick(0, 5.0f);
    CHECK(sum.text() == "0");
}

// --- The picture ---

namespace {

int count(const FeedIcon& i, FeedPixel what, int x0 = 0, int x1 = 1000) {
    int n = 0;
    for (int y = 0; y < i.h; ++y) {
        for (int x = std::max(0, x0); x < std::min(i.w, x1); ++x) {
            n += i.at(x, y) == what ? 1 : 0;
        }
    }
    return n;
}

int count(const Canvas& c, Colour what, int y0 = 0, int y1 = 1000) {
    int n = 0;
    for (int y = y0; y < std::min(c.height(), y1); ++y) {
        for (int x = 0; x < c.width(); ++x) {
            n += c.at(x, y) == what ? 1 : 0;
        }
    }
    return n;
}

constexpr Colour kRed = rgb(255, 58, 40);

} // namespace

TEST_CASE("Every plane has a shape that fits its row, with the part it lost lit") {
    FeedArt art;
    for (int p = 0; p < kPlaneTypes; ++p) {
        const auto id = static_cast<PlaneId>(p);
        CAPTURE(std::string(plane_type(id).name));
        const FeedIcon whole = art.icon(id, std::nullopt, FeedTurn::Up);
        CHECK(whole.h >= 7);
        CHECK(whole.h <= kFeedRowH - 2);
        CHECK(whole.w >= 9);
        CHECK(whole.w <= 26);
        CHECK(whole.w % 2 == 1); // the same either side of its middle line
        CHECK(count(whole, FeedPixel::Lost) == 0);
        const int all = count(whole, FeedPixel::Plane);
        CHECK(all >= 25);
        for (int how = 0; how < kLossHows; ++how) {
            CAPTURE(how);
            const auto h = static_cast<LossHow>(how);
            const FeedIcon icon = art.icon(id, h, FeedTurn::Up);
            const int lit = count(icon, FeedPixel::Lost);
            CHECK(lit + count(icon, FeedPixel::Plane) == all);
            if (h == LossHow::Crashed || h == LossHow::Burned) {
                CHECK(lit == 0);
                continue;
            }
            CHECK(lit >= 2);
            CHECK(lit < all);
            const int middle = icon.w / 2;
            if (h == LossHow::LeftWing) {
                CHECK(count(icon, FeedPixel::Lost, middle + 1) == 0);
            } else if (h == LossHow::RightWing) {
                CHECK(count(icon, FeedPixel::Lost, 0, middle) == 0);
            }
        }
        // Turned, for a collision: its nose right or left, still inside the row.
        const FeedIcon right = art.icon(id, LossHow::LeftWing, FeedTurn::Right);
        const FeedIcon left = art.icon(id, LossHow::LeftWing, FeedTurn::Left);
        CHECK(right.h <= kFeedRowH - 2);
        CHECK(right.w == left.w);
        CHECK(right.h == left.h);
        for (int y = 0; y < right.h; ++y) {
            for (int x = 0; x < right.w; ++x) {
                CHECK(right.at(x, y) == left.at(right.w - 1 - x, right.h - 1 - y));
            }
        }
        // Its left wing is above it going right, and below it going left.
        for (int x = 0; x < right.w; ++x) {
            CHECK(right.at(x, right.h - 1) != FeedPixel::Lost);
            CHECK(left.at(x, 0) != FeedPixel::Lost);
        }
    }
}

TEST_CASE("The feed's picture: each kind of row, in its colours") {
    FeedArt art;
    CHECK(art.draw({}).width() == 0);
    FeedRow kill;
    kill.by = FeedPlane{"SWOOSH", FeedSide::You, PlaneId::P51D, std::nullopt};
    kill.lost = FeedPlane{"BF 109G-6", FeedSide::Enemy, PlaneId::Bf109G6, LossHow::LeftWing};
    FeedRow teamkill = kill;
    teamkill.by = FeedPlane{"OSPREY", FeedSide::Teammate, PlaneId::Spitfire9, std::nullopt};
    teamkill.lost = FeedPlane{"ROBIN", FeedSide::Teammate, PlaneId::P47D, LossHow::Burned};
    FeedRow crash;
    crash.kind = FeedKind::Crash;
    crash.lost = FeedPlane{"SWOOSH", FeedSide::You, PlaneId::P51D, LossHow::Crashed};

    const Canvas c = art.draw({kill, teamkill, crash});
    CHECK(c.height() == 3 * kFeedRowH + 2 * kFeedRowGap);
    const auto top = [](int i) { return i * (kFeedRowH + kFeedRowGap); };
    const auto in_row = [&](Colour what, int i) {
        return count(c, what, top(i), top(i) + kFeedRowH);
    };
    CHECK(in_row(rgb(255, 255, 255), 0) > 0);
    CHECK(in_row(kRed, 0) > 0);
    CHECK(in_row(kTeammateArrow, 0) == 0);
    CHECK(in_row(kTeammateArrow, 1) > 0);
    CHECK(in_row(rgb(255, 255, 255), 1) == 0);
    CHECK(in_row(rgb(240, 122, 40), 1) > 0); // all of it burning
    CHECK(in_row(kRed, 1) == 0);
    CHECK(in_row(rgb(255, 226, 122), 2) > 0); // the explosion's middle
    // Against the right edge, with nothing to its left or between the rows.
    CHECK(c.at(c.width() - 1, top(2)) != 0u);
    CHECK(c.at(0, top(2)) == 0u);
    CHECK(count(c, 0u, kFeedRowH, kFeedRowH + kFeedRowGap) == c.width());
}

TEST_CASE("The widest rows there can be leave most of the view clear") {
    FeedArt art;
    const std::string longest(40, 'W'); // cut to kFeedNameMax
    int widest = 0;
    for (int p = 0; p < kPlaneTypes; ++p) {
        const auto id = static_cast<PlaneId>(p);
        CHECK(static_cast<int>(model_name(id).size()) <= kFeedNameMax);
        for (const FeedKind kind :
             {FeedKind::Kill, FeedKind::Flak, FeedKind::Collision, FeedKind::Crash}) {
            FeedRow row;
            row.kind = kind;
            row.by = FeedPlane{longest, FeedSide::You, id, std::nullopt};
            row.lost = FeedPlane{longest, FeedSide::Teammate, id, LossHow::Burned};
            widest = std::max(widest, art.draw({row}).width());
        }
    }
    CHECK(widest >= 2 * text_width(std::string(kFeedNameMax, 'W')));
    CHECK(widest <= kBaseViewW / 2 + 10);
}
