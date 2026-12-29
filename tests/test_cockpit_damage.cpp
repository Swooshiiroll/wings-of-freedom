#include "core/cockpit_damage.hpp"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "core/dashboard_art.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

struct Plane {
    Rules rules;
    Body b = new_plane(rules, PlaneId::P12E, 1000.0f, 1000.0f, 0.0f);

    const DamageParams& d() const { return plane_of(rules, b).damage; }
    // Takes `share` of all its hit points off the fuselage and wings, evenly enough.
    void hurt(float share) {
        repair(b, d());
        const float whole = d().engine_hp + d().wing_hp * 2.0f + d().fuselage_hp + d().tail_hp +
                            d().wound_damage * static_cast<float>(d().pilot_wounds);
        float left = whole * share;
        for (float* part : {&b.damage.fuselage, &b.damage.left_wing, &b.damage.right_wing,
                            &b.damage.engine, &b.damage.tail}) {
            const float take = std::min(left, *part);
            *part -= take;
            left -= take;
        }
    }
};

[[nodiscard]] int gauge_marks(const CockpitDamage& c) {
    return static_cast<int>(std::count_if(c.marks().begin(), c.marks().end(),
                                          [](const CockpitMark& m) { return m.on_gauge; }));
}

[[nodiscard]] bool faulted(const PanelState& s, Gauge g) {
    const GaugeFault& f = s.fault[static_cast<std::size_t>(g)];
    return f.blank || f.jitter_deg != 0.0f;
}

} // namespace

TEST_CASE("Overall damage counts every part and the pilot's wounds") {
    Plane p;
    CHECK(damage_share(p.b, p.d()) == doctest::Approx(0.0f));
    p.hurt(0.25f);
    CHECK(damage_share(p.b, p.d()) == doctest::Approx(0.25f));
    repair(p.b, p.d());
    apply_hit(p.b, Part::Cockpit, p.d().wound_damage, p.d());
    CHECK(damage_share(p.b, p.d()) > 0.0f);
}

TEST_CASE("A mark for every step of damage, and a mended plane's are cleared") {
    Plane p;
    const CockpitParams params;
    CockpitDamage c(7);
    c.update(p.b, p.d(), params);
    CHECK(c.marks().empty());
    p.hurt(0.17f); // two steps of 8%
    c.update(p.b, p.d(), params);
    CHECK(c.marks().size() == 2);
    const std::vector<CockpitMark> first = c.marks();
    p.hurt(0.5f);
    c.update(p.b, p.d(), params);
    REQUIRE(c.marks().size() == 6);
    CHECK(c.marks()[0] == first[0]); // marks stay put
    CHECK(c.marks()[1] == first[1]);
    CockpitDamage again(7);
    again.update(p.b, p.d(), params);
    CHECK(again.marks() == c.marks()); // the same seed, the same marks
    repair(p.b, p.d());
    c.update(p.b, p.d(), params);
    CHECK(c.marks().empty());
}

TEST_CASE("Panel marks are holes until the damage is heavy, then torn patches") {
    Plane p;
    CockpitParams params;
    params.gauge_share = 0.0f;
    CockpitDamage c(3);
    p.hurt(0.72f);
    c.update(p.b, p.d(), params);
    REQUIRE(c.marks().size() == 9);
    std::set<std::pair<bool, int>> places;
    for (std::size_t i = 0; i < c.marks().size(); ++i) {
        const CockpitMark& m = c.marks()[i];
        CHECK_FALSE(m.on_gauge);
        CHECK(m.tear == (static_cast<float>(i + 1) * 0.08f >= 0.4f));
        places.insert({m.tear, m.spot});
    }
    CHECK(places.size() == c.marks().size()); // each somewhere new
}

