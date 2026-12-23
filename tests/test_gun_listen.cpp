#include "core/gun_listen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "core/gun_spec.hpp"
#include "core/iso.hpp"
#include "core/mixer.hpp"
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
    CHECK(used.size() == static_cast<std::size_t>(kGunTypes)); // all 28 are flown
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
    cowl.synced = true; // through the propeller: right ahead, wherever it sits (decided 42)
    CHECK(cockpit_mix(cowl) == GunMix::Cowl);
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

TEST_CASE("A synchronised gun has the cowl mix wherever it sits (decided 42): of every plane and "
          "fit, that changes the Fw 190F-8's and D-9's wing-root MG 151/20s alone") {
    std::set<std::string> changed;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        for (int step = 0; step < std::max(1, ladder_steps(plane, FitPart::Guns)); ++step) {
            const PlaneType t = fitted_type(plane, outfit_with(FitPart::Guns, step));
            for (int g = 0; g < t.gun_count; ++g) {
                const GunSpec& gun = t.guns[static_cast<std::size_t>(g)];
                CHECK((!gun.synced || cockpit_mix(gun) == GunMix::Cowl));
                GunSpec before = gun;
                before.synced = false; // by its place alone
                if (cockpit_mix(gun) != cockpit_mix(before)) {
                    CHECK(gun.type == GunType::Mg151_20);
                    CHECK(cockpit_mix(before) == GunMix::Wing);
                    changed.insert(std::string(t.id) + "-" + std::to_string(step));
                }
            }
        }
    }
    CHECK(changed == std::set<std::string>{"fw190f8-0", "fw190d9-0", "fw190d9-1", "fw190d9-2"});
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
    CHECK(out[0].voice == kOwnGuns);
    CHECK(out[0].body == 0);
    CHECK(out[0].keep);
    CHECK(out[0].params.pitch == 1.0f);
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

// ---- Everyone else's guns (build plan C) ----

namespace {

using K = GunVoiceAction::Kind;

// The others' guns as a front end has them: the plan carried out on a voice for each, counting the
// rounds each body was heard to fire.
struct Around {
    Rules rules;
    SoundParams p;
    std::vector<Body> bodies;
    std::vector<Round> rounds; // a joined game's
    HearMode mode = HearMode::Arcade;
    bool allowed = true;
    int room = 0;
    bool engines_waiting = false;
    OtherGuns others;
    std::array<int, kGunVoicesHeard> on{}; // each voice's body + 1 while it plays
    std::array<VoiceParams, kGunVoicesHeard> params{};
    std::map<int, int> heard; // by body: the rounds fed
    std::vector<GunVoiceAction> out;

    // Adds a plane `x` u east of the origin, level with every other.
    int add(PlaneId type, float x) {
        Body b = flying(type);
        b.x = x;
        bodies.push_back(b);
        return static_cast<int>(bodies.size()) - 1;
    }
    void fire(int body, int n = 1, int slot = 0) {
        bodies[static_cast<std::size_t>(body)].loadout.guns[static_cast<std::size_t>(slot)].fired +=
            n;
    }
    const std::vector<GunVoiceAction>& frame(const GunClocks& clocks, int eye = 0, int you = 0) {
        out.clear();
        others.plan(GunScene{bodies, bodies, rounds}, rules, listener_of(bodies, eye, you, mode), p,
                    clocks, allowed, room, engines_waiting, out);
        for (const GunVoiceAction& a : out) {
            REQUIRE(a.voice >= 1);
            REQUIRE(a.voice <= kMaxOtherGuns);
            const auto v = static_cast<std::size_t>(a.voice);
            if (a.kind == K::Start) {
                CHECK(on[v] == 0); // never over a voice still playing
                on[v] = a.body + 1;
                params[v] = a.params;
            } else {
                CHECK(on[v] == a.body + 1); // only ever the voice it plays
            }
            if (a.kind == K::Set) {
                params[v] = a.params;
            } else if (a.kind == K::Fire) {
                for (const int r : a.rounds) {
                    heard[a.body] += r;
                }
            } else if (a.kind == K::Stop) {
                on[v] = 0;
            }
        }
        return out;
    }
    const std::vector<GunVoiceAction>& frame(std::uint32_t tick, int eye = 0) {
        return frame(GunClocks::world(tick), eye);
    }
    [[nodiscard]] int voice_of(int body) const {
        for (std::size_t v = 1; v < on.size(); ++v) {
            if (on[v] == body + 1) {
                return static_cast<int>(v);
            }
        }
        return 0;
    }
    [[nodiscard]] const VoiceParams& of(int body) const {
        REQUIRE(voice_of(body) > 0);
        return params[static_cast<std::size_t>(voice_of(body))];
    }
    [[nodiscard]] int playing() const {
        return static_cast<int>(std::count_if(on.begin(), on.end(), [](int b) { return b != 0; }));
    }
    [[nodiscard]] int count(K kind, int body = -1) const {
        return static_cast<int>(std::count_if(out.begin(), out.end(), [&](const GunVoiceAction& a) {
            return a.kind == kind && (body < 0 || a.body == body);
        }));
    }
    // The audio thread's notice that `body`'s voice is gone.
    void drop(int body) {
        const int v = voice_of(body);
        REQUIRE(v > 0);
        on[static_cast<std::size_t>(v)] = 0;
        others.dropped(v);
    }
};

// A round of `owner`'s from its gun slot `gun`, fired on tick `born`.
Round round_of(int owner, std::uint32_t born, int gun = 0, bool gunner = false) {
    Round r;
    r.owner = owner;
    r.born = born;
    r.gun = static_cast<std::uint8_t>(gun);
    r.gunner = gunner;
    r.life_s = 1.0f;
    return r;
}

} // namespace

