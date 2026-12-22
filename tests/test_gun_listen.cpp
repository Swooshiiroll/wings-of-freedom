#include "core/gun_listen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "core/gun_spec.hpp"
#include "core/iso.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::filesystem::path guns_dir() {
    return std::filesystem::path(WOF_ASSETS_DIR) / "sound" / "guns";
}

std::optional<std::string> shipped_text(std::string_view id) {
    std::ifstream in(guns_dir() / (std::string(id) + ".txt"), std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// A plane in level flight.
Body flying(PlaneId type) {
    Body b;
    b.type = static_cast<std::uint8_t>(type);
    b.z = 100.0f;
    b.speed_u_s = 200.0f;
    b.throttle = 1.0f;
    return b;
}

// Your plane `you`, the view following body `eye`.
Listener listener_of(const std::vector<Body>& bodies, int eye, int you = 0,
                     HearMode mode = HearMode::Arcade) {
    const Body& b = bodies[static_cast<std::size_t>(eye)];
    Listener l;
    l.you = you;
    l.eye = eye;
    l.xf = make_view(to_screen(b.x, b.y, b.z), b.z, 600.0f, 0.25f, 640, 360);
    l.view_w = 640.0f;
    l.mode = mode;
    return l;
}

// Every gun type any plane flies, at any GUNS step, its gunners too.
std::set<GunType> types_in_use() {
    std::set<GunType> used;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        const int steps = std::max(1, ladder_steps(plane, FitPart::Guns));
        for (int s = 0; s < steps; ++s) {
            const GunFit fit = gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, s)));
            for (int g = 0; g < fit.count; ++g) {
                used.insert(fit.slot[static_cast<std::size_t>(g)].type);
            }
        }
    }
    return used;
}

} // namespace

TEST_CASE("Every gun type any plane or fit flies has its own spec, and it parses with no "
          "mistakes") {
    const std::set<GunType> used = types_in_use();
    CHECK(used.size() == static_cast<std::size_t>(kGunTypes)); // all 22 are flown
    for (const GunType t : used) {
        CAPTURE(gun_type_id(t));
        const std::optional<std::string> text = shipped_text(gun_type_id(t));
        REQUIRE(text.has_value());
        const GunSpecParse p = parse_gun_spec(*text, shipped_text);
        for (const RecipeError& e : p.errors) {
            CAPTURE(e.line);
            CAPTURE(e.message);
            CHECK(false);
        }
        REQUIRE(p.ok());
        // Its calibre the one its generic spec stands in for.
        CHECK(p.spec.calibre == gun_type_calibre(t));
    }
}

TEST_CASE("Every gun spec shipped parses with no mistakes, each calibre's generic one too") {
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(guns_dir())) {
        if (entry.path().extension() != ".txt") {
            continue;
        }
        ++files;
        const std::string id = entry.path().stem().string();
        CAPTURE(id);
        const std::optional<std::string> text = shipped_text(id);
        REQUIRE(text.has_value());
        const GunSpecParse p = parse_gun_spec(*text, shipped_text);
        CHECK(p.ok());
    }
    CHECK(files == kGunTypes + kCalibres);
    for (int c = 0; c < kCalibres; ++c) {
        const auto calibre = static_cast<Calibre>(c);
        CAPTURE(calibre_word(calibre));
        const std::optional<std::string> text = shipped_text(calibre_word(calibre));
        REQUIRE(text.has_value());
        const GunSpecParse p = parse_gun_spec(*text, shipped_text);
        REQUIRE(p.ok());
        CHECK(p.spec.calibre == calibre);
    }
}

TEST_CASE("A plane's guns as its voice plays them: each entry a slot, one gun's rate, and where it "
          "sits") {
    const GunFit hurricane = gun_fit_of(plane_type(PlaneId::Hurricane1));
    REQUIRE(hurricane.count == 4);
    for (int s = 0; s < 4; ++s) {
        const GunFitSlot& g = hurricane.slot[static_cast<std::size_t>(s)];
        CHECK(g.type == GunType::Browning303);
        CHECK(g.guns == 2);
        CHECK(g.rpm == 1150);
        CHECK(g.cockpit == GunMix::Wing);
        CHECK_FALSE(g.gunner);
    }
    GunSpec cowl;
    cowl.mount = Mount::Fixed;
    cowl.side_u = 0.5f;
    CHECK(cockpit_mix(cowl) == GunMix::Cowl);
    cowl.side_u = -kCowlU;
    CHECK(cockpit_mix(cowl) == GunMix::Cowl);
    cowl.side_u = 3.0f;
    CHECK(cockpit_mix(cowl) == GunMix::Wing);
    for (const Mount m : {Mount::Nose, Mount::Dorsal, Mount::Ventral}) {
        cowl.mount = m;
        CHECK(cockpit_mix(cowl) == GunMix::Gunner);
    }
    GunSpec twin;
    twin.rpm = 2300.0f;
    twin.barrels = 2;
    CHECK(one_gun_rpm(twin) == 1150);
    // A two-seater's gunner is a gunner's slot once fitted.
    const GunFit bf110 = gun_fit_of(fitted_type(PlaneId::Bf110C, {}));
    CHECK(std::any_of(bf110.slot.begin(), bf110.slot.begin() + bf110.count,
                      [](const GunFitSlot& g) { return g.gunner && g.cockpit == GunMix::Gunner; }));
}