TEST_CASE("A cracked gauge's faults rise with its cracks and with the plane's damage") {
    Plane p;
    CockpitParams params;
    params.gauge_share = 1.0f;
    params.mark_step = 0.3f;
    params.second_share = 0.9f; // out of reach for now: the cracks alone first
    params.third_share = 0.9f;
    CockpitDamage c(11);
    p.hurt(0.31f);
    c.update(p.b, p.d(), params);
    REQUIRE(c.marks().size() == 1);
    const Gauge struck = c.marks()[0].gauge;
    CHECK(c.fault_level(struck, params) == 1);
    int others = 0;
    for (int i = 0; i < kGauges; ++i) {
        const auto g = static_cast<Gauge>(i);
        others += g != struck ? c.fault_level(g, params) : 0;
    }
    CHECK(others == 0); // whole gauges never misbehave
    params.second_share = 0.2f;
    CHECK(c.fault_level(struck, params) == 2); // worse without another mark
    params.third_share = 0.25f;
    CHECK(c.fault_level(struck, params) == 3);
}

TEST_CASE("The setting: full, looks only or off; shot down the wreck always shows") {
    Plane p;
    CockpitParams params;
    p.hurt(0.7f);
    CockpitDamage c(5);
    c.update(p.b, p.d(), params);
    REQUIRE(gauge_marks(c) > 0);

    PanelState off;
    c.apply(off, params, CockpitMode::Off, false);
    CHECK(off.panel_marks.empty());
    CHECK(std::all_of(off.crack.begin(), off.crack.end(), [](std::uint8_t v) { return v == 0; }));

    PanelState looks;
    c.apply(looks, params, CockpitMode::LooksOnly, false);
    CHECK(looks.panel_marks.size() + static_cast<std::size_t>(gauge_marks(c)) == c.marks().size());
    CHECK(
        std::any_of(looks.crack.begin(), looks.crack.end(), [](std::uint8_t v) { return v > 0; }));

    // Full: over a few seconds each cracked gauge misbehaves, and no whole one does.
    std::array<bool, kGauges> bad{};
    for (std::uint32_t tick = 0; tick < 600; ++tick) {
        PanelState s;
        s.tick = tick;
        c.apply(s, params, CockpitMode::Full, false);
        PanelState quiet;
        quiet.tick = tick;
        c.apply(quiet, params, CockpitMode::LooksOnly, false);
        for (int i = 0; i < kGauges; ++i) {
            const auto g = static_cast<Gauge>(i);
            bad[static_cast<std::size_t>(i)] = bad[static_cast<std::size_t>(i)] || faulted(s, g);
            CHECK_FALSE(faulted(quiet, g));
        }
    }
    for (int i = 0; i < kGauges; ++i) {
        const auto g = static_cast<Gauge>(i);
        const bool cracked = c.fault_level(g, params) > 0;
        const bool digits = g == Gauge::Ammo || g == Gauge::Bombs;
        if (!cracked) {
            CHECK_FALSE(bad[static_cast<std::size_t>(i)]);
        } else if (!digits) {
            CHECK(bad[static_cast<std::size_t>(i)]);
        }
    }

    for (const CockpitMode mode : {CockpitMode::Full, CockpitMode::LooksOnly, CockpitMode::Off}) {
        PanelState dead;
        c.apply(dead, params, mode, true);
        CHECK(dead.wrecked);
        CHECK(dead.panel_marks.empty());
    }
}

TEST_CASE("The worst cracked gauge sticks at its old reading for spells") {
    Plane p;
    CockpitParams params;
    params.gauge_share = 1.0f;
    params.mark_step = 0.3f;
    params.second_share = 0.1f;
    params.third_share = 0.2f;
    p.hurt(0.31f);
    CockpitDamage c(11);
    c.update(p.b, p.d(), params);
    const Gauge struck = c.marks()[0].gauge;
    REQUIRE(c.fault_level(struck, params) == 3);
    // Every reading climbs with time; a stuck one lags behind.
    int stuck = 0;
    int live = 0;
    for (std::uint32_t tick = 0; tick < 6000; ++tick) {
        PanelState s;
        const auto now = static_cast<float>(tick);
        s.tick = tick;
        s.speed_mph = s.height_u = s.heading_deg = s.turn_deg_s = s.vz_u_s = s.pitch_deg = now;
        s.aim_turn_deg = s.throttle = s.fuel = s.run_s = now;
        s.engine_share = {now, now};
        s.revs = {now, now};
        s.bombs = static_cast<int>(tick);
        s.ammo[0].rounds = static_cast<int>(tick);
        const PanelState before = s;
        c.apply(s, params, CockpitMode::Full, false);
        const bool same = s.speed_mph == before.speed_mph && s.height_u == before.height_u &&
                          s.heading_deg == before.heading_deg &&
                          s.turn_deg_s == before.turn_deg_s && s.vz_u_s == before.vz_u_s &&
                          s.pitch_deg == before.pitch_deg &&
                          s.aim_turn_deg == before.aim_turn_deg && s.throttle == before.throttle &&
                          s.fuel == before.fuel && s.run_s == before.run_s &&
                          s.engine_share == before.engine_share && s.revs == before.revs &&
                          s.bombs == before.bombs && s.ammo[0].rounds == before.ammo[0].rounds;
        (same ? live : stuck) += 1;
    }
    CHECK(stuck > 600);
    CHECK(live > 2000);
}