TEST_CASE(
    "Another plane's guns: heard from its first rounds after it's seen, every one once, in "
    "the outside mix, and stopped after its last; yours aren't among them from your cockpit") {
    Around a;
    a.add(PlaneId::Hurricane1, 0.0f); // you
    const int foe = a.add(PlaneId::Bf109E3, 300.0f);
    a.fire(foe, 137); // fired long before it's seen
    CHECK(a.frame(100).empty());
    CHECK(a.frame(101).empty());
    a.fire(foe, 1, 0);
    a.fire(foe, 1, 2);
    a.fire(0, 4); // yours: GunListen's
    a.frame(102);
    REQUIRE(a.count(K::Start) == 1);
    REQUIRE(a.out.size() == 2);
    const GunVoiceAction start = a.out[0];
    CHECK(start.body == foe);
    CHECK_FALSE(start.keep);
    CHECK(start.fit == gun_fit_of(plane_type(PlaneId::Bf109E3)));
    for (int s = 0; s < start.fit.count; ++s) {
        CHECK(start.slots[static_cast<std::size_t>(s)].mix == GunMix::Outside);
        CHECK(start.slots[static_cast<std::size_t>(s)].gain == kUnity);
        CHECK(start.seeds[static_cast<std::size_t>(s)] == gun_seed(foe, s));
    }
    CHECK(start.gun.air);
    GunSoundParams yours = gun_params_of(a.p);
    yours.air = true;
    CHECK(start.gun == yours); // else as yours
    CHECK(a.heard[foe] == 2);
    CHECK(a.heard.count(0) == 0);
    // Two frames in a tick: counted once.
    a.fire(foe);
    a.frame(103);
    a.frame(103);
    CHECK(a.heard[foe] == 3);
    // A drop (its rounds loaded afresh) is nothing; the next is one.
    a.bodies[static_cast<std::size_t>(foe)].loadout.guns[0].fired = 0;
    a.frame(104);
    CHECK(a.heard[foe] == 3);
    a.fire(foe);
    a.frame(105);
    CHECK(a.heard[foe] == 4);
    // More than the ticks between could fire: capped.
    a.fire(foe, 500);
    a.frame(106);
    CHECK(a.heard[foe] <= 4 + 2);
    CHECK(a.count(K::Start) == 0);
    // kGunStopTicks after its last, let go.
    for (std::uint32_t t = 107; t <= 106 + kGunStopTicks; ++t) {
        CHECK(a.frame(t).empty());
    }
    a.frame(107 + kGunStopTicks);
    CHECK(a.count(K::Stop, foe) == 1);
    CHECK(a.playing() == 0);
    // No guns at a Guns volume of 0; what's fired meanwhile isn't played when it's back up.
    a.allowed = false;
    a.fire(foe);
    CHECK(a.frame(300).empty());
    a.allowed = true;
    CHECK(a.frame(301).empty());
    a.fire(foe);
    a.frame(302);
    CHECK(a.count(K::Start) == 1);
    a.allowed = false;
    a.frame(303);
    CHECK(a.count(K::Stop, foe) == 1);
}