TEST_CASE("The tables the game builds: every type and rate the planes fly with, found by type and "
          "the nearest rate") {
    const std::vector<GunTableKey> keys = gun_table_keys();
    CHECK(std::is_sorted(keys.begin(), keys.end()));
    CHECK(std::adjacent_find(keys.begin(), keys.end()) == keys.end());
    for (int t = 0; t < kGunTypes; ++t) {
        const auto type = static_cast<GunType>(t);
        CAPTURE(gun_type_id(type));
        const int at = find_gun_table(keys, type, gun_sheet_rpm(type));
        REQUIRE(at >= 0);
        CHECK(keys[static_cast<std::size_t>(at)] == GunTableKey{type, gun_sheet_rpm(type)});
    }
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        for (int s = 0; s < std::max(1, ladder_steps(plane, FitPart::Guns)); ++s) {
            const GunFit fit = gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, s)));
            for (int g = 0; g < fit.count; ++g) {
                const GunFitSlot& slot = fit.slot[static_cast<std::size_t>(g)];
                CHECK(
                    std::binary_search(keys.begin(), keys.end(), GunTableKey{slot.type, slot.rpm}));
            }
        }
    }
    // A rate it hasn't: the same type's nearest.
    const int near = find_gun_table(keys, GunType::Browning303, 1149);
    REQUIRE(near >= 0);
    CHECK(keys[static_cast<std::size_t>(near)] == GunTableKey{GunType::Browning303, 1150});
    CHECK(find_gun_table({}, GunType::Browning303, 1150) == -1);
}

TEST_CASE("A slot's new rounds: the fired difference, none for a drop, capped at what the ticks "
          "between could fire") {
    CHECK(new_rounds(10, 11, 1150.0f, 1) == 1);
    CHECK(new_rounds(10, 12, 1150.0f, 2) == 2);
    CHECK(new_rounds(10, 10, 1150.0f, 1) == 0);
    CHECK(new_rounds(10, 4, 1150.0f, 1) == 0); // a respawn or a reconciliation
    CHECK(new_rounds(10, 13, 1150.0f, 0) == 0);
    // One tick at 1,150 a minute fires at most one (and one more for the edge).
    CHECK(new_rounds(0, 50, 1150.0f, 1) == 2);
    CHECK(new_rounds(0, 50, 1150.0f, 10) == 11);
    // Past 3,600 a minute more than one a tick: the M61A2's 6,000, two.
    CHECK(new_rounds(0, 50, 6000.0f, 1) == 3);
    // A host's counts can be anything: the widest jump is capped like any other, the widest drop
    // nothing.
    constexpr int kLeast = std::numeric_limits<int>::min();
    constexpr int kMost = std::numeric_limits<int>::max();
    CHECK(new_rounds(kLeast, kMost, 1150.0f, 1) == 2);
    CHECK(new_rounds(-5, kMost, 1150.0f, 1) == 2);
    CHECK(new_rounds(kMost, kLeast, 1150.0f, 1) == 0);
}

TEST_CASE("The guns' numbers from the tuning are the voice's defaults") {
    CHECK(gun_params_of(SoundParams{}) == GunSoundParams{});
    SoundParams p;
    p.gun_drive_db = 12.0f;
    p.gun_ceiling_db = -6.0f;
    p.gun_attack_ms = 2.0f;
    p.gun_release_ms = 80.0f;
    p.gun_level_spread = 0.25f;
    const GunSoundParams g = gun_params_of(p, GunLead::Crack);
    CHECK(g.lead == GunLead::Crack);
    CHECK(g.drive_cdb == 1200);
    CHECK(g.ceiling_cdb == -600);
    CHECK(g.attack_us == 2000);
    CHECK(g.release_ms == 80);
    CHECK(g.level_spread == kUnity / 4);
}

