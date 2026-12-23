#include "core/flak_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/flak.hpp"
#include "core/flak_sound.hpp"
#include "core/iso.hpp"
#include "core/net_play.hpp"
#include "core/seats.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

using K = GunVoiceAction::Kind;

Listener listening(const Body& b, int you, HearMode mode) {
    Listener l;
    l.you = you;
    l.eye = you;
    l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

// You flying level at 20 u over the ground, and guns that fire when they're told to.
struct Range {
    World w;
    SoundParams p;
    FlakGuns listen;
    std::vector<GunVoiceAction> out;
    HearMode mode = HearMode::Arcade;
    std::uint32_t tick = 100;
    bool allowed = true;
    int room = 40;
    bool engines_waiting = false;

    Range() {
        Body b;
        b.type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
        b.z = 20.0f;
        b.heading_deg = 90.0f; // along x
        b.speed_u_s = 200.0f;
        w.bodies.push_back(b);
    }
    int gun(float x, float y, FlakKind kind = FlakKind::MachineGun, Nation n = Nation::Germany) {
        FlakGun g;
        g.kind = kind;
        g.nation = n;
        g.x = x;
        g.y = y;
        w.flak.guns.push_back(g);
        return static_cast<int>(w.flak.guns.size()) - 1;
    }
    const std::vector<GunVoiceAction>& frame(const std::set<int>& fire = {}) {
        ++tick;
        for (std::size_t g = 0; g < w.flak.guns.size(); ++g) {
            float& since = w.flak.guns[g].since_fired_s;
            since = fire.count(static_cast<int>(g)) > 0 ? 0.0f : since + kTickSeconds;
        }
        listen.collect(w, GunClocks::world(tick));
        return plan();
    }
    const std::vector<GunVoiceAction>& plan() {
        out.clear();
        listen.plan(w.bodies, w, GunClocks::world(tick), listening(w.bodies[0], 0, mode), p,
                    allowed, room, engines_waiting, out);
        return out;
    }
    [[nodiscard]] int count(K kind) const {
        return static_cast<int>(std::count_if(
            out.begin(), out.end(), [&](const GunVoiceAction& a) { return a.kind == kind; }));
    }
    [[nodiscard]] const GunVoiceAction* first(K kind) const {
        const auto it = std::find_if(out.begin(), out.end(),
                                     [&](const GunVoiceAction& a) { return a.kind == kind; });
        return it != out.end() ? &*it : nullptr;
    }
    [[nodiscard]] std::set<int> heard() const {
        std::set<int> guns;
        for (const FlakGuns::Voice& v : listen.voices()) {
            if (v.on && !v.cut) {
                guns.insert(v.gun);
            }
        }
        return guns;
    }
};

} // namespace

TEST_CASE("Every light flak gun has a gun's sound the game has, at the real gun's rate") {
    const std::vector<GunTableKey> keys = gun_table_keys();
    for (int each = 0; each <= static_cast<int>(Nation::USSR); ++each) {
        const auto n = static_cast<Nation>(each);
        CAPTURE(each);
        std::set<GunType> types;
        for (const FlakKind kind : {FlakKind::MachineGun, FlakKind::Cannon}) {
            CAPTURE(std::string(flak_stats(n, kind).name));
            const GunFit fit = flak_gun_fit(n, kind);
            REQUIRE(fit.count == 1);
            CHECK(fit.slot[0].guns == 1);
            CHECK(static_cast<float>(fit.slot[0].rpm) == flak_stats(n, kind).rpm);
            CHECK(find_gun_table(keys, fit.slot[0].type, fit.slot[0].rpm) >= 0);
            types.insert(fit.slot[0].type);
            // Two nations play the same gun only if they have the same gun: one with a row of its
            // own (flak_stats) that has been given no gun here would play the US's, at its own
            // rate.
            for (int m = 0; m <= static_cast<int>(Nation::USSR); ++m) {
                const auto other = static_cast<Nation>(m);
                CAPTURE(m);
                CHECK((flak_gun_fit(other, kind).slot[0].type == fit.slot[0].type) ==
                      (&flak_stats(other, kind) == &flak_stats(n, kind)));
            }
            const Calibre c = gun_type_calibre(fit.slot[0].type);
            if (kind == FlakKind::MachineGun) {
                CHECK((c == Calibre::Rifle || c == Calibre::Heavy));
            } else {
                CHECK((c == Calibre::Cannon20 || c == Calibre::Cannon37 || c == Calibre::Cannon40));
            }
        }
        CHECK(types.size() == 2);
        CHECK(flak_gun_fit(n, FlakKind::Heavy).count == 0); // a heavy gun is no gun voice's
    }
    CHECK(flak_gun_fit(Nation::US, FlakKind::MachineGun).slot[0].type == GunType::Browning50);
    CHECK(flak_gun_fit(Nation::UK, FlakKind::MachineGun).slot[0].type == GunType::Vickers303);
}