TEST_CASE("No burst of old rounds: a body come back as another plane or fit, a plane seen again, a "
          "battle begun afresh and a jump of the clock all count from now") {
    Around a;
    a.add(PlaneId::Hurricane1, 0.0f);
    const int foe = a.add(PlaneId::Bf109E3, 300.0f);
    Body& b = a.bodies[static_cast<std::size_t>(foe)];
    a.frame(10);
    a.fire(foe);
    a.frame(11);
    REQUIRE(a.heard[foe] == 1);
    // Another plane in its body, its guns well fired: the voice stops, and nothing's played.
    b.type = static_cast<std::uint8_t>(PlaneId::Bf110C);
    a.fire(foe, 60);
    a.frame(12);
    CHECK(a.count(K::Stop, foe) == 1);
    CHECK(a.heard[foe] == 1);
    a.fire(foe);
    a.frame(13);
    CHECK(a.count(K::Start, foe) == 1);
    CHECK(a.heard[foe] == 2);
    // The same plane with another fit.
    const int fit = a.rules.add_fit(Fit{PlaneId::Bf110C, outfit_with(FitPart::Guns, 1)});
    REQUIRE_FALSE(gun_fit_of(plane_of(a.rules, b)) ==
                  gun_fit_of(a.rules.fitted[static_cast<std::size_t>(fit)]));
    b.fit = static_cast<std::int8_t>(fit);
    a.fire(foe, 40);
    a.frame(14);
    CHECK(a.count(K::Stop, foe) == 1);
    CHECK(a.heard[foe] == 2);
    // Down (its voice let go), then flying again with more fired than it had.
    a.fire(foe);
    a.frame(15);
    CHECK(a.heard[foe] == 3);
    b.outcome = Outcome::Crashed;
    a.frame(16);
    CHECK(a.count(K::Stop, foe) == 1);
    a.fire(foe, 30);
    a.frame(17);
    b.outcome = Outcome::Flying;
    a.frame(18);
    CHECK(a.heard[foe] == 3);
    a.fire(foe);
    a.frame(19);
    CHECK(a.heard[foe] == 4);
    // The clock jumps (a long gap): let go, its voice playing on with the next round.
    a.fire(foe, 25);
    a.frame(20 + kGunJumpTicks);
    CHECK(a.heard[foe] == 4);
    a.fire(foe);
    a.frame(21 + kGunJumpTicks);
    CHECK(a.heard[foe] == 5);
    CHECK(a.count(K::Start) == 0);
    // As far as that and no further is played, within what those ticks could fire.
    a.fire(foe, 3);
    a.frame(21 + 2 * kGunJumpTicks);
    CHECK(a.heard[foe] == 8);
    // A battle begun afresh: the clock goes back. Every voice stops, every plane counts anew.
    a.fire(foe, 25);
    a.frame(3);
    CHECK(a.count(K::Stop, foe) == 1);
    CHECK(a.heard[foe] == 8);
    a.fire(foe);
    a.frame(4);
    CHECK(a.heard[foe] == 9);
    // Fewer bodies (the range started again), then another in the place.
    const Body again = b;
    a.bodies.resize(1);
    a.frame(5);
    CHECK(a.count(K::Stop, foe) == 1);
    a.bodies.push_back(again);
    a.fire(foe, 9);
    a.frame(6);
    CHECK(a.heard[foe] == 9);
    // No flight, then flying again.
    a.fire(foe);
    a.frame(7);
    CHECK(a.heard[foe] == 10);
    std::vector<GunVoiceAction> stop;
    a.others.stop_all(stop);
    REQUIRE(stop.size() == 1);
    CHECK(stop[0].kind == K::Stop);
    a.on = {};
    a.fire(foe, 9);
    a.frame(8);
    CHECK(a.heard[foe] == 10);
}