TEST_CASE("Your guns as heard: ARCADE close and open, SIMULATION each slot's cockpit mix, muffled; "
          "your gunner the gunner's mix, own_gunner of your guns wherever they're set") {
    const SoundParams p;
    const GunFit hurricane = gun_fit_of(plane_type(PlaneId::Hurricane1));
    const auto arcade = own_slots(hurricane, HearMode::Arcade, p);
    const auto sim = own_slots(hurricane, HearMode::Simulation, p);
    for (int s = 0; s < hurricane.count; ++s) {
        const auto i = static_cast<std::size_t>(s);
        CHECK(arcade[i].mix == GunMix::Close);
        CHECK(sim[i].mix == GunMix::Wing);
        CHECK(arcade[i].rpm == 1150);
        CHECK(arcade[i].guns == 2);
        CHECK(arcade[i].gain == kUnity);
        CHECK(arcade[i].tables == nullptr); // the front end's to fill
    }
    GunFit with_gunner;
    with_gunner.count = 2;
    with_gunner.slot[0] = {GunType::Mg17, 2, 1200, GunMix::Cowl, false};
    with_gunner.slot[1] = {GunType::Mg15, 1, 1000, GunMix::Gunner, true};
    // The mode's gain is the whole voice's (own_guns_heard), so your gunner's slot is the same
    // share of your guns' in both modes, at the defaults and wherever your guns are set, off too.
    const auto gunner_at = [&](const SoundParams& q, float share) {
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            CAPTURE(mode == HearMode::Simulation);
            const auto slots = own_slots(with_gunner, mode, q);
            CHECK(slots[1].mix == GunMix::Gunner);
            CHECK(std::abs(static_cast<float>(slots[1].gain) -
                           share * static_cast<float>(kUnity)) <= 1.0f);
            CHECK(slots[0].gain == kUnity);
        }
    };
    CHECK(p.own_gunner == doctest::Approx(0.7f));
    gunner_at(p, 0.7f);
    for (const float guns : {0.0f, 0.1f, 0.4f, 1.0f, 2.0f}) {
        for (const float sim_guns : {0.0f, 0.25f, 0.63f, 1.0f, 2.0f}) {
            CAPTURE(guns);
            CAPTURE(sim_guns);
            SoundParams q;
            q.own_guns = guns;
            q.sim_own_guns = sim_guns;
            gunner_at(q, 0.7f);
            q.own_gunner = 0.0f;
            gunner_at(q, 0.0f);
            q.own_gunner = 5.0f; // held to 2
            gunner_at(q, 2.0f);
            CHECK(own_guns_heard(HearMode::Arcade, Cockpit::Closed, q).gain == guns);
            CHECK(own_guns_heard(HearMode::Simulation, Cockpit::Closed, q).gain == sim_guns);
        }
    }
    CHECK(own_slots(with_gunner, HearMode::Simulation, p)[0].mix == GunMix::Cowl);
    const VoiceParams a = own_guns_heard(HearMode::Arcade, Cockpit::Closed, p);
    const VoiceParams s = own_guns_heard(HearMode::Simulation, Cockpit::Closed, p);
    CHECK(a.gain == doctest::Approx(p.own_guns));
    CHECK(s.gain == doctest::Approx(p.sim_own_guns));
    CHECK(s.muffle_hz < a.muffle_hz);
}