TEST_CASE("A gun has fired if its last shot was within the ticks passed") {
    FlakGun g;
    CHECK_FALSE(flak_fired(g, 1)); // never
    g.since_fired_s = 0.0f;
    CHECK(flak_fired(g, 1));
    CHECK_FALSE(flak_fired(g, 0));
    g.since_fired_s = kTickSeconds;
    CHECK_FALSE(flak_fired(g, 1));
    CHECK(flak_fired(g, 2));
    // Whose: the gun's own, else the field's.
    FlakField f;
    f.nation = Nation::Japan;
    g.nation = Nation::UK;
    f.guns.push_back(g);
    CHECK(flak_nation(f, 0) == Nation::UK);
    CHECK(flak_nation(f, 1) == Nation::Japan);
    CHECK(flak_nation(f, -1) == Nation::Japan);
}

TEST_CASE("The game's own flak: every round a light gun fires is played, no more and no fewer") {
    for (const Nation n : {Nation::US, Nation::Germany, Nation::UK, Nation::Japan}) {
        for (const FlakKind kind : {FlakKind::MachineGun, FlakKind::Cannon}) {
            CAPTURE(std::string(flak_stats(n, kind).name));
            Rules rules;
            Range r;
            r.w.flak.places.push_back(FlakPlace{});
            const int g = r.gun(60.0f, 80.0f, kind, n);
            int fired = 0;
            int played = 0;
            for (int t = 0; t < 600; ++t) {
                if (t == 400) {
                    r.w.bodies[0].x = 5000.0f; // out of its reach: it stops
                }
                r.w.rounds.clear();
                r.w.tick = r.tick;
                update_flak(r.w, rules);
                fired += static_cast<int>(
                    std::count_if(r.w.rounds.begin(), r.w.rounds.end(),
                                  [g](const Round& x) { return x.owner == -2 - g; }));
                ++r.tick;
                r.listen.collect(r.w, GunClocks::world(r.tick));
                if (t % 3 == 2) { // (a frame every three ticks: none is lost between them)
                    for (const GunVoiceAction& a : r.plan()) {
                        played += a.kind == K::Fire ? a.rounds[0] : 0;
                    }
                }
            }
            CHECK(fired >= static_cast<int>(flak_stats(n, kind).rpm / 60.0f * 6.0f));
            CHECK(played == fired);
        }
    }
}

TEST_CASE("A light gun is heard from where it stands: by distance and height, pan, your cockpit, "
          "and never "
          "late") {
    Range r;
    const int right = r.gun(300.0f, 0.0f);
    r.frame({right});
    REQUIRE(r.count(K::Start) == 1);
    const GunVoiceAction near = *r.first(K::Start);
    CHECK(near.body == right);
    CHECK_FALSE(near.keep);
    CHECK(near.slots[0].mix == GunMix::Outside);
    CHECK(near.slots[0].rpm == 900); // the MG 34's
    CHECK(near.gun.air);
    REQUIRE(r.count(K::Fire) == 1);
    CHECK(r.first(K::Fire)->rounds[0] == 1); // on the tick it fires
    // 20 u of height counts 400 u, and 300 across: 500 u off, 0.44 of your guns' loudness.
    CHECK(near.params.gain == doctest::Approx(0.4f * 400.0f / 900.0f).epsilon(0.01));
    CHECK(near.params.pan > 0.05f);
    CHECK(near.params.pitch > 1.0f); // you're coming to it
    // Louder by its key alone.
    Range louder;
    louder.p.flak_guns = 2.0f;
    louder.frame({louder.gun(300.0f, 0.0f)});
    CHECK(louder.first(K::Start)->params.gain == doctest::Approx(2.0f * near.params.gain));
    // In SIMULATION, on the same tick, through your canopy.
    Range sim;
    sim.mode = HearMode::Simulation;
    sim.frame({sim.gun(300.0f, 0.0f)});
    REQUIRE(sim.count(K::Start) == 1);
    CHECK(sim.first(K::Start)->params.muffle_hz < 1500.0f);
    CHECK(sim.first(K::Fire)->rounds[0] == 1);
    // Out of earshot: not at all.
    Range far;
    far.frame({far.gun(5900.0f, 0.0f)});
    CHECK(far.out.empty());
}