TEST_CASE("A joined game: the others' rounds are counted from the host's news of each, as they "
          "come due: each once, late ones with their planes, none old; your own from yours") {
    // The rounds by themselves: whose, from which gun, from when.
    RoundCounts counts;
    std::vector<Round> air{round_of(1, 98), round_of(1, 99, 2), round_of(2, 99), round_of(0, 99),
                           round_of(-3, 99)};
    counts.update(air, 3, 0, 100);
    CHECK(counts.fired(1, 0) == 1);
    CHECK(counts.fired(1, 2) == 1);
    CHECK(counts.fired(2, 0) == 1);
    CHECK(counts.fired(0, 0) == 0); // yours
    counts.update(air, 3, 0, 101);  // still in the air: counted once
    CHECK(counts.fired(1, 0) == 1);
    air.push_back(round_of(1, 100));
    air.push_back(round_of(1, 101));
    counts.update(air, 3, 0, 102);
    CHECK(counts.fired(1, 0) == 3);
    air.push_back(round_of(1, 110)); // fired long before it came due
    air.push_back(round_of(1, 130));
    air.push_back(round_of(9, 130)); // no such body
    counts.update(air, 3, 0, 111 + kGunJumpTicks);
    CHECK(counts.fired(1, 0) == 4);
    CHECK(counts.fired(9, 0) == 0);
    CHECK(counts.fired(1, -1) == 0);
    counts.clear();
    CHECK(counts.fired(1, 0) == 0);

    // In the plan: a teammate firing 1,200 a minute, its rounds in with every other tick's
    // snapshot; the tick shown stands still for 20 of your ticks, then moves on two at a time.
    Around a;
    a.add(PlaneId::Hurricane1, 0.0f);
    const int mate = a.add(PlaneId::Hurricane1, 200.0f);
    std::uint32_t own = 1;
    std::uint32_t shown = 1000;
    std::uint32_t host = 1000; // the host's tick its rounds are fired on, up to the one shown
    int sent = 0;
    int most = 0;
    a.rounds.push_back(round_of(mate, 990)); // in the air already as you come in
    a.frame(GunClocks::client(own, shown + 6, shown));
    for (int t = 0; t < 200; ++t) {
        ++own;
        shown += t >= 60 && t < 80 ? 0 : t >= 80 && t < 100 ? 2 : 1;
        while (host + 2 <= shown) { // a snapshot of two ticks' rounds comes due
            for (int k = 0; k < 2; ++k, ++host) {
                if (host % 3 == 0) {
                    a.rounds.push_back(round_of(mate, host));
                    ++sent;
                }
            }
        }
        const int was = a.heard[mate];
        a.frame(GunClocks::client(own, shown + 6, shown));
        most = std::max(most, a.heard[mate] - was);
        CHECK(a.heard[mate] == sent);
        CHECK(a.count(K::Stop) == 0);
    }
    CHECK(sent > 60);
    CHECK(most <= 2); // caught up two ticks at a time, never all at once
    // The bodies' own counts aren't read for it (the host doesn't send them).
    a.fire(mate, 50);
    ++own;
    ++shown;
    a.frame(GunClocks::client(own, shown + 6, shown));
    CHECK(a.heard[mate] == sent);
    // Yours, from the camera: your plane's own counts, on your own ticks.
    a.bodies[0].damage.going_down = true;
    a.frame(GunClocks::client(++own, shown + 6, shown));
    a.fire(0);
    a.frame(GunClocks::client(++own, shown + 6, shown));
    CHECK(a.heard[0] == 1);
    // Back on the world's tick (the battle left): a new count.
    a.rounds.push_back(round_of(mate, shown));
    a.frame(GunClocks::world(shown + 1));
    CHECK(a.heard[mate] == sent);
    CHECK(a.playing() == 0);
}