TEST_CASE("Shot down: going down or dead any way but home") {
    Plane p;
    CHECK_FALSE(wrecked(p.b));
    p.b.damage.going_down = true;
    CHECK(wrecked(p.b));
    p.b.damage.going_down = false;
    for (const Outcome o :
         {Outcome::Crashed, Outcome::LeftArea, Outcome::ShotDown, Outcome::PilotKilled}) {
        p.b.outcome = o;
        CHECK(wrecked(p.b));
    }
    p.b.outcome = Outcome::ReturnedHome;
    p.b.damage.going_down = true;
    CHECK_FALSE(wrecked(p.b));
}

namespace {

std::filesystem::path assets() {
    return std::filesystem::path(WOF_ASSETS_DIR);
}

ArtLayout shipped_layout() {
    std::ifstream in(assets() / "dashboard" / "layout.txt");
    std::stringstream text;
    text << in.rdbuf();
    ArtLayout l;
    std::string errors;
    REQUIRE(parse_art_layout(text.str(), l, errors));
    return l;
}

Picture solid(int w, int h, Colour c) {
    return {w, h,
            std::vector<Colour>(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), c)};
}

int count(const Canvas& c, Colour colour, ArtRect in) {
    int n = 0;
    for (int y = in.y; y < in.y + in.h; ++y) {
        for (int x = in.x; x < in.x + in.w; ++x) {
            n += c.at(x, y) == colour ? 1 : 0;
        }
    }
    return n;
}

} // namespace

TEST_CASE("Every damage picture the game asks for is shipped") {
    const std::vector<std::string> names = damage_art_names();
    CHECK(names.size() == 37); // with the runway dial's small cracks, and the broken bar lamp
    for (const std::string& name : names) {
        CAPTURE(name);
        CHECK(std::filesystem::exists(assets() / "damage" / (name + ".png")));
    }
}

TEST_CASE("Marks are painted where they strike, never on the strip, diagram or lamps") {
    const ArtLayout layout = shipped_layout();
    const Colour crack = rgb(1, 250, 2);
    const Colour hole = rgb(250, 1, 2);
    ArtPictures art;
    art["crack_48_a"] = solid(48, 48, crack);
    // A hole as wide as the panel: whatever it may not cover stays clear of it.
    art["hole_a"] = solid(480, 80, hole);
    PanelState s;
    s.crack[static_cast<std::size_t>(Gauge::Altimeter)] = 1;
    s.panel_marks.push_back({240, 40, false, 0});
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, layout, art, s);
    CHECK(count(c, crack, *layout.find("altimeter_face")) == 48 * 48);
    CHECK(count(c, crack, *layout.find("airspeed_face")) == 0);
    CHECK(count(c, hole, *layout.find("message_background")) == 0);
    CHECK(count(c, hole, *layout.find("damage_background")) == 0);
    for (const char* lamp :
         {"lamp_stall_off", "lamp_engine_off", "lamp_blast_off", "lamp_down_label"}) {
        CAPTURE(lamp);
        CHECK(count(c, hole, *layout.find(lamp)) == 0);
    }
    CHECK(count(c, hole, *layout.find("clock_face")) > 0); // elsewhere it's there
}