TEST_CASE(
    "The nearest four light guns are heard, one heard keeping its place against one as near") {
    Range r;
    REQUIRE(r.p.flak_voices == 4);
    std::set<int> all;
    for (int g = 0; g < 7; ++g) {
        all.insert(r.gun(200.0f + 100.0f * static_cast<float>(g), 0.0f));
    }
    r.frame(all);
    CHECK(r.heard() == std::set<int>{0, 1, 2, 3});
    CHECK(r.count(K::Start) == 4);
    // The fifth comes a little nearer than the fourth: it keeps its voice; well nearer, it loses
    // it.
    r.w.flak.guns[4].x = 480.0f;
    r.frame(all);
    CHECK(r.heard() == std::set<int>{0, 1, 2, 3});
    r.w.flak.guns[4].x = 100.0f;
    r.frame(all);
    CHECK(r.heard() == std::set<int>{0, 1, 2, 4});
    CHECK(r.count(K::Stop) == 1);
    CHECK(r.count(K::Start) == 1);
    // By the tuning; and none at all with the Explosions volume at 0.
    r.p.flak_voices = 2;
    r.frame(all);
    CHECK(r.heard() == std::set<int>{0, 4});
    r.p.flak_voices = 99;
    r.frame(all);
    CHECK(r.listen.playing() == 7);
    r.allowed = false;
    r.frame(all);
    CHECK(r.listen.playing() == 0);
    CHECK(r.count(K::Stop) == 7);
    CHECK(r.count(K::Fire) == 0);
}

TEST_CASE("A gun's voice stops a while after its last round, and at once when another gun has its "
          "place") {
    Range r;
    const int g = r.gun(200.0f, 0.0f);
    r.frame({g});
    CHECK(r.listen.playing() == 1);
    // Destroyed: no more rounds; it rings out and is let go.
    r.w.flak.guns[0].alive = false;
    int frames = 0;
    while (r.listen.playing() == 1 && frames < 500) {
        r.frame();
        ++frames;
    }
    CHECK(frames == kGunStopTicks + 1);
    CHECK(r.count(K::Stop) == 1);
    // Machine guns swapped for cannon: the voice is the cannon's from its first round.
    r.w.flak.guns[0].alive = true;
    r.frame({g});
    REQUIRE(r.count(K::Start) == 1);
    CHECK(r.first(K::Start)->fit.slot[0].type == GunType::Mg17);
    r.w.flak.guns[0].kind = FlakKind::Cannon;
    r.frame({g});
    CHECK(r.count(K::Stop) == 1);
    REQUIRE(r.count(K::Start) == 1);
    CHECK(r.out[0].kind == K::Stop);
    CHECK(r.first(K::Start)->fit.slot[0].type == GunType::HispanoII);
    CHECK(r.first(K::Start)->slots[0].rpm == 120);
    // A field cleared (a new range battery, the front end's own flight gone): stopped.
    r.w.flak = FlakField{};
    r.frame();
    CHECK(r.count(K::Stop) == 1);
    CHECK(r.listen.playing() == 0);
}

TEST_CASE(
    "A flak gun the mixer drops comes back with its next rounds, once there's room and no engine "
    "waits") {
    Range r;
    const int g = r.gun(200.0f, 0.0f);
    r.frame({g});
    const int voice = r.first(K::Start)->voice;
    r.listen.dropped(voice);
    CHECK(r.listen.playing() == 0);
    r.room = 0;
    r.frame({g});
    CHECK(r.out.empty());
    r.room = 3;
    r.engines_waiting = true;
    r.frame({g});
    CHECK(r.out.empty());
    r.engines_waiting = false;
    r.frame();
    CHECK(r.out.empty()); // (no rounds: nothing to come back for)
    r.frame({g});
    CHECK(r.count(K::Start) == 1);
    CHECK(r.first(K::Start)->voice == voice);
    // Dropped again at once: not back for a while.
    r.listen.dropped(voice);
    r.frame({g});
    CHECK(r.out.empty());
    // One the front end couldn't start tries again with its next rounds.
    Range s;
    const int h = s.gun(200.0f, 0.0f);
    s.frame({h});
    s.listen.forget(s.first(K::Start)->voice);
    s.frame({h});
    CHECK(s.count(K::Start) == 1);
}