TEST_CASE("The nearest gun_voices firing planes are heard, one already heard ranked 2 dB louder; "
          "none past gun_voices, out of range or silent") {
    Around a;
    a.p.gun_voices = 3;
    a.add(PlaneId::Hurricane1, 0.0f);
    std::vector<int> foes;
    for (int k = 1; k <= 6; ++k) {
        foes.push_back(a.add(PlaneId::Bf109E3, 200.0f * static_cast<float>(k)));
    }
    const int far = a.add(PlaneId::Bf109E3, 5900.0f); // in range, but under -48 dB
    const int out_of_range = a.add(PlaneId::Bf109E3, 7000.0f);
    std::uint32_t tick = 1;
    const auto all_fire = [&](std::initializer_list<int> not_these = {}) {
        for (std::size_t b = 1; b < a.bodies.size(); ++b) {
            if (std::find(not_these.begin(), not_these.end(), static_cast<int>(b)) ==
                not_these.end()) {
                a.fire(static_cast<int>(b));
            }
        }
        a.frame(++tick);
    };
    a.frame(tick);
    // The nearest three that fire: the first is silent, so the 2nd, 3rd and 4th.
    all_fire({foes[0]});
    CHECK(a.playing() == 3);
    for (const int k : {1, 2, 3}) {
        CHECK(a.voice_of(foes[static_cast<std::size_t>(k)]) > 0);
    }
    // The nearest joins in: the farthest of them goes.
    all_fire();
    CHECK(a.playing() == 3);
    CHECK(a.voice_of(foes[0]) > 0);
    CHECK(a.voice_of(foes[3]) == 0);
    CHECK(a.voice_of(far) == 0);
    CHECK(a.voice_of(out_of_range) == 0);
    // The 4th comes a little nearer than the 3rd, not 2 dB louder: the 3rd keeps its voice.
    a.bodies[static_cast<std::size_t>(foes[3])].x = 580.0f;
    all_fire();
    CHECK(a.voice_of(foes[2]) > 0);
    CHECK(a.count(K::Start) == 0);
    // Well nearer: it takes it.
    a.bodies[static_cast<std::size_t>(foes[3])].x = 250.0f;
    all_fire();
    CHECK(a.voice_of(foes[2]) == 0);
    CHECK(a.voice_of(foes[3]) > 0);
    // Never more than kMaxOtherGuns, nor any at 0.
    a.p.gun_voices = 99;
    for (int k = 0; k < 20; ++k) {
        a.add(PlaneId::Bf109E3, 300.0f + static_cast<float>(k));
    }
    a.frame(++tick);
    all_fire();
    CHECK(a.playing() == kMaxOtherGuns);
    a.p.gun_voices = 0;
    all_fire();
    CHECK(a.playing() == 0);
    // Out of range as it fires: let go.
    a.p.gun_voices = 8;
    all_fire();
    CHECK(a.voice_of(foes[0]) > 0);
    a.bodies[static_cast<std::size_t>(foes[0])].x = 9000.0f;
    all_fire();
    CHECK(a.voice_of(foes[0]) == 0);
}

