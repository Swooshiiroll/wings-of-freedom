#include <algorithm>
#include <cmath>
#include <vector>

#include "core/net_sync.hpp"
#include "core/seats.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's game messages (design/multiplayer.md, The network; #338): their bytes.

namespace {

// A game of `n` seats, all flying, each in a P-12E.
World game(Rules& r, int n) {
    r.fits.clear();
    r.fitted.clear();
    for (int s = 0; s < n; ++s) {
        r.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    World w;
    start_seats(w, r, n, (1u << n) - 1u);
    return w;
}

// A Body with every field away from its default, so a field a codec forgets shows.
Body unusual_body() {
    Body b;
    b.type = static_cast<std::uint8_t>(PlaneId::Bf109E3);
    b.look = Look::Ace;
    b.fit = 3;
    b.enemy = true;
    b.x = 1234.5f;
    b.y = -77.25f;
    b.z = 310.125f;
    b.heading_deg = 271.3f;
    b.pitch_deg = -12.5f;
    b.bank_deg = 33.3f;
    b.speed_u_s = 101.7f;
    b.throttle = 0.61f;
    b.fuel = 0.42f;
    b.engine_on = false;
    b.stalled = true;
    b.stall_s = 1.5f;
    b.nose_taken = true;
    b.sinking = true;
    b.climb_u_s = -3.5f;
    b.edge_warning = true;
    b.edge_countdown_s = 4.5f;
    b.turning_back = true;
    b.outcome = Outcome::PilotKilled;
    b.unhurt = true;
    b.endless = true;
    for (std::size_t g = 0; g < b.loadout.guns.size(); ++g) {
        b.loadout.guns[g] = GunState{static_cast<int>(100 + g), 0.01f * static_cast<float>(g + 1),
                                     static_cast<int>(7 + g)};
    }
    b.loadout.bombs = 3;
    b.loadout.bomb_cooldown = 9;
    Damage& d = b.damage;
    d.engine = 11.5f;
    d.engine2 = 12.5f;
    d.engines = 2;
    d.left_wing = 13.5f;
    d.right_wing = 14.5f;
    d.fuselage = 15.5f;
    d.tail = 16.5f;
    d.pilot = 2.5f;
    d.wounds = 2;
    d.gunner = {1.0f, 2.0f, 3.0f};
    d.going_down = true;
    d.fall = Fall::Wing;
    d.stopped = EngineStop::ShotOut;
    d.spin = -1.0f;
    d.course_deg = 123.0f;
    d.dive_deg = -40.0f;
    d.nose_deg = -55.0f;
    d.fall_s = 2.25f;
    d.struck = {true, false};
    d.burning = {false, true};
    d.burned = true;
    d.rammed = true;
    d.put_out = {true, false};
    d.spared = {false, true};
    d.burn_s = {0.5f, 6.5f};
    d.charred_s = {7.5f, 8.5f};
    d.self_share = 0.3f;
    d.own_strike = {false, true};
    d.own_fire = {true, false};
    d.dive_s = 0.75f;
    d.bottles = 0;
    d.limp = true;
    d.cause = Outcome::Crashed;
    return b;
}

// Every shorter copy of a message fails to read, and so does one with a byte too many.
template <typename T> void cut_and_padded_fail(const std::vector<std::uint8_t>& bytes) {
    for (std::size_t n = 0; n < bytes.size(); ++n) {
        T m;
        CHECK_FALSE(decode(std::span<const std::uint8_t>(bytes.data(), n), m));
    }
    std::vector<std::uint8_t> padded = bytes;
    padded.push_back(0);
    T m;
    CHECK_FALSE(decode(padded, m));
}

} // namespace

TEST_CASE("A player's own plane crosses whole, every field exactly") {
    const Body b = unusual_body();
    ByteWriter w;
    write_body(w, b);
    ByteReader r(w.data());
    CHECK(read_body(r) == b);
    CHECK(r.done());
    (void)read_body(r); // past the end: the reader fails
    CHECK_FALSE(r.ok());
}

TEST_CASE("Another plane crosses as it's drawn, close enough not to show") {
    const Body b = unusual_body();
    const Body s = seen_body(b);
    // Exact: where it is, what it is, how it ended, and its fire and fall's kind.
    CHECK(s.type == b.type);
    CHECK(s.look == b.look);
    CHECK(s.fit == b.fit);
    CHECK(s.enemy == b.enemy);
    CHECK(s.x == b.x);
    CHECK(s.y == b.y);
    CHECK(s.z == b.z);
    CHECK(s.outcome == b.outcome);
    CHECK(s.engine_on == b.engine_on);
    CHECK(s.stalled == b.stalled);
    CHECK(s.damage.going_down == b.damage.going_down);
    CHECK(s.damage.fall == b.damage.fall);
    CHECK(s.damage.stopped == b.damage.stopped);
    CHECK(s.damage.cause == b.damage.cause);
    CHECK(s.damage.burning == b.damage.burning);
    CHECK(s.damage.burned == b.damage.burned);
    CHECK(s.damage.rammed == b.damage.rammed);
    CHECK(s.damage.engines == b.damage.engines);
    CHECK(s.damage.wounds == b.damage.wounds);
    CHECK(s.sinking == b.sinking); // a wreck's angle reads it, and the climb
    // Close: angles to a hundredth of a degree, health to an eighth, times to a twentieth.
    CHECK(std::abs(s.heading_deg - b.heading_deg) < 0.01f);
    CHECK(std::abs(s.pitch_deg - b.pitch_deg) <= 0.005f);
    CHECK(std::abs(s.bank_deg - b.bank_deg) <= 0.005f);
    CHECK(std::abs(s.damage.course_deg - b.damage.course_deg) < 0.01f);
    CHECK(std::abs(s.damage.nose_deg - b.damage.nose_deg) <= 0.005f);
    CHECK(std::abs(s.damage.dive_deg - b.damage.dive_deg) <= 0.005f);
    CHECK(std::abs(s.damage.spin - b.damage.spin) <= 0.005f);
    CHECK(std::abs(s.speed_u_s - b.speed_u_s) <= 1.0f / 16.0f);
    CHECK(std::abs(s.throttle - b.throttle) <= 1.0f / 255.0f);
    for (const auto part : {&Damage::engine, &Damage::engine2, &Damage::left_wing,
                            &Damage::right_wing, &Damage::fuselage, &Damage::tail}) {
        CHECK(std::abs(s.damage.*part - b.damage.*part) <= 1.0f / 16.0f);
    }
    for (std::size_t e = 0; e < 2; ++e) {
        CHECK(std::abs(s.damage.burn_s[e] - b.damage.burn_s[e]) <= 0.025f);
        CHECK(std::abs(s.damage.charred_s[e] - b.damage.charred_s[e]) <= 0.025f);
    }
    CHECK(std::abs(s.damage.fall_s - b.damage.fall_s) <= 0.025f);
    CHECK(std::abs(s.climb_u_s - b.climb_u_s) <= 1.0f / 16.0f);
    CHECK(std::abs(s.fuel - b.fuel) <= 1.0f / 255.0f);
    // A lost part stays lost: none left is none; and any left is some, however little.
    Body lost = b;
    lost.damage.left_wing = 0.0f;
    lost.damage.tail = 0.01f;
    lost.fuel = 0.001f;
    CHECK(seen_body(lost).damage.left_wing == 0.0f);
    CHECK(seen_body(lost).damage.tail > 0.0f);
    CHECK(seen_body(lost).fuel > 0.0f); // a leak still sprays
    // A new plane crosses exactly.
    const Body fresh;
    CHECK(seen_body(fresh) == fresh);
    // What isn't drawn doesn't cross.
    CHECK(s.loadout == Loadout{});
    CHECK(s.edge_countdown_s == Body{}.edge_countdown_s);
}

TEST_CASE("A plane between two snapshots: the short way round, the rest from the earlier") {
    Body a;
    a.x = 0.0f;
    a.heading_deg = 350.0f;
    a.bank_deg = -10.0f;
    Body b = a;
    b.x = 100.0f;
    b.heading_deg = 10.0f;
    b.bank_deg = 30.0f;
    b.damage.burning = {true, false};
    const Body mid = body_between(a, b, 0.5f);
    CHECK(mid.x == doctest::Approx(50.0f));
    CHECK(mid.heading_deg == doctest::Approx(0.0f).epsilon(0.001));
    CHECK(mid.bank_deg == doctest::Approx(10.0f));
    CHECK_FALSE(mid.damage.burning[0]);
    CHECK(body_between(a, b, 1.0f) == b);
    CHECK(body_between(a, b, 0.0f) == a);
    // A falling plane rolling past upside down: through 180, not back through level.
    Body roll_a = a;
    Body roll_b = a;
    roll_a.bank_deg = 170.0f;
    roll_b.bank_deg = -170.0f;
    roll_a.pitch_deg = -175.0f;
    roll_b.pitch_deg = 175.0f;
    const Body rolled = body_between(roll_a, roll_b, 0.5f);
    CHECK(std::abs(rolled.bank_deg) == doctest::Approx(180.0f));
    CHECK(std::abs(rolled.pitch_deg) == doctest::Approx(180.0f));
    roll_b.bank_deg = 30.0f; // an ordinary turn is a straight blend
    CHECK(body_between(roll_a, roll_b, 0.5f).bank_deg == doctest::Approx(100.0f));
    // Into a crash: no sliding in between.
    b.outcome = Outcome::Crashed;
    CHECK(body_between(a, b, 0.5f).x == 0.0f);
}

TEST_CASE("A snapshot crosses whole, and is cut to the player") {
    Rules r;
    World w = game(r, 3);
    w.waves = start_waves(r, Nation::Germany, 1);
    w.waves.timer_s = 0.0f;
    std::vector<InputCommand> cmds(3);
    cmds[0].guns = true;
    cmds[1].guns = true;
    for (int t = 0; t < 90; ++t) {
        step(w, cmds, r);
    }
    REQUIRE(w.bodies.size() > 3); // a wave is up
    // The runway's state under the game rules (#361), off its defaults.
    w.base.closed_s = 75.5f;
    w.base.shut_for_wave = true;
    w.base.pending = true;
    w.base.window_s = 12.25f;
    w.base.window_sos = true;
    w.base.landers = 0b101u;
    w.base.landed = 0b111u;
    w.base.out_s = 3.5f;
    w.base.window_cleared = true;
    w.seats[2].sos_used = true; // Once per Player
    w.seats[2].bot = true;      // a bot's seat (#361 step 3)
    // Seat 1 has snapshots up to 60 ticks in.
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    const Snapshot s = make_snapshot(w, 1, 77, 60, ended);
    CHECK(s.tick == 90);
    CHECK(s.you == 1);
    CHECK(s.ack == 77);
    CHECK(s.bodies == w.bodies.size());
    CHECK(s.own == w.bodies[1]);
    // Everyone else flying, with their pilots; not you.
    CHECK(s.others.size() == w.bodies.size() - 1);
    CHECK(std::none_of(s.others.begin(), s.others.end(),
                       [](const OtherBody& o) { return o.index == 1; }));
    const auto enemy = std::find_if(s.others.begin(), s.others.end(),
                                    [](const OtherBody& o) { return o.index == 3; });
    REQUIRE(enemy != s.others.end());
    CHECK(enemy->pilot.has);
    CHECK_FALSE(enemy->pilot.friendly);
    // Rounds fired since tick 60, but none from your own guns (your game has them).
    REQUIRE(!s.rounds.empty());
    CHECK(std::all_of(s.rounds.begin(), s.rounds.end(),
                      [](const Round& rd) { return rd.born >= 60 && rd.owner != 1; }));
    CHECK(std::any_of(s.rounds.begin(), s.rounds.end(),
                      [](const Round& rd) { return rd.owner == 0; }));
    CHECK(std::any_of(s.rounds.begin(), s.rounds.end(), // the P-12E's second gun (#408)
                      [](const Round& rd) { return rd.gun == 1; }));

    Snapshot got;
    const std::vector<std::uint8_t> bytes = encode(s);
    REQUIRE(decode(bytes, got));
    CHECK(got.tick == s.tick);
    CHECK(got.ack == s.ack);
    CHECK(got.you == s.you);
    CHECK(got.bodies == s.bodies);
    CHECK(got.waves == s.waves);
    CHECK(got.base == s.base);
    CHECK(got.match.mid_x == s.match.mid_x);
    CHECK(got.match.sos.caller == s.match.sos.caller);
    REQUIRE(got.seats.size() == s.seats.size());
    for (std::size_t i = 0; i < s.seats.size(); ++i) {
        CHECK(got.seats[i].state == s.seats[i].state);
        CHECK(got.seats[i].timer_s == s.seats[i].timer_s);
        CHECK(got.seats[i].score == s.seats[i].score);
        CHECK(got.seats[i].tally == s.seats[i].tally);
        CHECK(got.seats[i].deaths == s.seats[i].deaths);
        CHECK(got.seats[i].sos_used == s.seats[i].sos_used);
        CHECK(got.seats[i].bot == s.seats[i].bot);
    }
    CHECK(got.seats[2].bot);
    CHECK_FALSE(got.seats[1].bot);
    CHECK(got.own == s.own);
    REQUIRE(got.others.size() == s.others.size());
    for (std::size_t i = 0; i < s.others.size(); ++i) {
        CHECK(got.others[i].index == s.others[i].index);
        CHECK(got.others[i].pilot == s.others[i].pilot);
        CHECK(got.others[i].body == seen_body(s.others[i].body));
    }
    REQUIRE(got.rounds.size() == s.rounds.size());
    for (std::size_t i = 0; i < s.rounds.size(); ++i) {
        CHECK(got.rounds[i].x == s.rounds[i].x);
        CHECK(got.rounds[i].vz == s.rounds[i].vz);
        CHECK(got.rounds[i].owner == s.rounds[i].owner);
        CHECK(got.rounds[i].born == s.rounds[i].born);
        CHECK(got.rounds[i].tracer == s.rounds[i].tracer);
        CHECK(got.rounds[i].gunner == s.rounds[i].gunner);
        CHECK(got.rounds[i].gun == s.rounds[i].gun); // its gun slot, for its sound (#408)
        CHECK(std::abs(got.rounds[i].life_s - s.rounds[i].life_s) <= 0.001f);
    }
    MESSAGE("a snapshot of ", s.others.size(), " other planes and ", s.rounds.size(),
            " rounds: ", bytes.size(), " bytes");
    cut_and_padded_fail<Snapshot>(bytes);
}

TEST_CASE("A snapshot leaves out planes long gone, but always has the players") {
    Rules r;
    World w = game(r, 2);
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 9000.0f, 9000.0f, 300.0f, 180.0f);
    spawn_fighter(w, r, PlaneId::He51B, Style::Turn, Skill{}, 9500.0f, 9000.0f, 300.0f, 180.0f);
    w.tick = 1000;
    w.bodies[2].outcome = Outcome::Crashed;      // 2 s ago and more
    w.bodies[3].outcome = Outcome::Crashed;      // just now
    w.bodies[1].outcome = Outcome::ReturnedHome; // a player at base
    const std::vector<std::uint32_t> ended = {0, 990, 1000 - kEndedTicks - 1, 990};
    const Snapshot s = make_snapshot(w, 0, 0, 0, ended);
    std::vector<int> sent;
    for (const OtherBody& o : s.others) {
        sent.push_back(o.index);
    }
    CHECK(sent == std::vector<int>{1, 3});
    // With the tick each stopped flying, for its wreck.
    CHECK(s.others[0].ended == 990);
    CHECK(s.others[1].ended == 990);
    Snapshot got;
    REQUIRE(decode(encode(s), got));
    CHECK(got.others[1].ended == 990);
    CHECK(got.others[1].body == seen_body(s.others[1].body));
}