TEST_CASE("A new battle, or leaving for the title, stops every flak gun and counts afresh") {
    Range r;
    const int g = r.gun(200.0f, 0.0f);
    r.frame({g});
    r.tick = 0;
    r.frame({g});
    CHECK(r.out[0].kind == K::Stop);
    CHECK(r.count(K::Start) == 1); // the new battle's first round is heard
    CHECK(r.count(K::Fire) == 1);
    r.out.clear();
    r.listen.stop_all(r.out);
    CHECK(r.count(K::Stop) == 1);
    CHECK(r.listen.playing() == 0);
    // Held, nothing is counted twice: a frame with no tick fires nothing.
    r.frame({g});
    r.plan();
    r.plan();
    CHECK(r.count(K::Fire) == 0);
}

TEST_CASE("A second joined game is heard from its start, however far the first had got") {
    for (const bool title :
         {true, false}) { // by way of the title, or straight from one to the next
        CAPTURE(title);
        World w;
        Body b;
        b.type = static_cast<std::uint8_t>(PlaneId::Hurricane1);
        b.z = 20.0f;
        w.bodies.push_back(b);
        FlakGun g;
        g.x = 200.0f;
        w.flak.guns.push_back(g);
        const SoundParams p;
        FlakGuns listen;
        std::vector<GunVoiceAction> out;
        // A round every four ticks, each in the news for a while after, as the host's are.
        const auto battle = [&](std::uint32_t from, std::uint32_t ticks) {
            int played = 0;
            w.rounds.clear();
            for (std::uint32_t t = from; t < from + ticks; ++t) {
                if (t % 4 == 0) {
                    Round r;
                    r.owner = -2;
                    r.born = t - 1;
                    w.rounds.push_back(r);
                }
                std::erase_if(w.rounds, [t](const Round& r) { return t > r.born + 40; });
                const GunClocks clocks = GunClocks::client(t - from + 50, t + 6, t);
                listen.collect(w, clocks);
                out.clear();
                listen.plan(w.bodies, w, clocks, listening(w.bodies[0], 0, HearMode::Arcade), p,
                            true, 40, false, out);
                for (const GunVoiceAction& a : out) {
                    played += a.kind == K::Fire ? a.rounds[0] : 0;
                }
            }
            return played;
        };
        CHECK(battle(50'000, 200) >= 48);
        CHECK(listen.playing() == 1);
        if (title) {
            out.clear();
            listen.stop_all(out);
            CHECK(listen.playing() == 0);
        }
        CHECK(battle(300, 200) >= 48); // every round but those of its first tick or so
        CHECK(listen.playing() == 1);
        // And one that has got further than the last.
        CHECK(battle(90'000, 200) >= 48);
    }
}

TEST_CASE("In a joined game a player hears the host's flak: every light round that reaches them "
          "and every "
          "heavy gun's shot, through lost and late snapshots") {
    // The host's battle, the real flak firing at the two planes, and what a player makes of it from
    // the messages alone, encoded and decoded.
    Rules rules;
    World w;
    for (int s = 0; s < 2; ++s) {
        rules.add_fit(Fit{PlaneId::P12E, Outfit{}});
    }
    start_seats(w, rules, 2, 0b11u);
    for (Body& b : w.bodies) {
        b.z = 30.0f;
        b.endless = true;
    }
    const Body& lead = w.bodies[0];
    w.flak = FlakField{};
    w.flak.places.push_back(FlakPlace{lead.x, lead.y, true, false});
    const std::array<FlakKind, 3> kinds{FlakKind::MachineGun, FlakKind::Cannon, FlakKind::Heavy};
    for (int k = 0; k < 3; ++k) {
        for (int i = 0; i < 4; ++i) { // along their way
            FlakGun g;
            g.kind = kinds[static_cast<std::size_t>(k)];
            g.nation = i % 2 == 0 ? Nation::Germany : Nation::US;
            g.hp = 1e9f;
            g.x = lead.x + 40.0f * static_cast<float>(k - 1);
            g.y = lead.y + 150.0f + 180.0f * static_cast<float>(i);
            w.flak.guns.push_back(g);
        }
    }
    HostSync host(2);
    ClientSync player;
    GameStart start;
    start.seed = 5;
    start.occupied = 0b11u;
    start.rules = w.match.rules;
    start.fits = rules.fits;
    Rules theirs;
    add_fits(theirs, start);
    player.start(start, 1, theirs);

    SoundParams p;
    p.flak_voices = kMaxFlakGuns; // every light gun
    p.range_u = 1e6f;
    FlakGuns guns;
    BlastListen blasts;
    std::vector<GunVoiceAction> out;
    std::vector<BlastAction> heavy;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> on_way;
    std::map<int, int> fired;
    std::map<int, int> played;
    int thuds_fired = 0;
    int thuds_heard = 0;
    int bursts = 0;
    int bursts_heard = 0;
    p.flak_near_u = 1e6f;
    p.blast_voices = kMaxBlastVoices;
    const auto feed = [&](int now) {
        for (std::size_t i = 0; i < on_way.size();) {
            if (on_way[i].first > now) {
                ++i;
                continue;
            }
            const std::vector<std::uint8_t> m = on_way[i].second;
            on_way.erase(on_way.begin() + static_cast<std::ptrdiff_t>(i));
            Snapshot s;
            TickEvents e;
            FlakNews f;
            if (msg_kind(m) == MsgKind::Snapshot && decode(m, s)) {
                player.on_snapshot(s, theirs);
            } else if (msg_kind(m) == MsgKind::Events && decode(m, e)) {
                player.on_events(e);
            } else if (msg_kind(m) == MsgKind::FlakGuns && decode(m, f)) {
                player.on_flak(f);
            }
        }
    };
    int sent = 0;
    for (int t = 0; t < 420; ++t) {
        const Inputs in = player.tick(InputCommand{}, theirs);
        host.inputs(1, in);
        step(w, host.commands(InputCommand{}), rules);
        host.stepped(w);
        // What the host's guns fired, from two seconds in (the player's game has the battle by
        // then) to one before the end (it's all come by then).
        const bool counts = t >= 120 && t < 360;
        for (std::size_t g = 0; g < w.flak.guns.size(); ++g) {
            if (w.flak.guns[g].since_fired_s == 0.0f && counts) {
                if (w.flak.guns[g].kind == FlakKind::Heavy) {
                    ++thuds_fired;
                } else {
                    ++fired[static_cast<int>(g)];
                }
            }
        }
        for (const Event& e : w.events) {
            bursts += e.kind == EventKind::FlakBurst && counts ? 1 : 0;
        }
        if (!w.events.empty()) {
            on_way.push_back({t + 8, encode(HostSync::events(w))});
        }
        if (const auto f = host.flak(w)) {
            on_way.push_back({t + 8, encode(*f)});
        }
        if (HostSync::snapshot_tick(w.tick, 30.0f)) {
            const auto m = encode(host.snapshot(w, 1));
            if (++sent % 5 != 0) {                         // every fifth is lost
                on_way.push_back({t + 3 + (sent % 3), m}); // and they come 3 to 5 ticks late
            }
        }
        feed(t);
        const World& seen = player.world();
        const GunClocks clocks =
            GunClocks::client(player.sequence(), player.newest(), player.shown());
        // (what the player is shown is some ticks behind the host)
        const std::int64_t shown_t = static_cast<std::int64_t>(player.shown()) - 1;
        guns.collect(seen, clocks);
        blasts.collect(seen, seen.bodies, clocks, {});
        out.clear();
        heavy.clear();
        const Listener l = listening(seen.bodies[1], 1, HearMode::Arcade);
        guns.plan(seen.bodies, seen, clocks, l, p, true, 48, false, out);
        blasts.plan(seen.bodies, seen.bombs, clocks, l, p, {}, true, 48, false, heavy);
        for (const GunVoiceAction& a : out) {
            if (a.kind == K::Fire && shown_t >= 119 && shown_t < 365) {
                played[a.body] += a.rounds[0];
            }
        }
        for (const BlastAction& a : heavy) {
            thuds_heard += a.kind == BlastAction::Kind::Fire && shown_t >= 120 && shown_t < 360;
            bursts_heard += a.kind == BlastAction::Kind::Burst && shown_t >= 120 && shown_t < 360;
        }
    }
    int all_fired = 0;
    for (const auto& [gun, n] : fired) {
        CAPTURE(gun);
        CAPTURE(n);
        all_fired += n;
        // (a round at either end of the count may fall the other side of it)
        CHECK(std::abs(played[gun] - n) <= 1);
    }
    CHECK(all_fired > 20);
    CHECK(thuds_fired >= 3);
    CHECK(std::abs(thuds_heard - thuds_fired) <= 1);
    CHECK(bursts >= 3);
    CHECK(std::abs(bursts_heard - bursts) <= 1);
}