TEST_CASE("How others' guns are heard: a share of yours in each mode, by the distance, through the "
          "air and your cockpit; from the camera in open air at your ARCADE level, the plane it "
          "rides with full and with no Doppler") {
    const SoundParams p; // own_guns 0.4, sim_own_guns 0.63, other_guns 1
    const Muffle open;
    // Right beside you: as loud as your own.
    CHECK(outside_guns_heard(0.0f, HearMode::Arcade, true, open, p).gain ==
          doctest::Approx(p.own_guns));
    CHECK(outside_guns_heard(0.0f, HearMode::Simulation, true, open, p).gain ==
          doctest::Approx(p.sim_own_guns));
    CHECK(outside_guns_heard(0.0f, HearMode::Simulation, false, open, p).gain ==
          doctest::Approx(p.own_guns));
    // They follow if yours move, and by their share.
    SoundParams q;
    q.own_guns = 0.2f;
    q.other_guns = 0.5f;
    CHECK(outside_guns_heard(0.0f, HearMode::Arcade, true, open, q).gain == doctest::Approx(0.1f));

    Around a;
    a.add(PlaneId::Spitfire9, 0.0f); // you: a closed canopy
    const int foe = a.add(PlaneId::Bf109E3, 400.0f);
    a.bodies[static_cast<std::size_t>(foe)].heading_deg = 270.0f; // at you
    const auto start = [&](std::uint32_t tick, int eye) -> VoiceParams {
        a.frame(tick, eye);
        a.fire(foe);
        a.frame(tick + 1, eye);
        const VoiceParams v = a.of(foe);
        std::vector<GunVoiceAction> stop;
        a.others.stop_all(stop);
        a.on = {};
        return v;
    };
    // ARCADE, 400 u away: half, open, panned to its side, its pitch up as it comes.
    VoiceParams v = start(10, 0);
    CHECK(v.gain == doctest::Approx(0.4f * 0.5f));
    CHECK(v.muffle_hz == kOpenHz); // the air's from falloff_u on
    CHECK(v.pan > 0.1f);
    const float pitch = v.pitch;
    CHECK(pitch > 1.1f);
    // SIMULATION: yours there, through your canopy.
    a.mode = HearMode::Simulation;
    v = start(20, 0);
    CHECK(v.gain == doctest::Approx(0.63f * 0.5f * p.canopy_gain));
    CHECK(v.muffle_hz == doctest::Approx(p.canopy_hz));
    CHECK(v.pitch == doctest::Approx(pitch));
    // An open cockpit muffles less.
    a.bodies[0].type = static_cast<std::uint8_t>(PlaneId::Fury1);
    v = start(30, 0);
    CHECK(v.gain == doctest::Approx(0.63f * 0.5f * p.open_cockpit_gain));
    CHECK(v.muffle_hz == doctest::Approx(p.open_cockpit_hz));
    // You down, watching it: open air in SIMULATION too, full, and no Doppler.
    a.bodies[0].outcome = Outcome::Crashed;
    v = start(40, foe);
    CHECK(v.gain == doctest::Approx(0.4f));
    CHECK(v.muffle_hz == kOpenHz);
    CHECK(v.pitch == 1.0f);
    // The camera on your plane going down: yours is heard from it like any other.
    a.bodies[0].outcome = Outcome::Flying;
    a.bodies[0].damage.going_down = true;
    a.frame(50);
    a.fire(0);
    a.frame(51);
    CHECK(a.count(K::Start, 0) == 1);
    CHECK(a.of(0).gain == doctest::Approx(0.4f));
    CHECK_FALSE(a.out[0].keep);
    CHECK(a.out[0].slots[0].mix == GunMix::Outside);
    // Flying again, from your cockpit: it's your own voice's again.
    a.bodies[0].damage.going_down = false;
    a.frame(52);
    CHECK(a.count(K::Stop, 0) == 1);

    // Far away: dulled by the air.
    CHECK(outside_guns_heard(3000.0f, HearMode::Arcade, true, open, p).muffle_hz ==
          doctest::Approx(air_muffle(3000.0f, p).hz));
    CHECK(outside_guns_heard(3000.0f, HearMode::Simulation, true,
                             cockpit_muffle(Cockpit::Closed, p), p)
              .muffle_hz < p.canopy_hz);
}

TEST_CASE("A voice playing follows its plane far off and back; Sound Mode sets it once, and starts "
          "nothing again") {
    Around a;
    a.add(PlaneId::Spitfire9, 0.0f);
    const int foe = a.add(PlaneId::Bf109E3, 1000.0f);
    std::uint32_t tick = 1;
    a.frame(tick);
    int starts = 0;
    for (int t = 0; t < 600; ++t) {
        a.bodies[static_cast<std::size_t>(foe)].x =
            1000.0f + 700.0f * std::sin(0.02f * static_cast<float>(t));
        a.fire(foe);
        a.frame(++tick);
        starts += a.count(K::Start);
        const VoiceParams& v = a.of(foe);
        CHECK(v.gain ==
              doctest::Approx(0.4f * distance_gain(a.bodies[static_cast<std::size_t>(foe)].x, a.p))
                  .epsilon(0.03));
    }
    CHECK(starts == 1);
    CHECK(a.heard[foe] == 600);
    a.mode = HearMode::Simulation;
    a.frame(tick);
    REQUIRE(a.out.size() == 1);
    CHECK(a.out[0].kind == K::Set);
    CHECK(a.frame(tick).empty());
}