TEST_CASE("A snapshot with something wrong in it is refused") {
    Rules r;
    World w = game(r, 2);
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    Snapshot s = make_snapshot(w, 1, 0, 0, ended);
    Snapshot got;
    REQUIRE(decode(encode(s), got));
    // A seat past the world's planes.
    Snapshot bad = s;
    bad.you = 5;
    CHECK_FALSE(decode(encode(bad), got));
    // Another plane past them.
    bad = s;
    bad.others.front().index = 9;
    CHECK_FALSE(decode(encode(bad), got));
    // Your own plane as another (it's yours to fly).
    bad = s;
    bad.others.front().index = bad.you;
    CHECK_FALSE(decode(encode(bad), got));
    // An outcome that doesn't exist.
    std::vector<std::uint8_t> bytes = encode(s);
    ByteWriter body;
    write_body(body, s.own);
    const auto at = std::search(bytes.begin(), bytes.end(), body.data().begin(), body.data().end());
    REQUIRE(at != bytes.end());
    *(at + 5 + 12 * 4) = 0x7f; // past type, look, fit and two flag bytes, then 12 floats
    CHECK_FALSE(decode(bytes, got));
    // Garbage never reads.
    std::uint32_t seed = 7;
    for (int i = 0; i < 500; ++i) {
        std::vector<std::uint8_t> junk(static_cast<std::size_t>(i % 300));
        for (std::uint8_t& c : junk) {
            seed = seed * 1103515245u + 12345u;
            c = static_cast<std::uint8_t>(seed >> 16u);
        }
        if (!junk.empty()) {
            junk[0] = static_cast<std::uint8_t>(MsgKind::Snapshot);
        }
        Snapshot g;
        (void)decode(junk, g); // must not crash or read past the end
    }
}