TEST_CASE("Shot down, the lamps, gauges, diagram and strip are all smashed") {
    const ArtLayout layout = shipped_layout();
    const Colour lamp = rgb(1, 2, 250);
    const Colour crack = rgb(1, 250, 2);
    const Colour diagram = rgb(250, 250, 2);
    const Colour strip = rgb(2, 250, 250);
    ArtPictures art;
    art["lamp_broken_bar"] = solid(15, 6, lamp);
    art["crack_diagram"] = solid(76, 76, diagram);
    art["strip_crack"] = solid(52, 10, strip);
    for (const char* name : {"crack_48_a", "crack_48_b", "crack_48_c", "crack_48_d"}) {
        art[name] = solid(48, 48, crack);
    }
    PanelState s;
    s.wrecked = true;
    s.message = "TAIL CUT LOOSE";
    Canvas c(kPanelW, kPanelH);
    paint_panel(c, layout, art, s);
    CHECK(count(c, lamp, *layout.find("lamp_stall_off")) == 15 * 6);
    CHECK(count(c, lamp, *layout.find("lamp_down_off")) == 15 * 6);
    CHECK(count(c, crack, *layout.find("airspeed_face")) > 0);
    CHECK(count(c, crack, *layout.find("target_face")) > 0);
    CHECK(count(c, diagram, *layout.find("damage_background")) > 1000);
    const ArtRect at = *layout.find("message_background");
    CHECK(count(c, strip, at) > 0);
    CHECK(count(c, strip, {at.x + at.w / 2 - 80, at.y, 160, at.h}) == 0); // its words stay clear
}

TEST_CASE("Shot down, the message jitters sideways, doubles and flickers like a broken LCD") {
    const ArtLayout layout = shipped_layout();
    const ArtRect strip = *layout.find("message_background");
    const ArtPictures art;
    const auto painted = [&](bool wreck, std::string message, std::uint32_t shake) {
        PanelState s;
        s.wrecked = wreck;
        s.message = std::move(message);
        s.shake = shake;
        Canvas c(kPanelW, kPanelH);
        paint_panel(c, layout, art, s);
        return c;
    };
    const Colour ink = rgb(230, 226, 204); // a status message's colour
    const Canvas steady = painted(false, "TAIL CUT LOOSE", 0);
    const int letters = count(steady, ink, strip);
    REQUIRE(letters > 0);
    CHECK(painted(false, "TAIL CUT LOOSE", 77).pixels() == steady.pixels());

    int gone = 0;
    int doubled = 0;
    int readable = 0;
    std::set<int> lefts;
    std::set<int> rows;
    constexpr int kFrames = 600; // ten seconds
    for (int frame = 0; frame < kFrames; ++frame) {
        const auto shake = static_cast<std::uint32_t>(frame);
        const Canvas blank = painted(true, "", shake);
        const Canvas said = painted(true, "TAIL CUT LOOSE", shake);
        int lit = 0;
        int left = strip.x + strip.w;
        for (int y = 0; y < kPanelH; ++y) {
            for (int x = 0; x < kPanelW; ++x) {
                if (said.at(x, y) == blank.at(x, y)) {
                    continue;
                }
                ++lit;
                rows.insert(y);
                if (said.at(x, y) == ink) {
                    left = std::min(left, x);
                }
            }
        }
        const int full = count(said, ink, strip);
        gone += lit == 0 ? 1 : 0;
        doubled += lit > letters ? 1 : 0;
        readable += full == letters ? 1 : 0;
        if (full > 0) {
            lefts.insert(left);
        }
    }
    CHECK(gone > 0);               // it cuts out
    CHECK(gone < kFrames / 5);     // but not for long
    CHECK(doubled > kFrames / 2);  // copies beside the words
    CHECK(readable > kFrames / 2); // and the words themselves still read
    CHECK(lefts.size() >= 5);      // thrown from side to side
    CHECK(rows.size() <= 5);       // never up or down
    CHECK(*rows.begin() >= strip.y);
    CHECK(*rows.rbegin() < strip.y + strip.h);
}