TEST_CASE("Far guns keep their churn (decided 46): eight Brownings 2,000 u off fire on their own "
          "barrels, each shot when it would close by, not in one steady beat") {
    // Through the mixer as another plane's are, each shot one sample, the voice dry.
    const SoundParams p;
    const GunFit fit = gun_fit_of(plane_type(PlaneId::Hurricane1)); // 4 x 2, 2,300 a minute each
    REQUIRE(fit.count == 4);
    GunTables click;
    click.rpm = 1150;
    click.length = 1;
    click.variants = 1;
    click.samples.assign(kGunMixes, 20000);
    std::array<GunSlotPlay, kMaxGunSlots> slots = outside_slots(fit);
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    for (int s = 0; s < fit.count; ++s) {
        slots[static_cast<std::size_t>(s)].tables = &click;
        seeds[static_cast<std::size_t>(s)] = gun_seed(3, s);
    }
    GunSoundParams dry = outside_gun_params(p);
    dry.body = false;
    dry.drive_cdb = 0;
    dry.ceiling_cdb = 0;
    dry.attack_us = 0;
    const auto shots_from = [&](float distance_u) {
        Mixer m(8, 2);
        VoiceParams v = outside_guns_heard(distance_u, HearMode::Arcade, true, Muffle{}, p);
        v.muffle_hz = kOpenHz; // (the air's low-pass would smear a click)
        const VoiceId id = m.play_guns(slots, fit.count, seeds, dry, v);
        REQUIRE(m.gun_voice(id) != nullptr);
        std::vector<int> at;
        std::vector<std::int16_t> out(static_cast<std::size_t>(2 * kGunTickSamples));
        for (int tick = 0; tick < 240; ++tick) {
            const auto r =
                static_cast<int>(rounds_by_tick(2300, tick) - rounds_by_tick(2300, tick - 1));
            m.fire(id, {r, r, r, r});
            m.mix(out.data(), kGunTickSamples);
            for (int i = 0; i < kGunTickSamples; ++i) {
                if (out[static_cast<std::size_t>(2 * i)] != 0) {
                    at.push_back(tick * kGunTickSamples + i);
                }
            }
        }
        const GunVoiceStats st = m.gun_voice(id)->stats();
        CHECK(st.rounds == 4 * rounds_by_tick(2300, 239));
        CHECK(st.rounds - st.shots <= 8); // (the last still waiting for their barrels)
        return at;
    };
    const std::vector<int> close = shots_from(100.0f);
    const std::vector<int> far = shots_from(2000.0f);
    CHECK(close.size() > 450); // (616 rounds, some on the tick with another gun's)
    CHECK(far == close);
    CHECK(shots_from(5000.0f) == close);
    // And they churn: over the last 3 s they fall in every twelfth of the entries' beat (1,252
    // samples, 38 a second), where one stream an entry would keep to a few.
    std::set<int> twelfths;
    for (const int x : far) {
        if (x >= kSampleRate) {
            twelfths.insert(x % 1252 * 12 / 1252);
        }
    }
    CHECK(twelfths.size() == 12);
}