TEST_CASE("Your gun voice: started on your first rounds, fed each tick's, stopped after the last; "
          "silent from the camera and at a Guns volume of 0") {
    Rules rules;
    std::vector<Body> bodies{flying(PlaneId::Hurricane1), flying(PlaneId::Bf109E3)};
    bodies[1].x = 300.0f;
    const SoundParams p;
    GunListen listen;
    std::vector<GunVoiceAction> out;
    const auto frame = [&](std::uint32_t tick, bool allowed = true, int eye = 0,
                           HearMode mode = HearMode::Arcade) {
        out.clear();
        listen.plan(bodies, rules, listener_of(bodies, eye, 0, mode), p, GunClocks::world(tick),
                    allowed, out);
        return out;
    };
    const auto kinds = [&]() {
        std::vector<GunVoiceAction::Kind> k;
        for (const GunVoiceAction& a : out) {
            k.push_back(a.kind);
        }
        return k;
    };
    using K = GunVoiceAction::Kind;
    // Not firing: nothing.
    CHECK(frame(100).empty());
    CHECK(frame(101).empty());
    // Two of the four entries fire a round: started, kept to the plane's fit, then fed.
    bodies[0].loadout.guns[0].fired += 1;
    bodies[0].loadout.guns[2].fired += 1;
    frame(102);
    REQUIRE(kinds() == std::vector<K>{K::Start, K::Fire});
    CHECK(out[0].fit == gun_fit_of(plane_type(PlaneId::Hurricane1)));
    CHECK(out[0].slots[0].mix == GunMix::Close);
    CHECK(out[0].seeds[0] == gun_seed(0, 0));
    CHECK(out[0].seeds[1] == gun_seed(0, 1));
    CHECK(out[0].gun == gun_params_of(p));
    CHECK(out[1].rounds == std::array<int, kMaxGunSlots>{1, 0, 1, 0});
    CHECK(listen.on());
    // The next tick's: fed, not started again; another plane's firing is not yours.
    bodies[0].loadout.guns[1].fired += 1;
    bodies[1].loadout.guns[0].fired += 5;
    frame(103);
    REQUIRE(kinds() == std::vector<K>{K::Fire});
    CHECK(out[0].rounds == std::array<int, kMaxGunSlots>{0, 1, 0, 0});
    // A frame within the same tick: nothing new.
    CHECK(frame(103).empty());
    // A drop (a respawn's fresh loadout) counts as nothing.
    bodies[0].loadout.guns[0].fired = 0;
    CHECK(frame(104).empty());
    // The last rounds, then kGunStopTicks on: stopped.
    CHECK(frame(103 + kGunStopTicks).empty());
    frame(104 + kGunStopTicks);
    CHECK(kinds() == std::vector<K>{K::Stop});
    CHECK_FALSE(listen.on());
    // At a Guns volume of 0 none starts, and one playing stops.
    bodies[0].loadout.guns[0].fired += 2;
    CHECK(frame(300, false).empty());
    bodies[0].loadout.guns[0].fired += 2;
    frame(301);
    REQUIRE(kinds() == std::vector<K>{K::Start, K::Fire});
    CHECK(out[1].rounds[0] == 2);
    frame(302, false);
    CHECK(kinds() == std::vector<K>{K::Stop});
    // Sound Mode changed: stopped; the next rounds start it in the new mode's mixes.
    bodies[0].loadout.guns[0].fired += 1;
    frame(303);
    REQUIRE(kinds() == std::vector<K>{K::Start, K::Fire});
    bodies[0].loadout.guns[0].fired += 1;
    frame(304, true, 0, HearMode::Simulation);
    REQUIRE(kinds() == std::vector<K>{K::Stop, K::Start, K::Fire});
    CHECK(out[1].slots[0].mix == GunMix::Wing);
    // From the camera (the view on another plane): your guns stop, counted afresh after.
    bodies[0].loadout.guns[0].fired += 1;
    frame(305, true, 1, HearMode::Simulation);
    CHECK(kinds() == std::vector<K>{K::Stop});
    bodies[0].loadout.guns[0].fired += 3;
    CHECK(frame(306, true, 1, HearMode::Simulation).empty());
    // Back in your cockpit: the rounds fired while away aren't played late.
    CHECK(frame(307, true, 0, HearMode::Simulation).empty());
    // The voice gone (its notice): the next rounds start it again.
    bodies[0].loadout.guns[0].fired += 1;
    frame(308);
    REQUIRE(kinds() == std::vector<K>{K::Start, K::Fire});
    listen.forget();
    bodies[0].loadout.guns[0].fired += 1;
    frame(309);
    CHECK(kinds() == std::vector<K>{K::Start, K::Fire});
    // No flight under the screen: stopped.
    std::vector<GunVoiceAction> stop;
    listen.stop_all(stop);
    REQUIRE(stop.size() == 1);
    CHECK(stop[0].kind == K::Stop);
}