TEST_CASE("The canopy is clear but for the cracks, and wholly clear in the holes, at any size") {
    const Colour magenta = rgb(255, 0, 255);
    const Colour rim = rgb(1, 250, 2);
    ArtPictures art;
    for (const char* name : {"canopy_big", "canopy_mid", "canopy_small"}) {
        Picture p = solid(21, 21, rim);
        for (int y = 7; y < 14; ++y) {
            for (int x = 7; x < 14; ++x) {
                p.pixels[static_cast<std::size_t>(y * 21 + x)] = magenta;
            }
        }
        art[name] = p;
    }
    for (const auto& [w, h] : {std::pair{480, 190}, std::pair{640, 320}, std::pair{300, 60}}) {
        Canvas c(w, h);
        c.clear(rgb(9, 9, 9));
        paint_canopy(c, art);
        CHECK(count(c, magenta, {0, 0, w, h}) == 0);
        CHECK(count(c, rim, {0, 0, w, h}) > 0);
        CHECK(count(c, 0u, {0, 0, w, h}) > w * h / 2); // see-through
        // The middle of the first strike (15%, 24%) is a hole, though long cracks start there.
        const int x = static_cast<int>(static_cast<float>(w) * 0.15f);
        const int y = static_cast<int>(static_cast<float>(h) * 0.24f);
        CHECK(c.at(x, y) == 0u);
    }
}

TEST_CASE("The damage diagram's glass cracks at a quarter of your hit points, and again at half") {
    const DamageParams d;
    const CockpitParams p;
    CockpitDamage cockpit(5);
    Body b;
    repair(b, d);
    const auto cracks = [&](CockpitMode mode) {
        PanelState s;
        cockpit.update(b, d, p);
        cockpit.apply(s, p, mode, false);
        return s.diagram_cracks;
    };
    CHECK(cracks(CockpitMode::Full) == 0);
    b.damage.fuselage = 0.0f; // 60 of 205: past a quarter
    CHECK(cracks(CockpitMode::Full) == 1);
    CHECK(cracks(CockpitMode::LooksOnly) == 1);
    CHECK(cracks(CockpitMode::Off) == 0);
    b.damage.left_wing = 0.0f;
    b.damage.right_wing = 0.0f;
    CHECK(cracks(CockpitMode::Full) == 2);
}

TEST_CASE("A stuck gauge holds still: the same reading, no jitter, no cutting out") {
    const DamageParams d;
    const CockpitParams p;
    int stuck_checked = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        CockpitDamage cockpit(seed);
        Body b;
        repair(b, d);
        b.damage.fuselage = 0.0f;
        b.damage.left_wing = 0.0f;
        b.damage.right_wing = 0.0f; // past the third level
        cockpit.update(b, d, p);
        float last_speed = -1.0f;
        for (std::uint32_t spell = 0; spell < 40; ++spell) {
            PanelState s;
            s.tick = spell * 180u + 1u;
            s.speed_mph = 100.0f + static_cast<float>(spell);
            s.wag_deg[static_cast<std::size_t>(Gauge::Airspeed)] = 5.0f;
            s.quiver_px[static_cast<std::size_t>(Gauge::Airspeed)] = 1.0f;
            cockpit.apply(s, p, CockpitMode::Full, false);
            const GaugeFault& f = s.fault[static_cast<std::size_t>(Gauge::Airspeed)];
            if (s.speed_mph == last_speed) {
                CHECK(f.jitter_deg == 0.0f);
                CHECK_FALSE(f.blank);
                // No wag either.
                CHECK(s.wag_deg[static_cast<std::size_t>(Gauge::Airspeed)] == 0.0f);
                CHECK(s.quiver_px[static_cast<std::size_t>(Gauge::Airspeed)] == 0.0f);
                ++stuck_checked;
            }
            last_speed = s.speed_mph;
        }
    }
    CHECK(stuck_checked > 0);
}

TEST_CASE("A cracked gauge cuts out from a quarter damage and sticks from half") {
    const CockpitParams p;
    CHECK(p.second_share == doctest::Approx(0.25f));
    CHECK(p.third_share == doctest::Approx(0.5f));
}