TEST_CASE("Guns dropped come back with their plane's next rounds once there's room, after every "
          "engine waiting, the nearest first, one a tick; never over and over") {
    Around a;
    a.add(PlaneId::Hurricane1, 0.0f);
    const int near = a.add(PlaneId::Bf109E3, 300.0f);
    const int mid = a.add(PlaneId::Bf109E3, 600.0f);
    std::uint32_t tick = 1;
    a.frame(tick);
    const auto fire_both = [&]() -> const std::vector<GunVoiceAction>& {
        a.fire(near);
        a.fire(mid);
        return a.frame(++tick);
    };
    fire_both();
    REQUIRE(a.playing() == 2);
    a.drop(near);
    a.drop(mid);
    // No room: silent, sent nothing, however long they fire.
    for (int t = 0; t < 400; ++t) {
        CHECK(fire_both().empty());
    }
    // Room, but an engine waits for it.
    a.room = 4;
    a.engines_waiting = true;
    CHECK(fire_both().empty());
    a.engines_waiting = false;
    // Room, and nothing fired: it waits for its next rounds.
    CHECK(a.frame(++tick).empty());
    // Then the nearest, with those rounds alone; the next a tick later.
    const int silent = a.heard[near];
    fire_both();
    CHECK(a.count(K::Start) == 1);
    CHECK(a.count(K::Start, near) == 1);
    CHECK(a.heard[near] == silent + 1);
    fire_both();
    CHECK(a.count(K::Start) == 1);
    CHECK(a.count(K::Start, mid) == 1);
    CHECK(a.playing() == 2);
    // Gone again at once: not within kBackAgainTicks of its coming back.
    a.drop(mid);
    const std::uint32_t from = tick;
    while (tick - from < kBackAgainTicks - 1) {
        fire_both();
        CHECK(a.count(K::Start) == 0);
    }
    fire_both();
    CHECK(a.count(K::Start, mid) == 1);
    // One that has stopped firing long enough is forgotten: its next burst starts like any other's,
    // the mixer's to refuse.
    a.drop(near);
    a.room = 0;
    for (int t = 0; t <= kGunStopTicks + 1; ++t) {
        a.fire(mid);
        a.frame(++tick);
    }
    fire_both();
    CHECK(a.count(K::Start, near) == 1);
    // A Start nothing came of: the next rounds try again.
    a.others.forget(a.voice_of(near));
    a.on[static_cast<std::size_t>(a.voice_of(near))] = 0;
    fire_both();
    CHECK(a.count(K::Start, near) == 1);
    a.others.dropped(0); // yours isn't here, nor any past the last
    a.others.dropped(kMaxOtherGuns + 1);
    a.others.forget(kMaxOtherGuns + 1);
}

TEST_CASE("With the effects full, planes firing are never started and dropped frame after frame") {
    // Room for four voices, eight planes weaving in and out as they fire all along.
    Around a;
    a.add(PlaneId::Hurricane1, 0.0f);
    for (int k = 1; k <= 8; ++k) {
        a.add(PlaneId::Bf109E3, 150.0f * static_cast<float>(k));
    }
    GunTables click;
    click.rpm = 1000;
    click.length = 1;
    click.variants = 1;
    click.samples.assign(kGunMixes, 1000);
    Mixer m(4, 1);
    std::array<VoiceId, kGunVoicesHeard> ids{};
    std::array<int, 9> starts{};
    std::vector<std::int16_t> out(800 * 2);
    int most = 0;
    for (int t = 1; t <= 1200; ++t) {
        for (std::size_t b = 1; b < a.bodies.size(); ++b) {
            const auto k = static_cast<float>(b);
            a.bodies[b].x = 150.0f * k + 140.0f * std::sin(static_cast<float>(t) * 0.02f * k);
            a.fire(static_cast<int>(b), t % 4 == 0 ? 1 : 0);
        }
        a.room = m.free_voices(Bus::Effects);
        std::vector<int> gone;
        for (const GunVoiceAction& x : a.frame(static_cast<std::uint32_t>(t))) {
            VoiceId& id = ids[static_cast<std::size_t>(x.voice)];
            if (x.kind == K::Start) {
                ++starts[static_cast<std::size_t>(x.body)];
                std::array<GunSlotPlay, kMaxGunSlots> slots = x.slots;
                for (int s = 0; s < x.fit.count; ++s) {
                    slots[static_cast<std::size_t>(s)].tables = &click;
                }
                id = m.play_guns(slots, x.fit.count, x.seeds, x.gun, x.params);
                if (!id.valid()) {
                    gone.push_back(x.body);
                }
                const VoiceId d = m.take_dropped();
                for (std::size_t v = 1; v < ids.size() && d.valid(); ++v) {
                    if (ids[v] == d) {
                        gone.push_back(a.on[v] - 1);
                    }
                }
            } else if (x.kind == K::Set) {
                m.set(id, x.params);
            } else if (x.kind == K::Fire) {
                m.fire(id, x.rounds);
            } else {
                m.stop(id);
            }
        }
        for (const int b : gone) {
            ids[static_cast<std::size_t>(a.voice_of(b))] = VoiceId{};
            a.drop(b);
        }
        m.mix(out.data(), 800);
        most = std::max(most, a.playing());
    }
    CHECK(most == 4);
    CHECK(a.playing() == 4);
    for (std::size_t b = 1; b < starts.size(); ++b) {
        CAPTURE(b);
        CHECK(starts[b] == 1); // firing throughout: once each, those with no voice left silent
    }
}