TEST_CASE(
    "In a joined game your guns run on your plane's own clock, however late the others' news: "
    "every round once, none in a burst, on the change of clock too") {
    Rules rules;
    std::vector<Body> bodies{flying(PlaneId::Hurricane1)};
    const SoundParams p;
    GunListen listen;
    using K = GunVoiceAction::Kind;
    int heard = 0;
    int most = 0; // the most rounds a frame
    int stops = 0;
    const auto frame = [&](const GunClocks& clocks) {
        std::vector<GunVoiceAction> out;
        listen.plan(bodies, rules, listener_of(bodies, 0), p, clocks, true, out);
        for (const GunVoiceAction& a : out) {
            stops += a.kind == K::Stop ? 1 : 0;
            if (a.kind == K::Fire) {
                heard += a.rounds[0];
                most = std::max(most, a.rounds[0]);
            }
        }
        return out;
    };
    int& fired = bodies[0].loadout.guns[0].fired;
    // Joining a battle: the count starts at what your plane has fired (a rejoin's keeps it).
    fired = 40;
    std::uint32_t own = 1;
    std::uint32_t shown = 5000;
    CHECK(frame(GunClocks::client(own, shown + 6, shown)).empty());
    // A round every other tick while the time shown moves on, stands still for 30 ticks (late
    // snapshots), then catches up two at a time.
    int rounds = 0;
    for (int t = 0; t < 120; ++t) {
        ++own;
        shown += t < 30 ? 1u : t < 60 ? 0u : t < 90 ? 2u : 1u;
        if (t % 2 == 0) {
            ++fired;
            ++rounds;
        }
        (void)frame(GunClocks::client(own, shown + 6, shown));
        CHECK(heard == rounds); // each as it's fired
    }
    CHECK(most == 1);
    CHECK(stops == 0);
    CHECK(listen.on());

    // The battle over, back on the world's tick (far ahead of your own count): the voice stops,
    // and what was fired between isn't played.
    fired += 25;
    std::vector<GunVoiceAction> out = frame(GunClocks::world(shown));
    REQUIRE(out.size() == 1);
    CHECK(out[0].kind == K::Stop);
    CHECK(heard == rounds);
    // The next round starts it again.
    ++fired;
    out = frame(GunClocks::world(shown + 1));
    REQUIRE(out.size() == 2);
    CHECK(out[0].kind == K::Start);
    CHECK(out[1].rounds[0] == 1);
    // Into another battle: your count starts again from the bottom, and so does the voice; then
    // every round again.
    fired += 25;
    out = frame(GunClocks::client(1, 6, 0));
    REQUIRE(out.size() == 1);
    CHECK(out[0].kind == K::Stop);
    ++fired;
    out = frame(GunClocks::client(2, 6, 0));
    REQUIRE(out.size() == 2);
    CHECK(out[1].rounds[0] == 1);
    // The host's battle started afresh under the same join (your count goes back): the same.
    fired = 3;
    out = frame(GunClocks::client(1, 6, 0));
    REQUIRE(out.size() == 1);
    CHECK(out[0].kind == K::Stop);
    ++fired;
    out = frame(GunClocks::client(2, 6, 0));
    REQUIRE(out.size() == 2);
    CHECK(out[1].rounds[0] == 1);
}

TEST_CASE(
    "In a joined game your gunner's rounds come with the host's snapshots, a few at once after "
    "a lost one, and every one is heard") {
    Rules rules;
    std::vector<Body> bodies{flying(PlaneId::Bf110C)};
    const PlaneRules& plane = plane_of(rules, bodies[0]);
    const GunFit fit = gun_fit_of(plane_type(PlaneId::Bf110C));
    int gunner = -1;
    for (int s = 0; s < fit.count; ++s) {
        gunner = fit.slot[static_cast<std::size_t>(s)].gunner ? s : gunner;
    }
    REQUIRE(gunner > 0);
    const auto g = static_cast<std::size_t>(gunner);
    rules.planes[static_cast<std::size_t>(PlaneId::Bf110C)].guns[g] =
        plane_type(PlaneId::Bf110C).guns[g]; // the gunner aboard (his fit)
    rules.planes[static_cast<std::size_t>(PlaneId::Bf110C)].gun_count = fit.count;
    REQUIRE(gun_fit_of(plane) == fit);
    const SoundParams p;
    GunListen listen;
    std::array<int, kMaxGunSlots> heard{};
    std::uint32_t own = 0;
    std::uint32_t newest = 1000;
    const auto frame = [&]() {
        std::vector<GunVoiceAction> out;
        listen.plan(bodies, rules, listener_of(bodies, 0), p,
                    GunClocks::client(++own, newest, newest - 6), true, out);
        for (const GunVoiceAction& a : out) {
            for (std::size_t s = 0; s < heard.size() && a.kind == GunVoiceAction::Kind::Fire; ++s) {
                heard[s] += a.rounds[s];
            }
        }
    };
    frame();
    int sent = 0; // the gunner's, by the host's tick: 1,000 a minute
    int yours = 0;
    for (int t = 1; t <= 240; ++t) {
        // Your own front gun, a round every third tick, at once.
        if (t % 3 == 0) {
            ++bodies[0].loadout.guns[0].fired;
            ++yours;
        }
        // A snapshot every other tick, the ones from 100 to 116 lost.
        if (t % 2 == 0 && (t < 100 || t > 116)) {
            newest = 1000u + static_cast<std::uint32_t>(t);
            sent = t * 1000 / 3600;
            bodies[0].loadout.guns[g].fired = sent;
        }
        frame();
        CHECK(heard[g] == sent);
        CHECK(heard[0] == yours);
    }
}