TEST_CASE("Physical dials never go black; the counters blink and the jet's screens cut out") {
    const DamageParams d;
    CockpitParams p;
    p.gauge_share = 1.0f; // every mark cracks a gauge, so most of them are cracked
    p.mark_step = 0.02f;
    Body b;
    repair(b, d);
    b.damage.fuselage = 0.0f;
    b.damage.left_wing = 0.0f;
    b.damage.right_wing = 0.0f; // past the worst level
    for (const PanelKind panel : {PanelKind::PreWar, PanelKind::Jet, PanelKind::Starling}) {
        CockpitDamage cockpit(3);
        cockpit.update(b, d, p, panel);
        std::array<bool, kGauges> blanked{};
        std::array<bool, kGauges> jittered{};
        for (std::uint32_t tick = 0; tick < 3000; ++tick) {
            PanelState s;
            s.panel = panel;
            s.tick = tick;
            cockpit.apply(s, p, CockpitMode::Full, false);
            for (std::size_t i = 0; i < blanked.size(); ++i) {
                blanked[i] = blanked[i] || s.fault[i].blank;
                jittered[i] = jittered[i] || s.fault[i].jitter_deg != 0.0f;
            }
        }
        for (int i = 0; i < kGauges; ++i) {
            const auto g = static_cast<Gauge>(i);
            const auto at = static_cast<std::size_t>(i);
            const bool counter = g == Gauge::Ammo || g == Gauge::Bombs;
            const bool cracked = cockpit.fault_level(g, p) > 0;
            CAPTURE(i);
            if (panel == PanelKind::PreWar) {
                CHECK(blanked[at] == (g == Gauge::Bombs && cracked)); // only the bomb lamps
                CHECK(jittered[at] == (cracked && !counter)); // a cracked dial still jitters
            } else {
                CHECK(blanked[at] == cracked); // every cracked glass screen cuts out
            }
        }
    }
}

namespace {

// The digits an ammunition counter's five drums show for so many rounds, from the left.
using Drums = std::array<int, 5>;
[[nodiscard]] Drums digits_of(int rounds) {
    return {rounds / 10000 % 10, rounds / 1000 % 10, rounds / 100 % 10, rounds / 10 % 10,
            rounds % 10};
}

[[nodiscard]] PanelState counter(std::uint32_t tick, int rounds) {
    PanelState s;
    s.tick = tick;
    s.ammo[0] = AmmoCounter{".30", rounds};
    s.ammo_count = 1;
    return s;
}

// Cockpits whose ammunition counter is cracked to `level`, one a seed, so each picks its frozen
// drums in an order of its own.
[[nodiscard]] std::vector<CockpitDamage> cracked(const Body& b, const DamageParams& d,
                                                 const CockpitParams& p, int level) {
    std::vector<CockpitDamage> found;
    for (std::uint64_t seed = 1; seed <= 600; ++seed) {
        CockpitDamage c(seed);
        c.update(b, d, p);
        if (c.fault_level(Gauge::Ammo, p) == level) {
            found.push_back(c);
        }
    }
    return found;
}

} // namespace

TEST_CASE("A cracked ammunition counter freezes a drum on the digit it showed, for good") {
    CockpitParams p;
    p.gauge_share = 1.0f;
    p.mark_step = 0.3f; // one mark from a little damage
    p.second_share = 0.9f;
    p.third_share = 0.9f; // out of reach: the one crack alone is the first level
    Plane plane;
    plane.hurt(0.31f);
    CockpitDamage cockpit(1);
    for (std::uint64_t seed = 1; seed <= 200 && cockpit.fault_level(Gauge::Ammo, p) == 0; ++seed) {
        cockpit = CockpitDamage(seed);
        cockpit.update(plane.b, plane.d(), p);
    }
    REQUIRE(cockpit.fault_level(Gauge::Ammo, p) == 1);

    // The first time it's cracked it reads 12,345: that is what a drum freezes on.
    PanelState first = counter(0, 12345);
    cockpit.apply(first, p, CockpitMode::Full, false);
    CHECK(first.ammo[0].rounds == 12345); // nothing changes at the moment of the crack
    // Later it reads 87,654, every digit different: one drum has stuck, the rest follow.
    for (std::uint32_t tick = 1; tick < 2000; tick += 37) {
        PanelState s = counter(tick, 87654);
        cockpit.apply(s, p, CockpitMode::Full, false);
        const Drums shown = digits_of(s.ammo[0].rounds);
        const Drums old = digits_of(12345);
        const Drums live = digits_of(87654);
        int stuck = 0;
        for (std::size_t drum = 0; drum < shown.size(); ++drum) {
            stuck += shown[drum] == old[drum] ? 1 : 0;
            CHECK((shown[drum] == old[drum] || shown[drum] == live[drum]));
        }
        CHECK(stuck == 1); // exactly one at the first level, and always the same one
    }

    // Mended, every drum turns again.
    Plane whole;
    cockpit.update(whole.b, whole.d(), p);
    PanelState mended = counter(5000, 87654);
    cockpit.apply(mended, p, CockpitMode::Full, false);
    CHECK(mended.ammo[0].rounds == 87654);
}