TEST_CASE("The battle's setup, a tick's events and the flak cross whole") {
    GameStart g;
    g.seed = 0x1234567890abcdefull;
    g.enemy = Nation::Japan;
    g.occupied = 0b1011;
    // The game rules (#361), every row off its default.
    g.rules.enemy_nations = kEnemyUS | kEnemyUK;
    g.rules.style = FightStyle::HitRun;
    g.rules.waves = WaveScaling::Double;
    g.rules.friendly_fire = FriendlyFire::CollisionsOnly;
    g.rules.penalty = Penalty::PlusMinus;
    g.rules.enemy_aim = EnemyAim::Tight;
    g.rules.player_aim = PlayerAim::None;
    g.rules.collisions = Collisions::Off;
    g.rules.life = LifeRule::WaveClear;
    g.rules.delay_s = 25;
    g.rules.runway_time_s = 60;
    g.rules.runway = RunwayUsage::Once;
    g.rules.return_window_s = 90;
    g.rules.cooldown_s = 150;
    g.rules.sos = SosRule::OncePerPlayer;
    g.rules.voting = SosVoting::Open;
    g.rules.vote_s = 30;
    g.rules.sos_window_s = 60;
    g.rules.points = PointsRule::Split;
    g.rules.banks = BanksRule::Shared;
    g.rules.multiplier = MultiplierRule::Persistent;
    g.rules.mult_timer_s = 45;
    g.opening = true; // the co-op opening (#233)
    Fit fit{PlaneId::Bf109E3, Outfit{}};
    fit.outfit.step[2] = 3;
    fit.outfit.set(FitPart::Tanks, 1); // armour by zone's parts cross too (#315)
    g.fits = {Fit{PlaneId::P12E, Outfit{}}, fit};
    GameStart g2;
    REQUIRE(decode(encode(g), g2));
    CHECK(g2 == g);
    CHECK(g2.opening);
    CHECK(g2.fits[1].outfit.at(FitPart::Tanks) == 1);
    GameStart late = g; // a late joiner's: no opening
    late.opening = false;
    REQUIRE(decode(encode(late), g2));
    CHECK_FALSE(g2.opening);
    cut_and_padded_fail<GameStart>(encode(g));
    GameStart none = g;
    none.fits.clear();
    CHECK_FALSE(decode(encode(none), g2)); // a game has a seat at least
    GameStart unticked = g;                // one enemy nation always stays ticked
    unticked.rules.enemy_nations = 0;
    CHECK_FALSE(decode(encode(unticked), g2));
    GameStart untimed = g; // a time not one of its row's choices
    untimed.rules.mult_timer_s = 0;
    CHECK_FALSE(decode(encode(untimed), g2));
    untimed.rules.mult_timer_s = 25;
    CHECK_FALSE(decode(encode(untimed), g2));

    TickEvents e;
    e.tick = 4242;
    e.events = {Event{EventKind::EnemyDown, 7, 1, 10.0f, 20.0f, 30.0f, 0.0f},
                Event{EventKind::RoundHitPlane, 3, -2, 1.5f, 2.5f, 3.5f, 0.75f, 4},
                Event{EventKind::RoundHitPlane, 2, 5, 1.0f, 2.0f, 3.0f, 0.5f, 1, 3},
                Event{EventKind::GameOver}};
    TickEvents e2;
    REQUIRE(decode(encode(e), e2));
    CHECK(e2 == e);
    CHECK(e2.events[2].gun == 3); // the shooter's gun slot, for the hit's sound (#408)
    CHECK(e2.events[1].gun == -1);
    cut_and_padded_fail<TickEvents>(encode(e));
    TickEvents slot = e; // a gun slot past the plane's four is refused
    slot.events[2].gun = 4;
    CHECK_FALSE(decode(encode(slot), e2));

    FlakField field;
    field.nation = Nation::Italy;
    field.destroyed = 2;
    field.guns.resize(3);
    field.guns[1].kind = FlakKind::Heavy;
    field.guns[1].nation = Nation::UK; // each gun's own (#361)
    field.guns[2].nation = Nation::US;
    field.guns[1].x = 500.0f;
    field.guns[1].y = 600.0f;
    field.guns[2].alive = false;
    field.guns[2].hp = 0.0f;
    const FlakNews news = flak_news(field);
    FlakNews n2;
    REQUIRE(decode(encode(news), n2));
    CHECK(same_guns(n2, news));
    CHECK(n2.nation == Nation::Italy);
    CHECK(n2.destroyed == 2);
    REQUIRE(n2.guns.size() == 3);
    CHECK(n2.guns[1].nation == Nation::UK);
    CHECK(n2.guns[2].nation == Nation::US);
    cut_and_padded_fail<FlakNews>(encode(news));
    FlakField moved = field;
    moved.guns[0].alive = false;
    CHECK_FALSE(same_guns(flak_news(moved), news));
    moved = field;
    moved.guns[0].wait_s = 3.0f; // not news: nobody sees it
    CHECK(same_guns(flak_news(moved), news));
    moved = field;
    moved.guns[1].nation = Nation::Germany;
    CHECK_FALSE(same_guns(flak_news(moved), news));
}

TEST_CASE("Another plane's fall and fire cost bytes only while it has them") {
    Rules r;
    World w = game(r, 2);
    const std::vector<std::uint32_t> ended(w.bodies.size(), 0);
    const std::size_t healthy = encode(make_snapshot(w, 0, 0, 0, ended)).size();
    Damage& d = w.bodies[1].damage;
    d.going_down = true;
    d.fall = Fall::Wing;
    d.burning[0] = true;
    d.burn_s[0] = 2.0f;
    const std::size_t hurt = encode(make_snapshot(w, 0, 0, 0, ended)).size();
    CHECK(hurt == healthy + 11 + 8); // the fall, then the fire's times
    MESSAGE("a healthy plane: ", healthy, " bytes of snapshot with 2 seats");
}