TEST_CASE("The worse the crack, the more drums freeze, but never all five") {
    const DamageParams d;
    CockpitParams p;
    p.gauge_share = 1.0f;
    p.mark_step = 0.02f;
    Body b;
    repair(b, d);
    b.damage.fuselage = 0.0f;
    b.damage.left_wing = 0.0f;
    b.damage.right_wing = 0.0f; // past the worst level
    CockpitDamage cockpit(1);
    for (std::uint64_t seed = 1; seed <= 60 && cockpit.fault_level(Gauge::Ammo, p) < 3; ++seed) {
        cockpit = CockpitDamage(seed);
        cockpit.update(b, d, p);
    }
    REQUIRE(cockpit.fault_level(Gauge::Ammo, p) == 3);
    PanelState first = counter(0, 12345);
    cockpit.apply(first, p, CockpitMode::Full, false);
    std::set<Drums> seen;
    for (std::uint32_t tick = 1; tick < 3000; tick += 11) {
        PanelState s = counter(tick, 87654); // held spells show the old reading: still frozen
        cockpit.apply(s, p, CockpitMode::Full, false);
        const Drums shown = digits_of(s.ammo[0].rounds);
        int stuck = 0;
        for (std::size_t drum = 0; drum < shown.size(); ++drum) {
            stuck += shown[drum] == digits_of(12345)[drum] ? 1 : 0;
        }
        seen.insert(shown);
        CHECK(stuck == 3); // three frozen, two still turning (87,654's digits, or held old ones)
    }
    CHECK_FALSE(seen.empty());
    // Different runs freeze different drums, any of the five, the ten thousands too while the
    // count is 10,000 or more.
    std::set<int> frozen_sets;
    int ever = 0;
    for (std::uint64_t seed = 1; seed <= 30; ++seed) {
        CockpitDamage other(seed);
        other.update(b, d, p);
        if (other.fault_level(Gauge::Ammo, p) < 3) {
            continue;
        }
        PanelState a = counter(0, 12345);
        other.apply(a, p, CockpitMode::Full, false);
        PanelState c = counter(1, 87654);
        other.apply(c, p, CockpitMode::Full, false);
        int mask = 0;
        for (std::size_t drum = 0; drum < 5; ++drum) {
            mask |= digits_of(c.ammo[0].rounds)[drum] == digits_of(12345)[drum] ? 1 << drum : 0;
        }
        frozen_sets.insert(mask);
        ever |= mask;
    }
    CHECK(frozen_sets.size() >= 2);
    CHECK(ever == 0b11111);
}

TEST_CASE("A crack only freezes drums showing a digit, so every crack sticks a number you see") {
    // The first level: one drum. Under 10,000 rounds the ten thousands shows a leading zero, so
    // it is never the one; the drum that sticks always shows.
    CockpitParams one;
    one.gauge_share = 1.0f;
    one.mark_step = 0.3f;
    one.second_share = 0.9f;
    one.third_share = 0.9f;
    Plane plane;
    plane.hurt(0.31f);
    std::vector<CockpitDamage> ones = cracked(plane.b, plane.d(), one, 1);
    REQUIRE(ones.size() >= 20);
    std::set<std::size_t> picked;
    for (CockpitDamage& c : ones) {
        CockpitDamage at_zero = c;
        PanelState first = counter(0, 1234);
        c.apply(first, one, CockpitMode::Full, false);
        PanelState later = counter(1, 8765); // every digit different from 1,234's
        c.apply(later, one, CockpitMode::Full, false);
        const Drums shown = digits_of(later.ammo[0].rounds);
        int stuck = 0;
        for (std::size_t drum = 1; drum < shown.size(); ++drum) {
            if (shown[drum] == digits_of(1234)[drum]) {
                ++stuck;
                picked.insert(drum);
            } else {
                CHECK(shown[drum] == digits_of(8765)[drum]);
            }
        }
        CHECK(stuck == 1); // a digit you can see has stuck, every time
        // The leading drum turns on: past 10,000 it shows its digit.
        PanelState more = counter(2, 98765);
        c.apply(more, one, CockpitMode::Full, false);
        CHECK(digits_of(more.ammo[0].rounds)[0] == 9);

        // A count of 0 shows one digit, and that is the drum that sticks.
        PanelState empty = counter(0, 0);
        at_zero.apply(empty, one, CockpitMode::Full, false);
        PanelState refilled = counter(1, 98761);
        at_zero.apply(refilled, one, CockpitMode::Full, false);
        CHECK(refilled.ammo[0].rounds == 98760);
    }
    CHECK(picked.size() == 4u); // any of the four drums showing a digit

    // The worst level wants three: three of a four-digit count's drums, never its leading zero,
    // and a two-digit count freezes both its drums, all it has, the leading zeros never.
    const DamageParams d;
    CockpitParams worst;
    worst.gauge_share = 1.0f;
    worst.mark_step = 0.02f;
    Body b;
    repair(b, d);
    b.damage.fuselage = 0.0f;
    b.damage.left_wing = 0.0f;
    b.damage.right_wing = 0.0f;
    std::vector<CockpitDamage> threes = cracked(b, d, worst, 3);
    REQUIRE(threes.size() >= 10);
    for (CockpitDamage& c : threes) {
        CockpitDamage two_digits = c;
        PanelState first = counter(0, 1234);
        c.apply(first, worst, CockpitMode::Full, false);
        PanelState later = counter(1, 98765);
        c.apply(later, worst, CockpitMode::Full, false);
        const Drums shown = digits_of(later.ammo[0].rounds);
        CHECK(shown[0] == 9);
        int stuck = 0;
        for (std::size_t drum = 1; drum < shown.size(); ++drum) {
            stuck += shown[drum] == digits_of(1234)[drum] ? 1 : 0;
        }
        CHECK(stuck == 3);

        PanelState fifty = counter(0, 50);
        two_digits.apply(fifty, worst, CockpitMode::Full, false);
        PanelState refilled = counter(1, 98761);
        two_digits.apply(refilled, worst, CockpitMode::Full, false);
        CHECK(refilled.ammo[0].rounds == 98750);
    }
}

TEST_CASE("Each time the counter cracks, which drum freezes is picked afresh") {
    CockpitParams p;
    p.gauge_share = 1.0f;
    p.mark_step = 0.3f; // one mark from a little damage
    p.second_share = 0.9f;
    p.third_share = 0.9f; // out of reach: one drum each time
    Plane hurt;
    hurt.hurt(0.31f);
    const Plane whole;
    CockpitDamage cockpit(7);
    std::set<int> masks;
    int cracks = 0;
    for (std::uint32_t round = 0; round < 600 && cracks < 30; ++round) {
        cockpit.update(hurt.b, hurt.d(), p);
        if (cockpit.fault_level(Gauge::Ammo, p) > 0) {
            PanelState first = counter(round * 10, 1234);
            cockpit.apply(first, p, CockpitMode::Full, false);
            PanelState later = counter(round * 10 + 1, 8765);
            cockpit.apply(later, p, CockpitMode::Full, false);
            int mask = 0;
            for (std::size_t drum = 0; drum < 4; ++drum) {
                mask |=
                    digits_of(later.ammo[0].rounds)[drum] == digits_of(1234)[drum] ? 1 << drum : 0;
            }
            masks.insert(mask);
            ++cracks;
        }
        // Repaired: the marks go, every drum turns again, and the next crack starts afresh.
        cockpit.update(whole.b, whole.d(), p);
        PanelState ok = counter(round * 10 + 2, 8765);
        cockpit.apply(ok, p, CockpitMode::Full, false);
        CHECK(ok.ammo[0].rounds == 8765);
    }
    REQUIRE(cracks >= 20);
    CHECK(masks.size() >= 3); // it isn't always the same number that breaks
}
