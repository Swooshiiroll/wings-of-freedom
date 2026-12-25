#include "core/balance.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/damage.hpp"
#include "core/engine_listen.hpp"
#include "core/engine_model.hpp"
#include "core/engine_spec.hpp"
#include "core/glide_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_spec.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/hurt_flight.hpp"
#include "core/iso.hpp"
#include "core/loudness.hpp"
#include "core/mixer.hpp"
#include "core/sound_recipe.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

namespace {

std::optional<std::string> asset(const std::string& name) {
    std::ifstream in(std::filesystem::path(WOF_ASSETS_DIR) / "sound" / name, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// The game's own engines: every one on its recipe; or, `on_the_model`, those with a spec kept in
// tests/engines/ on the engine model, as a custom spec's would be.
struct Engines {
    std::array<Recipe, kEngineFamilies> kept{};
    std::array<std::optional<EngineSpec>, kEngineFamilies> specs{};
    EngineRecipes recipes;

    explicit Engines(bool on_the_model) {
        const EngineSpecSource source = [](std::string_view f) -> std::optional<std::string> {
            std::ifstream in(std::filesystem::path(WOF_ENGINE_SPECS_DIR) /
                                 (std::string(f) + ".txt"),
                             std::ios::binary);
            if (!in) {
                return std::nullopt;
            }
            return std::string(std::istreambuf_iterator<char>(in), {});
        };
        for (int f = 0; f < kEngineFamilies; ++f) {
            const auto i = static_cast<std::size_t>(f);
            const auto family = static_cast<EngineFamily>(f);
            if (const auto text = asset(family_recipe(family) + ".txt")) {
                RecipeParse parse = parse_recipe(*text);
                REQUIRE(parse.ok());
                kept[i] = std::move(parse.recipe);
                recipes.recipe[i] = &kept[i];
            }
            if (const auto text = on_the_model ? source(family_id(family)) : std::nullopt) {
                const EngineSpecParse parse = parse_engine_spec(*text, source);
                REQUIRE(parse.ok());
                specs[i] = parse.spec;
                recipes.model[i] = true;
                recipes.idle_rpm[i] = parse.spec.idle_rpm;
            }
        }
    }
    Engines(const Engines&) = delete;
    Engines& operator=(const Engines&) = delete;
};
const Engines& engines() {
    static const Engines all(false);
    return all;
}
const Engines& modelled() {
    static const Engines all(true);
    return all;
}

Body flying(const Rules& rules, PlaneId plane, float x, float y, float throttle = 1.0f) {
    Body b;
    b.type = static_cast<std::uint8_t>(plane);
    b.x = x;
    b.y = y;
    b.z = 100.0f;
    b.throttle = throttle;
    repair(b, plane_of(rules, b).damage);
    b.speed_u_s = plane_of(rules, b).flight.max_level_u_s;
    return b;
}

// Planes heard by the engines' planner, and played by the mixer if asked to.
struct Sky {
    Rules rules;
    std::vector<Body> bodies;
    SoundParams p;
    HearMode mode = HearMode::Arcade;
    int you = 0;
    int eye = 0;
    std::uint32_t tick = 0;
    std::uint32_t own = 0; // your own ticks ahead, in a `joined` game
    bool joined = false;
    int room = 40;
    int started = 0; // voices started and stopped so far
    int stopped = 0;
    const Engines& all;
    EngineListen listen;
    Mixer mixer{48, 8};
    std::array<VoiceId, kEngineSlots> voice{};
    std::array<VoiceParams, kEngineSlots> heard{};
    std::array<int, kEngineSlots> body{};
    std::vector<std::int16_t> out;

    // (as the game plays them, or with the kept specs' on the engine model: modelled())
    explicit Sky(const Engines& e = engines()) : all(e) { body.fill(-1); }
    void frame(bool plays = false) {
        ++tick;
        const Body& e = bodies[static_cast<std::size_t>(eye)];
        Listener l;
        l.you = you;
        l.eye = eye;
        l.xf = make_view(to_screen(e.x, e.y, e.z), e.z, 600.0f, 0.25f, 640, 360);
        l.view_w = 640.0f;
        l.mode = mode;
        std::vector<EngineAction> actions;
        listen.plan(bodies, rules, l, all.recipes, p, actions,
                    joined ? RevsClocks::client(tick + own, tick) : RevsClocks::world(tick),
                    RevsParams{}, room);
        for (const EngineAction& a : actions) {
            const auto s = static_cast<std::size_t>(a.slot);
            started += a.kind == EngineAction::Kind::Start ? 1 : 0;
            stopped += a.kind == EngineAction::Kind::Stop ? 1 : 0;
            if (a.kind == EngineAction::Kind::Stop) {
                body[s] = -1;
                mixer.stop(voice[s]);
                continue;
            }
            heard[s] = a.params;
            body[s] = a.body;
            if (a.kind == EngineAction::Kind::Set) {
                mixer.set(voice[s], a.params);
            } else if (plays) {
                PlayOptions how;
                how.seed = a.seed;
                const auto f = static_cast<std::size_t>(a.family);
                voice[s] = a.model ? mixer.play_engine(build_engine(*all.specs[f], a.row), a.row,
                                                       a.engines, a.seeds, a.params, how)
                                   : mixer.play_continuous(*all.recipes.recipe[f], a.params, how);
            }
        }
        if (plays) {
            const std::size_t at = out.size();
            out.resize(at + 1600);
            mixer.play_out(out.data() + at, 800);
        }
    }
    [[nodiscard]] int slot_of(int b) const {
        const auto it = std::find(body.begin(), body.end(), b);
        REQUIRE(it != body.end());
        return static_cast<int>(it - body.begin());
    }
    // As loud as it's heard, but for its distance and pan, over its own balance: dB.
    [[nodiscard]] float level_of(int b) const {
        const VoiceParams& v = of(b);
        const Body& at = bodies[static_cast<std::size_t>(b)];
        const EngineSound e = body_engine(at, rules);
        const auto air = static_cast<float>(airspeed_m_s(at.speed_u_s, rules.scale));
        const float mine = all.recipes.on_model(e) ? model_balance(e, 1.0f, 1.0f, air, air).trim
                                                   : recipe_balance(e, 1.0f).trim;
        return 20.0f * std::log10(v.trim / mine);
    }
    [[nodiscard]] const VoiceParams& of(int b) const {
        const auto it = std::find(body.begin(), body.end(), b);
        REQUIRE(it != body.end());
        return heard[static_cast<std::size_t>(it - body.begin())];
    }
    // How loud they are over one right beside you in the open, as loud as your own at full throttle
    // in ARCADE, from the voices' own numbers: each a whole engine at full throttle, so its gain
    // and trim over its own balance.
    [[nodiscard]] double others_power() const {
        double sum = 0.0;
        for (std::size_t s = 0; s < body.size(); ++s) {
            if (body[s] > 0) {
                const Body& b = bodies[static_cast<std::size_t>(body[s])];
                const EngineSound e = body_engine(b, rules);
                const bool model = all.recipes.on_model(e);
                const auto air = static_cast<float>(airspeed_m_s(b.speed_u_s, rules.scale));
                const float mine = model ? model_balance(e, 1.0f, 1.0f, air, air).trim
                                         : recipe_balance(e, 1.0f).trim;
                const double g = static_cast<double>(heard[s].gain) * heard[s].trim / mine /
                                 outside_engine_gain(p);
                sum += g * g;
            }
        }
        return sum;
    }
};

double db(double power) {
    return 10.0 * std::log10(power);
}

constexpr std::array<PlaneId, 8> kPlanes{PlaneId::Bf109E3, PlaneId::P40E,         PlaneId::Fw190A8,
                                         PlaneId::A6M2,    PlaneId::Beaufighter1, PlaneId::P51B,
                                         PlaneId::Bf110C,  PlaneId::P26A};

} // namespace

TEST_CASE("The loudness meter is BS.1770's: a full-scale 997 Hz tone on one side is -3.0 LUFS, the "
          "low end counts for less and the top for more") {
    const auto tone = [](double hz, double gain) {
        std::vector<std::int16_t> s(48'000);
        for (std::size_t i = 0; i < s.size(); ++i) {
            s[i] = static_cast<std::int16_t>(
                std::lround(32767.0 * gain *
                            std::sin(6.283185307 * hz * static_cast<double>(i) / kSampleRate)));
        }
        return s;
    };
    CHECK(loudness_lufs(tone(997.0, 1.0)) == doctest::Approx(-3.01).epsilon(0.01));
    CHECK(loudness_lufs(tone(997.0, 0.1)) == doctest::Approx(-23.01).epsilon(0.002));
    CHECK(loudness_lufs(tone(40.0, 1.0)) < -5.5);
    CHECK(loudness_lufs(tone(6'000.0, 1.0)) > 0.0);
    CHECK(loudness_lufs(std::vector<std::int16_t>(48'000)) == kSilentLufs);
    CHECK(loudness_lufs({}) == kSilentLufs);
    // Both sides alike are 3 dB over one.
    const std::vector<std::int16_t> one = tone(997.0, 0.5);
    std::vector<std::int16_t> both;
    for (const std::int16_t x : one) {
        both.insert(both.end(), {x, x});
    }
    CHECK(loudness_stereo_lufs(both) == doctest::Approx(loudness_lufs(one) + 3.01).epsilon(0.002));
    // A burst is as loud as its shots, however much silence is between them.
    std::vector<std::int16_t> shots(96'000);
    std::copy(one.begin(), one.begin() + 9'600, shots.begin() + 4'800);
    std::copy(one.begin(), one.begin() + 9'600, shots.begin() + 52'800);
    CHECK(shots_lufs(shots) == doctest::Approx(loudness_lufs(one)).epsilon(0.03));
    CHECK(loudness_lufs(shots) < loudness_lufs(one) - 5.0);
}

TEST_CASE(
    "Every plane's own engine, at every engine step, is as loud at full throttle as the engine "
    "model's Merlin was, in both Sound Modes, on its recipe or with a custom spec on the model; "
    "and "
    "the recipes fall with the throttle as the model does") {
    // Over one long take: a twin's two beat slowly, so a short one could catch the same part of it.
    const auto loud = [](const Engines& on, PlaneId plane, int step, float throttle, HearMode mode,
                         int seconds) {
        Sky sky(on);
        sky.mode = mode;
        sky.rules.add_fit(Fit{plane, outfit_with(FitPart::Engine, step)});
        sky.bodies = {flying(sky.rules, plane, 0.0f, 0.0f, throttle)};
        sky.bodies[0].fit = 0;
        const PlaneRules& flown = plane_of(sky.rules, sky.bodies[0]);
        sky.bodies[0].speed_u_s = flown.flight.max_level_u_s;
        if (throttle < 1.0f) { // (level: any faster with its throttle shut, one that pops would)
            sky.bodies[0].speed_u_s = level_speed_u_s(flown.aero, flown.flight, throttle);
        }
        for (int t = 0; t < (seconds + 1) * kTicksPerSecond; ++t) {
            sky.frame(true);
        }
        return loudness_stereo_lufs(std::span(sky.out).subspan(2 * 48'000));
    };
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        const int seconds = mode == HearMode::Arcade ? 9 : 5;
        const double merlin = loud(modelled(), PlaneId::Hurricane1, 0, 1.0f, mode, 9);
        std::vector<std::pair<EngineSound, PlaneId>> done;
        for (const EngineEntry& e : engine_entries()) {
            const EngineSound sound = engine_sound(e.plane, outfit_with(FitPart::Engine, e.step));
            const std::pair<EngineSound, PlaneId> it{sound, e.plane};
            if (std::find(done.begin(), done.end(), it) != done.end()) {
                continue;
            }
            done.push_back(it);
            CAPTURE(plane_type(e.plane).id);
            CAPTURE(e.step);
            // (the samples are integers, so these are the same on every compiler)
            const double full = loud(engines(), e.plane, e.step, 1.0f, mode, seconds);
            CHECK_FALSE(engines().recipes.on_model(sound)); // (its recipe, whichever it is)
            CHECK(std::abs(full - merlin) <= 0.5);
            if (mode == HearMode::Arcade) {
                CHECK(loud(engines(), e.plane, e.step, 0.5f, mode, 2) - full ==
                      doctest::Approx(-7.0).epsilon(0.2));
                CHECK(loud(engines(), e.plane, e.step, 0.0f, mode, 2) - full ==
                      doctest::Approx(-26.0).epsilon(0.08));
            }
            if (modelled().recipes.on_model(sound)) {
                CHECK(std::abs(loud(modelled(), e.plane, e.step, 1.0f, mode, seconds) - merlin) <=
                      0.5);
            }
        }
    }
}

TEST_CASE("No whole engine is cut flat inside, however it dives (#454); its room is only near the "
          "dive limit, and its trim gives it back") {
    for (const EngineEntry& e : engine_entries()) {
        const EngineSound sound = engine_sound(e.plane, outfit_with(FitPart::Engine, e.step));
        if (!modelled().recipes.on_model(sound)) {
            continue;
        }
        CAPTURE(plane_type(e.plane).id);
        CAPTURE(e.step);
        Sky sky(modelled());
        sky.mode = HearMode::Simulation;
        sky.rules.add_fit(Fit{e.plane, outfit_with(FitPart::Engine, e.step)});
        sky.bodies = {flying(sky.rules, e.plane, 0.0f, 0.0f)};
        sky.bodies[0].fit = 0;
        const FlightParams& f = plane_of(sky.rules, sky.bodies[0]).flight;
        for (int t = 0; t < 60; ++t) {
            sky.frame(true);
            CHECK(sky.of(0).model[0].level == kUnity); // level flight: untouched
        }
        float before = sky.of(0).trim;
        for (int t = 0; t <= 60; ++t) {
            sky.bodies[0].speed_u_s = f.max_level_u_s + static_cast<float>(t) / 60.0f *
                                                            (f.dive_limit_u_s - f.max_level_u_s);
            sky.frame(true);
            // Its loudness follows its level and its trim together: nothing jumps.
            const VoiceParams& v = sky.of(0);
            const float now =
                v.trim * static_cast<float>(v.model[0].level) / static_cast<float>(kUnity);
            CHECK(now == doctest::Approx(before).epsilon(0.04));
            before = now;
            CHECK(v.gain == 1.0f); // what the voices are ranked by
        }
        for (int t = 0; t < 40; ++t) {
            sky.frame(true);
        }
        CHECK(sky.mixer.engines_cut() == 0);
    }
    CHECK(dive_room(1.05f) == 1.0f);
    CHECK(dive_room(1.3f) == dive_room(1.2125f));
    CHECK(dive_room(1.2125f) == doctest::Approx(gain_of_db(3.6f)));
}

TEST_CASE(
    "The ceiling: up to one plane's worth nothing is touched; past it the whole never passes the "
    "ceiling, the nearest gives up the least, and nobody is ever turned up") {
    std::uint32_t x = 5;
    const auto random = [&x] {
        x = x * 1'664'525u + 1'013'904'223u;
        return static_cast<float>(x >> 16u) / 65536.0f;
    };
    for (int n = 1; n <= 16; ++n) {
        for (int round = 0; round < 40; ++round) {
            CAPTURE(n);
            CAPTURE(round);
            std::vector<CrowdOne> crowd(static_cast<std::size_t>(n));
            float before = 0.0f;
            for (CrowdOne& c : crowd) {
                c.power = round == 0 ? 1.0f : random() * random();
                before += c.power;
            }
            for (const float over : {0.0f, 3.0f, 6.0f}) {
                crowd_ceiling(crowd, over);
                float after = 0.0f;
                for (const CrowdOne& c : crowd) {
                    CHECK(c.gain <= 1.0f);
                    CHECK(c.gain >= 0.0f);
                    after += c.power * c.gain * c.gain;
                    for (const CrowdOne& d : crowd) {
                        CHECK((c.power <= d.power || c.gain >= d.gain));
                    }
                }
                CHECK(after <= std::pow(10.0f, 0.1f * over) + 0.001f);
                CHECK(after <= before + 0.001f);
                if (before <= 1.0f) {
                    CHECK(after == doctest::Approx(before));
                }
            }
        }
    }
    // Two changing places: each is turned down by its own loudness alone, so nothing jumps.
    std::vector<CrowdOne> two(3);
    two[2].power = 0.6f;
    float last = -1.0f;
    for (int k = 0; k <= 100; ++k) {
        two[0].power = 0.8f + 0.002f * static_cast<float>(k);
        two[1].power = 1.0f - 0.002f * static_cast<float>(k);
        crowd_ceiling(two, 3.0f);
        CHECK((last < 0.0f || std::abs(two[0].gain - last) < 0.005f));
        last = two[0].gain;
        if (k == 50) {
            CHECK(two[0].gain == doctest::Approx(two[1].gain));
        }
    }
    // One that stands out (falling, dying) keeps it all, and the rest make room.
    std::vector<CrowdOne> with(5);
    for (CrowdOne& c : with) {
        c.power = 0.7f;
    }
    crowd_ceiling(with, 3.0f);
    const float alike = with[1].gain;
    with[0].stands_out = true;
    crowd_ceiling(with, 3.0f);
    CHECK(with[0].gain == 1.0f);
    CHECK(with[1].gain < alike);
    CHECK(with[1].gain > 0.1f);
    // One pausing between bursts isn't counted, and waits at the level its next burst needs; one
    // that isn't in the crowd is left alone.
    std::vector<CrowdOne> pausing(4);
    for (CrowdOne& c : pausing) {
        c.power = 0.9f;
    }
    pausing[2].silent = true;
    pausing[3].power = 0.0f;
    crowd_ceiling(pausing, 3.0f);
    const float waits = pausing[2].gain;
    CHECK(waits < pausing[0].gain);
    CHECK(pausing[3].gain == 1.0f);
    const float three = pausing[0].gain;
    pausing[2].silent = false;
    crowd_ceiling(pausing, 3.0f);
    CHECK(pausing[0].gain < three);
    CHECK(pausing[2].gain == doctest::Approx(waits));
    // ... and at what it needs once it's among them, not at what they need without it: alone
    // beside one, the two are over the ceiling's knee together.
    std::vector<CrowdOne> pair(2);
    pair[0].power = 1.0f;
    pair[1].power = 1.0f;
    pair[1].silent = true;
    crowd_ceiling(pair, 3.0f);
    CHECK(pair[0].gain == 1.0f);
    const float needs = pair[1].gain;
    pair[1].silent = false;
    crowd_ceiling(pair, 3.0f);
    CHECK(needs == doctest::Approx(pair[1].gain));
    CHECK(needs < 0.9f);
    std::vector<CrowdOne> none;
    crowd_ceiling(none, 3.0f);
    CHECK(glide_db(-6.0f, 0.0f, 0) == -6.0f);
    CHECK(glide_db(-6.0f, 0.0f, 15) == doctest::Approx(-6.0f * std::exp(-1.0f)));
}

TEST_CASE(
    "In flight: 1 to 16 planes round you stay under the ceiling in both Sound Modes, one beside "
    "you is as loud as your own engine at most, and none jumps as they join and leave") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        const double through =
            mode == HearMode::Simulation ? 0.49 : 1.0; // (an open cockpit's loss)
        for (const float away : {1.0f, 120.0f, 400.0f}) {
            for (int n = 1; n <= 16; ++n) {
                CAPTURE(away);
                CAPTURE(n);
                Sky sky;
                sky.mode = mode;
                sky.bodies = {flying(sky.rules, PlaneId::Gladiator1, 0.0f, 0.0f)};
                for (int k = 0; k < n; ++k) {
                    const float a = 6.2832f * static_cast<float>(k) / static_cast<float>(n);
                    sky.bodies.push_back(flying(sky.rules, kPlanes[static_cast<std::size_t>(k) % 8],
                                                away * std::sin(a), away * std::cos(a)));
                }
                sky.p.engine_voices = 16;
                sky.frame();
                const double all = sky.others_power() / through;
                CHECK(all < std::pow(10.0, 0.3) + 0.01);
                if (n == 1) {
                    CHECK(all < 1.01);
                }
            }
        }
    }
    // A fight coming and going: eight planes in and out, one shot down, one crashing at once.
    Sky sky;
    sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    for (const PlaneId plane : kPlanes) {
        sky.bodies.push_back(flying(sky.rules, plane, 0.0f, 5'500.0f));
    }
    std::array<float, 9> last{};
    for (int t = 0; t < 1'200; ++t) {
        for (std::size_t k = 1; k <= 8; ++k) {
            const float turn = static_cast<float>(t) / 120.0f - 0.6f * static_cast<float>(k);
            sky.bodies[k].x = 60.0f * static_cast<float>(k);
            sky.bodies[k].y = std::min(5'500.0f, 30.0f + 90.0f * turn * turn);
        }
        if (t == 500) {
            sky.bodies[3].outcome = Outcome::Crashed;
        } else if (t == 600) {
            sky.bodies[4].engine_on = false;
            sky.bodies[4].damage.going_down = true;
            sky.bodies[4].damage.fall = Fall::Pilot;
            sky.bodies[4].damage.dive_deg = -40.0f;
        }
        sky.frame();
        for (std::size_t s = 0; s < sky.body.size(); ++s) {
            const int b = sky.body[s];
            if (b <= 0) {
                continue;
            }
            float& was = last[static_cast<std::size_t>(b)];
            const VoiceParams& v = sky.heard[s];
            if (b == 4 && t >= 600 && t < 603) {
                was = 0.0f; // its howl's own hold comes on as it's shot down (#410)
            }
            // As loud as it's heard: its distance and its turning down together.
            const float now =
                v.gain * v.trim * static_cast<float>(v.model[0].level) / static_cast<float>(kUnity);
            CAPTURE(t);
            CAPTURE(b);
            // (a change under 0.001 of full loudness, -60 dB, isn't sent: worth_sending)
            CHECK((was == 0.0f || std::abs(now - was) < 0.002f ||
                   std::abs(20.0f * std::log10(now / was)) < 0.8f));
            was = now;
        }
    }
}

TEST_CASE(
    "Your own engine is never turned down for the others; the plane the camera rides with is at "
    "your own engine's level, and your own howl from there is as it was") {
    Sky sky;
    sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    sky.frame();
    CHECK(
        sky.of(0).gain * sky.of(0).trim ==
        doctest::Approx(sky.p.own_engine * gain_of_db(-3.3f)).epsilon(0.02)); // (its recipe's row)
    const VoiceParams alone = sky.of(0);
    for (int k = 0; k < 8; ++k) {
        sky.bodies.push_back(flying(sky.rules, kPlanes[static_cast<std::size_t>(k)],
                                    10.0f * static_cast<float>(k + 1), 0.0f));
    }
    for (int t = 0; t < 120; ++t) {
        sky.frame();
    }
    CHECK(sky.of(0).gain == alone.gain);
    CHECK(sky.of(0).trim == alone.trim);
    // Watching a teammate among them: at your own engine's level, no jump.
    sky.bodies[0].outcome = Outcome::Crashed;
    sky.eye = 1;
    sky.frame();
    CHECK(sky.of(1).gain == 1.0f);
    CHECK(sky.level_of(1) == doctest::Approx(20.0f * std::log10(sky.p.own_engine)).epsilon(0.02));
    // Your own plane falling with a good engine: its hold, and nothing else. On the model:
    Sky fall(modelled());
    fall.bodies = {flying(fall.rules, PlaneId::P51D, 0.0f, 0.0f)};
    fall.bodies[0].engine_on = false;
    fall.bodies[0].damage.going_down = true;
    fall.bodies[0].damage.fall = Fall::Pilot;
    fall.bodies[0].speed_u_s = plane_of(fall.rules, fall.bodies[0]).flight.dive_limit_u_s;
    for (int t = 0; t < 240; ++t) {
        fall.frame();
    }
    CHECK(fall.of(0).gain == 1.0f);
    // (0.25 past its rating: 1.4 times back of what's held inside, core/engine_listen.cpp)
    CHECK(fall.of(0).trim == doctest::Approx(1.4f).epsilon(0.001));
    CHECK(static_cast<float>(fall.of(0).model[0].level) / static_cast<float>(kUnity) ==
          doctest::Approx(1.0f / 1.6f / 1.4f).epsilon(0.001));
    // On its recipe, as the game plays every one, the same: what the balance turns it down by
    // anywhere else let go, and then only its race's hold.
    for (const auto& [plane, row] :
         {std::pair{PlaneId::P40E, -3.5f}, std::pair{PlaneId::P51D, -3.55f}}) {
        CAPTURE(plane_type(plane).id);
        Sky old;
        old.bodies = {flying(old.rules, plane, 0.0f, 0.0f)};
        old.frame();
        CHECK(old.of(0).trim == doctest::Approx(gain_of_db(row)).epsilon(0.02));
        old.bodies[0].engine_on = false;
        old.bodies[0].damage.going_down = true;
        old.bodies[0].damage.fall = Fall::Pilot;
        old.bodies[0].speed_u_s = plane_of(old.rules, old.bodies[0]).flight.dive_limit_u_s;
        old.frame();
        CHECK(old.of(0).trim == 1.0f);
        CHECK(old.of(0).engine.level == kUnity);
        for (int t = 0; t < 240; ++t) {
            old.frame();
        }
        CHECK(old.of(0).trim == 1.0f);
        CHECK(old.of(0).gain == doctest::Approx(1.0f / 1.6f).epsilon(0.001));
    }
}

TEST_CASE(
    "However another plane dives, right beside you it's no louder than your own engine; howling "
    "down, up to 3 dB over it") {
    const auto beside = [](PlaneId plane, bool falls) {
        Sky sky;
        sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f),
                      flying(sky.rules, plane, 1.0f, 1.0f)};
        Body& b = sky.bodies[1];
        b.speed_u_s = plane_of(sky.rules, b).flight.dive_limit_u_s;
        sky.bodies[0].speed_u_s = b.speed_u_s;
        sky.bodies[0].engine_on = false; // (gliding beside it: heard alone)
        if (falls) {
            b.engine_on = false;
            b.damage.going_down = true;
            b.damage.fall = Fall::Pilot;
            b.damage.dive_deg = -45.0f;
        }
        for (int t = 0; t < 210; ++t) {
            sky.frame(true);
        }
        return loudness_stereo_lufs(std::span(sky.out).subspan(2 * 96'000));
    };
    Sky own;
    own.bodies = {flying(own.rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    for (int t = 0; t < 150; ++t) {
        own.frame(true);
    }
    const double mine = loudness_stereo_lufs(std::span(own.out).subspan(2 * 24'000));
    for (const PlaneId plane :
         {PlaneId::P51B, PlaneId::P47D, PlaneId::F4U1D, PlaneId::Bf110C, PlaneId::P40E}) {
        CAPTURE(plane_type(plane).id);
        CHECK(beside(plane, false) < mine + 1.0);
        CHECK(beside(plane, true) < mine + 3.0 + 1.0);
    }
}

TEST_CASE(
    "Every fighter's guns at every GUNS step have their row, as loud as it says; balanced they're "
    "within 3 dB, the heavier the louder, and the eight Brownings exactly as they were") {
    const SoundParams p;
    std::array<std::optional<GunSoundSpec>, kGunTypes> specs{};
    std::array<const GunSoundSpec*, kGunTypes> of{};
    const GunSpecSource source = [](std::string_view id) {
        return asset("guns/" + std::string(id) + ".txt");
    };
    for (int g = 0; g < kGunTypes; ++g) {
        const auto type = static_cast<GunType>(g);
        auto text = source(gun_type_id(type));
        text = text ? text : source(calibre_word(gun_type_calibre(type)));
        REQUIRE(text);
        const GunSpecParse parse = parse_gun_spec(*text, source);
        REQUIRE(parse.ok());
        specs[static_cast<std::size_t>(g)] = parse.spec;
        of[static_cast<std::size_t>(g)] = &*specs[static_cast<std::size_t>(g)];
    }
    const GunTableSet set = build_gun_table_set(of, gun_table_keys(), gun_params_of(p));
    constexpr std::array<GunHeard, 3> kHeard{GunHeard::Close, GunHeard::Cockpit, GunHeard::Outside};
    const auto loud = [&](const GunFit& fit, GunHeard how) {
        std::array<GunSlotPlay, kMaxGunSlots> slots =
            how == GunHeard::Outside
                ? outside_slots(fit)
                : own_slots(fit, how == GunHeard::Cockpit ? HearMode::Simulation : HearMode::Arcade,
                            p);
        for (int s = 0; s < fit.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const int at = find_gun_table(set.keys, fit.slot[i].type, fit.slot[i].rpm);
            slots[i].tables = at >= 0 && !fit.slot[i].gunner
                                  ? &set.tables[static_cast<std::size_t>(at)]
                                  : nullptr;
        }
        double sum = 0.0;
        for (int k = 0; k < 6; ++k) { // (as the table was measured)
            std::vector<std::int16_t> o = render_gun_voice(
                slots, fit.count, "level-" + std::to_string(k), kGunFitSamples, kGunFitSamples,
                true, how == GunHeard::Outside ? outside_gun_params(p) : gun_params_of(p));
            o.resize(static_cast<std::size_t>(kGunFitSamples));
            sum += std::pow(10.0, 0.1 * shots_lufs(o));
        }
        return db(sum / 6.0);
    };
    const auto fit_of = [](PlaneId plane, int step) {
        return gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, step)));
    };
    const GunLevel* eight = gun_level(PlaneId::Hurricane1, 0);
    REQUIRE(eight != nullptr);
    std::array<double, 3> brownings{};
    for (std::size_t h = 0; h < kHeard.size(); ++h) {
        CHECK(gun_trim(eight, kHeard[h], p) == 1.0f);
        brownings[h] = loud(fit_of(PlaneId::Hurricane1, 0), kHeard[h]);
    }
    std::vector<GunFit> done;
    std::size_t rows = 0;
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        if (plane_type(plane).role != Role::Fighter) {
            CHECK(gun_level(plane, 0) == nullptr); // its guns are its gunners'
            continue;
        }
        for (int step = 0; step < std::max(1, ladder_steps(plane, FitPart::Guns)); ++step) {
            CAPTURE(plane_type(plane).id);
            CAPTURE(step);
            ++rows;
            const GunLevel* g = gun_level(plane, step);
            REQUIRE(g != nullptr);
            const GunFit fit = fit_of(plane, step);
            double kw = 0.0;
            for (int s = 0; s < fit.count; ++s) {
                const GunFitSlot& q = fit.slot[static_cast<std::size_t>(s)];
                kw += q.gunner ? 0.0
                               : of[static_cast<std::size_t>(q.type)]->energy_j / 1000.0 * q.guns *
                                     q.rpm / 60.0;
            }
            CHECK(g->power_kw == doctest::Approx(kw).epsilon(0.01));
            // Balanced: by its weight of fire, all within the range.
            const std::array<float, 3> table{g->close, g->cockpit, g->outside};
            for (std::size_t h = 0; h < kHeard.size(); ++h) {
                const float over = table[h] + 20.0f * std::log10(gun_trim(g, kHeard[h], p));
                CHECK(over == doctest::Approx(gun_target_db(*g, p)).epsilon(0.02));
                CHECK(gun_trim(g, kHeard[h], p) < 2.0f);
            }
            if (std::find(done.begin(), done.end(), fit) == done.end()) {
                done.push_back(fit);
                for (std::size_t h = 0; h < kHeard.size(); ++h) {
                    CHECK(std::abs(loud(fit, kHeard[h]) - brownings[h] -
                                   static_cast<double>(table[h])) < 0.1);
                }
            }
        }
    }
    CHECK(gun_levels().size() == rows);
    for (const GunLevel& a : gun_levels()) {
        for (const GunLevel& b : gun_levels()) {
            CHECK((a.power_kw <= b.power_kw || gun_target_db(a, p) > gun_target_db(b, p)));
            CHECK(gun_target_db(a, p) - gun_target_db(b, p) <= p.gun_range_db + 0.001f);
        }
    }
    CHECK(gun_trim(nullptr, GunHeard::Close, p) == 1.0f);
}

TEST_CASE(
    "The guns in flight: your own never turned down for the others, theirs together under their "
    "ceiling, the plane the camera rides with apart; and your gunner as loud as ever") {
    Rules rules;
    std::vector<Body> bodies{flying(rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    for (int k = 0; k < 8; ++k) {
        bodies.push_back(
            flying(rules, PlaneId::Hurricane1, 5.0f * static_cast<float>(k + 1), 0.0f));
    }
    const SoundParams p;
    GunListen own;
    OtherGuns others;
    std::array<VoiceParams, kGunVoicesHeard> heard{};
    std::array<float, kGunVoicesHeard> last{};
    int eye = 0;
    std::uint32_t tick = 0;
    const auto run = [&](int ticks, int firing) {
        for (int t = 0; t < ticks; ++t) {
            ++tick;
            for (int b = 0; b <= firing; ++b) {
                for (auto& g : bodies[static_cast<std::size_t>(b)].loadout.guns) {
                    g.fired += static_cast<int>(tick % 2);
                }
            }
            const Body& e = bodies[static_cast<std::size_t>(eye)];
            Listener l;
            l.you = 0;
            l.eye = eye;
            l.xf = make_view(to_screen(e.x, e.y, e.z), e.z, 600.0f, 0.25f, 640, 360);
            l.view_w = 640.0f;
            std::vector<GunVoiceAction> out;
            own.plan(bodies, rules, l, p, GunClocks::world(tick), true, out);
            others.plan(GunScene{bodies, bodies, {}}, rules, l, p, GunClocks::world(tick), true, 40,
                        false, out);
            for (const GunVoiceAction& a : out) {
                const auto v = static_cast<std::size_t>(a.voice);
                if (a.kind == GunVoiceAction::Kind::Start) {
                    heard[v] = a.params;
                    last[v] = a.params.trim;
                } else if (a.kind == GunVoiceAction::Kind::Set) {
                    heard[v] = a.params;
                    // (no jump: a firing plane joining or leaving is glided to; one that has rung
                    // out goes straight to what its next burst needs)
                    CHECK((a.body > firing ||
                           std::abs(20.0f * std::log10(a.params.trim / last[v])) < 0.8f));
                    last[v] = a.params.trim;
                }
            }
        }
    };
    const auto power = [&] {
        float sum = 0.0f;
        for (const OtherGuns::Voice& v : others.voices()) {
            sum += v.on && v.body != eye ? std::pow(v.sent.gain * v.sent.trim / p.own_guns, 2.0f)
                                         : 0.0f;
        }
        return sum;
    };
    run(60, 1);
    CHECK(heard[kOwnGuns].trim == 1.0f);
    CHECK(others.voices()[0].sent.trim == doctest::Approx(1.0f).epsilon(0.001));
    for (const int firing : {2, 4, 8}) {
        run(120, firing);
        CAPTURE(firing);
        CHECK(power() < std::pow(10.0f, 0.1f * p.gun_crowd_db) + 0.02f);
        CHECK(heard[kOwnGuns].trim == 1.0f);
        CHECK(heard[kOwnGuns].gain == p.own_guns);
    }
    run(20, 1); // all but one stop: it comes back up, slowly, and not at once
    CHECK(others.voices()[0].sent.trim < 0.97f);
    run(600, 1);
    CHECK(others.voices()[0].sent.trim > 0.97f);
    bodies[0].outcome = Outcome::Crashed;
    eye = 1;
    run(120, 8);
    for (const OtherGuns::Voice& v : others.voices()) {
        if (v.on && v.body == 1) {
            CHECK(v.sent.trim == doctest::Approx(1.0f).epsilon(0.001));
        }
    }
    CHECK(power() < std::pow(10.0f, 0.1f * p.gun_crowd_db) + 0.02f);

    // A gunner keeps his own level under his plane's trim.
    const GunFit ju = gun_fit_of(fitted_type(PlaneId::Ju87D, outfit_with(FitPart::Guns, 3)));
    const float trim = gun_trim(gun_level(PlaneId::Ju87D, 3), GunHeard::Close, p);
    CHECK(trim > 1.5f);
    const auto plain = own_slots(ju, HearMode::Arcade, p);
    const auto under = own_slots(ju, HearMode::Arcade, p, trim);
    bool gunner = false;
    for (int s = 0; s < ju.count; ++s) {
        const auto i = static_cast<std::size_t>(s);
        const float share = static_cast<float>(under[i].gain) / static_cast<float>(plain[i].gain);
        CHECK(share == doctest::Approx(ju.slot[i].gunner ? 1.0f / trim : 1.0f).epsilon(0.001));
        gunner = gunner || ju.slot[i].gunner;
    }
    CHECK(gunner);
}

TEST_CASE(
    "From the camera: the plane it rides with at your own engine's level in each Sound Mode, the "
    "others at ARCADE's in both, and your view goes from your cockpit to your fall, to one "
    "teammate, to the next and back with no voice let go and nothing jumping") {
    for (const bool joined : {false, true}) {
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            CAPTURE(joined);
            CAPTURE(static_cast<int>(mode));
            Sky sky;
            sky.mode = mode;
            sky.joined = joined;
            sky.own = joined ? 40 : 0;
            sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f),
                          flying(sky.rules, PlaneId::Spitfire1, 80.0f, 0.0f),
                          flying(sky.rules, PlaneId::P40E, -80.0f, 0.0f)};
            const Body whole = sky.bodies[0];
            const float mine = 20.0f * std::log10(own_engine_gain(mode, sky.p));
            const float arcade = 20.0f * std::log10(sky.p.own_engine);
            const auto run = [&](int ticks) {
                for (int t = 0; t < ticks; ++t) {
                    sky.frame();
                }
            };
            run(60);
            const float flown = sky.of(0).gain * sky.of(0).trim;
            CHECK(flown == doctest::Approx(own_engine_gain(mode, sky.p) * gain_of_db(-3.3f))
                               .epsilon(0.02)); // (its recipe's row)
            // Shot down: yours from the camera, exactly as it always was; the others at ARCADE's.
            sky.bodies[0].engine_on = false;
            sky.bodies[0].damage.going_down = true;
            sky.bodies[0].damage.fall = Fall::Pilot;
            sky.bodies[0].speed_u_s = 1.0f; // (not racing yet)
            run(1);
            CHECK(sky.of(0).trim == 1.0f);
            CHECK(sky.of(0).gain == 1.0f);
            run(90);
            CHECK(sky.of(0).trim == 1.0f);
            const float crowded = sky.level_of(1); // (two so near are over the ceiling's knee)
            CHECK(crowded < arcade + 0.1f);
            CHECK(crowded > arcade - 3.0f);
            sky.bodies[0].outcome = Outcome::ShotDown;
            run(1);
            const int stopped = sky.stopped;
            const int started = sky.started;
            // One teammate, then the other: each at your engine's level at once, as the view cuts.
            for (const int eye : {1, 2, 1}) {
                sky.eye = eye;
                run(1);
                CAPTURE(eye);
                CHECK(sky.of(eye).gain == 1.0f);
                CHECK(sky.level_of(eye) == doctest::Approx(mine).epsilon(0.02).scale(10.0));
                run(120);
                CHECK(sky.level_of(eye) == doctest::Approx(mine).epsilon(0.02).scale(10.0));
                // The one beside it is no louder, and at ARCADE's level in either mode.
                CHECK(sky.level_of(3 - eye) == doctest::Approx(arcade).epsilon(0.02).scale(10.0));
                CHECK(sky.of(3 - eye).gain < 1.0f);
            }
            // The mode changed as you watch: the watched plane's level alone, one change, glided by
            // the mixer as any gain is.
            const float before = sky.level_of(2);
            sky.mode = mode == HearMode::Arcade ? HearMode::Simulation : HearMode::Arcade;
            run(1);
            CHECK(sky.level_of(2) == doctest::Approx(before));
            sky.mode = mode;
            run(60);
            // Back in your cockpit: no voice was let go on the way.
            sky.bodies[0] = whole;
            sky.eye = 0;
            run(1);
            CHECK(sky.stopped == stopped);
            CHECK(sky.started == started + 1); // yours
            CHECK(sky.of(0).gain * sky.of(0).trim == doctest::Approx(flown).epsilon(0.02));
        }
    }
}

TEST_CASE(
    "A plane shot down as you watch it rises to the level your own fall is heard at, and stays "
    "as it was; gliding, its wind is at its engine's level") {
    // (on the model, and on its recipe: it keeps its own balance, which yours doesn't as you fall)
    struct Falls {
        PlaneId plane;
        float balance;
        const Engines& on;
    };
    const std::array<Falls, 3> kFalls{{{PlaneId::Hurricane1, 0.0f, modelled()},
                                       {PlaneId::Hurricane1, -3.3f, engines()},
                                       {PlaneId::P40E, -3.5f, engines()}}};
    for (const auto& [plane, balance, on] : kFalls) {
        for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
            CAPTURE(plane_type(plane).id);
            CAPTURE(balance);
            CAPTURE(static_cast<int>(mode));
            Sky sky(on);
            sky.mode = mode;
            sky.bodies = {flying(sky.rules, plane, 0.0f, 0.0f),
                          flying(sky.rules, plane, 300.0f, 0.0f)};
            sky.bodies[0].outcome = Outcome::Crashed;
            sky.eye = 1;
            for (int t = 0; t < 30; ++t) {
                sky.frame();
            }
            Body& b = sky.bodies[1];
            b.engine_on = false;
            b.damage.going_down = true;
            b.damage.fall = Fall::Pilot;
            b.speed_u_s = 1.0f;
            float last = 20.0f * std::log10(sky.of(1).trim);
            CHECK(last ==
                  doctest::Approx(balance + 20.0f * std::log10(own_engine_gain(mode, sky.p)))
                      .epsilon(0.02)
                      .scale(10.0));
            for (int t = 0; t < 120; ++t) {
                sky.frame();
                const float now = 20.0f * std::log10(sky.of(1).trim);
                CHECK(now >= last - 0.6f);
                CHECK(now <= last + 0.8f);
                last = now;
            }
            CHECK(std::abs(last - balance) < 0.25f); // (as last sent: worth_sending)

            // Out of fuel instead: only the wind, as loud against its engine as yours is to you.
            const auto wind = [&](int eye, bool falls) {
                std::vector<Body> bodies{flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f),
                                         flying(sky.rules, PlaneId::Hurricane1, 300.0f, 0.0f)};
                bodies[0].outcome = eye == 0 ? Outcome::Flying : Outcome::Crashed;
                Body& g = bodies[static_cast<std::size_t>(eye)];
                g.engine_on = false;
                g.fuel = 0.0f;
                GlideListen glide;
                Listener l;
                l.you = 0;
                l.eye = eye;
                l.view_w = 640.0f;
                l.mode = mode;
                VoiceParams heard;
                for (std::uint32_t t = 1; t < 240; ++t) {
                    g.damage.going_down = falls && t > 60;
                    std::vector<GlideAction> out;
                    glide.plan(bodies, sky.rules, l, sky.p, t, true, true, 4, 40, false, out);
                    for (const GlideAction& a : out) {
                        heard = a.kind != GlideAction::Kind::Stop && !a.prop ? a.params : heard;
                    }
                }
                return heard.gain * heard.trim;
            };
            const float yours =
                wind(0, false) / outside_muffle(mode, true, Cockpit::Closed, sky.p).gain;
            CHECK(wind(1, false) == doctest::Approx(yours).epsilon(0.01));
            CHECK(wind(1, true) == doctest::Approx(wind(0, true)).epsilon(0.02));
        }
    }
}

TEST_CASE("As the view cuts, every engine is at its level at once too, one that was far off and "
          "held down "
          "among them") {
    Sky sky;
    for (int k = 0; k < 9; ++k) { // six round you; and a teammate far off, with two more by them
        const float x =
            k < 6 ? 20.0f * static_cast<float>(k) : 1'500.0f + 50.0f * static_cast<float>(k - 6);
        sky.bodies.push_back(flying(sky.rules, PlaneId::Hurricane1, x, 0.0f));
    }
    const Body whole = sky.bodies[0];
    for (int t = 0; t < 120; ++t) {
        sky.frame();
    }
    CHECK(sky.level_of(7) < 20.0f * std::log10(sky.p.own_engine) - 8.0f);
    sky.bodies[0].outcome = Outcome::Crashed;
    for (const int eye : {6, 1, 8, 0}) {
        CAPTURE(eye);
        if (eye == 0) {
            sky.bodies[0] = whole;
        }
        sky.eye = eye;
        sky.frame();
        std::array<float, 9> cut{};
        for (const int b : {1, 5, 6, 7, 8}) {
            cut[static_cast<std::size_t>(b)] = sky.level_of(b);
        }
        for (int t = 0; t < 120; ++t) {
            sky.frame();
        }
        for (const int b : {1, 5, 6, 7, 8}) {
            CAPTURE(b);
            CHECK(std::abs(cut[static_cast<std::size_t>(b)] - sky.level_of(b)) < 0.4f);
        }
    }
}

TEST_CASE(
    "Landed in co-op, or gone from the battle area, your own engine stops, as any on its recipe; "
    "one "
    "on the model spins down at the level it had in your cockpit, or crashed as it always did") {
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        for (const Outcome end : {Outcome::ReturnedHome, Outcome::LeftArea, Outcome::Crashed}) {
            const bool landed = end != Outcome::Crashed;
            CAPTURE(static_cast<int>(mode));
            CAPTURE(outcome_name(end));
            Sky recipe;
            recipe.mode = mode;
            recipe.bodies = {flying(recipe.rules, PlaneId::P47D, 0.0f, 0.0f)};
            recipe.frame();
            CHECK(recipe.stopped == 0);
            recipe.bodies[0].outcome = end;
            recipe.bodies[0].engine_on = false;
            recipe.frame();
            CHECK(recipe.stopped == 1);
            Sky sky(modelled());
            sky.mode = mode;
            sky.bodies = {flying(sky.rules, PlaneId::P47D, 0.0f, 0.0f)};
            for (int t = 0; t < 30; ++t) {
                sky.frame();
            }
            const float flown = sky.of(0).gain * sky.of(0).trim;
            sky.bodies[0].outcome = end;
            sky.bodies[0].engine_on = false;
            sky.bodies[0].speed_u_s = 0.0f;
            sky.frame();
            const float now = sky.of(0).gain * sky.of(0).trim; // spinning down, from the camera
            CHECK(now == doctest::Approx(landed ? flown : 1.0f).epsilon(0.02));
        }
    }
}

TEST_CASE(
    "As the view cuts, every gun is at its level at once: to a teammate, to the next and back in "
    "your cockpit; and one that was silent starts at its own") {
    for (const bool joined : {false, true}) {
        CAPTURE(joined);
        Rules rules;
        std::vector<Body> bodies;
        for (int k = 0; k < 9;
             ++k) { // six round you; and a teammate far off, with two more by them
            const float x = k < 6 ? 20.0f * static_cast<float>(k)
                                  : 1'500.0f + 50.0f * static_cast<float>(k - 6);
            bodies.push_back(flying(rules, PlaneId::Hurricane1, x, 0.0f));
        }
        const Body whole = bodies[0];
        const SoundParams p;
        std::uint32_t tick = 0;
        Listener l;
        l.you = 0;
        l.eye = 0;
        l.view_w = 640.0f;
        std::array<bool, 9> fires{};
        std::vector<Round> rounds;
        const auto run = [&](OtherGuns& g, int ticks) {
            for (int t = 0; t < ticks; ++t) {
                ++tick;
                for (std::size_t b = 1; b < bodies.size(); ++b) {
                    if (fires[b] && tick % 2 == 1) {
                        for (std::size_t s = 0; s < 4; ++s) {
                            ++bodies[b].loadout.guns[s].fired;
                            Round r; // (a joined game counts the others' from their rounds)
                            r.owner = static_cast<int>(b);
                            r.gun = static_cast<std::uint8_t>(s);
                            r.born = tick;
                            rounds.push_back(r);
                        }
                    }
                }
                std::vector<GunVoiceAction> out;
                g.plan(GunScene{bodies, bodies, rounds}, rules, l, p,
                       joined ? GunClocks::client(tick + 40, tick + 6, tick)
                              : GunClocks::world(tick),
                       true, 40, false, out);
                rounds.clear();
            }
        };
        const auto level = [](const OtherGuns& g, int body) {
            const auto it =
                std::find_if(g.voices().begin(), g.voices().end(),
                             [body](const OtherGuns::Voice& v) { return v.on && v.body == body; });
            REQUIRE(it != g.voices().end());
            return 20.0f * std::log10(it->sent.trim);
        };
        fires.fill(true);
        fires[0] = false;
        OtherGuns guns;
        run(guns, 600);
        const float far_off = level(guns, 7);
        CHECK(far_off < -8.0f); // held down under the six by you
        // To the teammate, to another, and back: each gun where it stays.
        bodies[0].outcome = Outcome::Crashed;
        for (const int eye : {6, 1, 8, 0}) {
            CAPTURE(eye);
            if (eye == 0) {
                bodies[0] = whole;
            }
            l.eye = eye;
            run(guns, 2);
            std::array<float, 9> cut{};
            for (const int b : {1, 5, 6, 7, 8}) {
                cut[static_cast<std::size_t>(b)] = level(guns, b);
            }
            run(guns, 900);
            for (const int b : {1, 5, 6, 7, 8}) {
                CAPTURE(b);
                CHECK(std::abs(cut[static_cast<std::size_t>(b)] - level(guns, b)) < 0.4f);
            }
        }
        // A lull: they all stop, and one fires alone two seconds on, as loud as alone.
        fires.fill(false);
        run(guns, 120);
        fires[7] = true;
        run(guns, 2);
        CHECK(level(guns, 7) > -0.2f);
    }
}

TEST_CASE(
    "A voice the mixer dropped comes back into a crowd at the level it needs there, not at full "
    "loudness, engines and guns alike") {
    // The engines: eight round you, one of them dropped for a while.
    Sky with;
    Sky never;
    for (Sky* s : {&with, &never}) {
        s->bodies = {flying(s->rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
        for (int k = 0; k < 8; ++k) {
            const float away = k == 7 ? 900.0f : 15.0f * static_cast<float>(k + 1);
            s->bodies.push_back(flying(s->rules, PlaneId::Hurricane1, away, 0.0f));
        }
    }
    for (int t = 0; t < 120; ++t) {
        with.frame();
        never.frame();
    }
    for (const int body : {3, 8}) { // one near, and the far one, turned down the most
        CAPTURE(body);
        const int slot = with.slot_of(body);
        with.listen.dropped(slot);
        with.room = 0;
        for (int t = 0; t < 90; ++t) {
            with.frame();
            never.frame();
        }
        with.room = 40;
        const int started = with.started;
        with.frame();
        never.frame();
        REQUIRE(with.started == started + 1);
        CHECK(with.level_of(body) == doctest::Approx(never.level_of(body)).epsilon(0.02).scale(10));
        CHECK(with.level_of(body) < 20.0f * std::log10(with.p.own_engine) - 4.0f);
        for (int t = 0; t < 90; ++t) {
            with.frame();
            never.frame();
        }
    }

    // The guns: the same, back with its next rounds.
    Rules rules;
    std::vector<Body> bodies{flying(rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    for (int k = 0; k < 8; ++k) {
        const float away = k == 7 ? 900.0f : 15.0f * static_cast<float>(k + 1);
        bodies.push_back(flying(rules, PlaneId::Hurricane1, away, 0.0f));
    }
    const SoundParams p;
    OtherGuns drops;
    OtherGuns keeps;
    std::uint32_t tick = 0;
    int room = 40;
    std::vector<GunVoiceAction> last;
    const auto run = [&](int ticks) {
        for (int t = 0; t < ticks; ++t) {
            ++tick;
            for (std::size_t b = 1; b < bodies.size(); ++b) {
                for (auto& g : bodies[b].loadout.guns) {
                    g.fired += static_cast<int>(tick % 2);
                }
            }
            Listener l;
            l.you = 0;
            l.eye = 0;
            l.view_w = 640.0f;
            const GunScene scene{bodies, bodies, {}};
            last.clear();
            std::vector<GunVoiceAction> other;
            drops.plan(scene, rules, l, p, GunClocks::world(tick), true, room, false, last);
            keeps.plan(scene, rules, l, p, GunClocks::world(tick), true, 40, false, other);
        }
    };
    const auto of = [](const OtherGuns& g, int body) -> const OtherGuns::Voice& {
        const auto it = std::find_if(g.voices().begin(), g.voices().end(),
                                     [body](const OtherGuns::Voice& v) { return v.body == body; });
        REQUIRE(it != g.voices().end());
        return *it;
    };
    run(400);
    for (const int body : {3, 8}) {
        CAPTURE(body);
        drops.dropped(static_cast<int>(&of(drops, body) - drops.voices().data()) + 1);
        room = 0;
        run(90);
        CHECK(of(drops, body).cut);
        room = 40;
        run(2); // (its next rounds)
        REQUIRE_FALSE(of(drops, body).cut);
        CHECK(
            20.0f * std::log10(of(drops, body).sent.trim) ==
            doctest::Approx(20.0f * std::log10(of(keeps, body).sent.trim)).epsilon(0.03).scale(10));
        CHECK(of(drops, body).sent.trim < 0.65f);
        run(400);
    }
}

TEST_CASE(
    "An engine dying makes the others room by how loud it was, gliding on too; and in a steep "
    "dive its bang is as loud as in level flight") {
    // Out of fuel at full throttle, still flying: the rest make room while it dies.
    Sky sky;
    sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
    for (int k = 0; k < 4; ++k) {
        sky.bodies.push_back(
            flying(sky.rules, PlaneId::Hurricane1, 10.0f * static_cast<float>(k + 1), 0.0f));
    }
    for (int t = 0; t < 60; ++t) {
        sky.frame();
    }
    const float among = sky.level_of(2);
    const float dying = sky.level_of(1);
    sky.bodies[1].engine_on = false;
    sky.bodies[1].fuel = 0.0f;
    for (int t = 0; t < 60; ++t) {
        sky.frame();
    }
    CHECK(sky.level_of(2) < among - 0.5f);
    CHECK(sky.level_of(1) > dying + 1.0f);

    const auto bang = [](PlaneId plane, float dive) {
        Sky s;
        s.bodies = {flying(s.rules, PlaneId::Hurricane1, 0.0f, 0.0f),
                    flying(s.rules, plane, 1.0f, 1.0f)};
        const FlightParams& f = plane_of(s.rules, s.bodies[1]).flight;
        s.bodies[1].speed_u_s = f.max_level_u_s + dive * (f.dive_limit_u_s - f.max_level_u_s);
        s.bodies[0].speed_u_s = s.bodies[1].speed_u_s;
        s.bodies[0].engine_on = false;
        for (int t = 0; t < 120; ++t) {
            s.frame(true);
        }
        s.bodies[1].damage.engine = 0.0f;
        s.bodies[1].engine_on = false;
        s.out.clear();
        for (int t = 0; t < 30; ++t) {
            s.frame(true);
        }
        std::vector<std::int16_t> left;
        for (std::size_t i = 0; i < s.out.size(); i += 2) {
            left.push_back(s.out[i]);
        }
        return loudest_lufs(left, 0.125);
    };
    for (const PlaneId plane : {PlaneId::P51B, PlaneId::P47D}) {
        CAPTURE(plane_type(plane).id);
        CHECK(bang(plane, 1.0f) > bang(plane, 0.0f) - 1.0);
        CHECK(bang(plane, 1.0f) < bang(plane, 0.0f) + 5.0);
    }
}

TEST_CASE("A plane firing on isn't pulled up and down as others beside it fire short bursts out of "
          "step") {
    for (const int others : {1, 3, 7}) {
        CAPTURE(others);
        Rules rules;
        std::vector<Body> bodies;
        for (int k = 0; k < others + 2; ++k) {
            bodies.push_back(
                flying(rules, PlaneId::Hurricane1, 20.0f * static_cast<float>(k), 0.0f));
        }
        OtherGuns guns;
        std::vector<float> level;
        for (int tick = 1; tick < 1'800; ++tick) {
            for (int k = 1; k <= others + 1; ++k) {
                const bool fires = k == 1 || (tick + 37 * k) % (108 + 5 * (k % 3)) < 48;
                for (auto& g : bodies[static_cast<std::size_t>(k)].loadout.guns) {
                    g.fired += fires ? tick % 2 : 0;
                }
            }
            Listener l;
            l.you = 0;
            l.eye = 0;
            l.view_w = 640.0f;
            std::vector<GunVoiceAction> out;
            guns.plan(GunScene{bodies, bodies, {}}, rules, l, {},
                      GunClocks::world(static_cast<std::uint32_t>(tick)), true, 40, false, out);
            for (const OtherGuns::Voice& v : guns.voices()) {
                if (v.on && v.body == 1 && tick > 300) {
                    level.push_back(20.0f * std::log10(v.sent.trim));
                }
            }
        }
        float worst = 0.0f;
        for (std::size_t i = 60; i < level.size(); ++i) {
            const auto from = level.begin() + static_cast<std::ptrdiff_t>(i - 60);
            const auto [lo, hi] = std::minmax_element(from, from + 60);
            worst = std::max(worst, *hi - *lo);
        }
        CHECK(level.size() > 1'000);
        CHECK(worst < 1.0f);
    }
}

TEST_CASE("A joined game hears the balance its host does") {
    Rules rules;
    std::vector<Body> bodies{flying(rules, PlaneId::Spitfire1, 0.0f, 0.0f)};
    for (int k = 0; k < 8; ++k) {
        bodies.push_back(flying(rules, kPlanes[static_cast<std::size_t>(k)],
                                40.0f * static_cast<float>(k + 1), 20.0f));
    }
    Listener l;
    l.you = 0;
    l.eye = 0;
    l.view_w = 640.0f;
    EngineListen host;
    EngineListen player;
    std::vector<EngineAction> a;
    std::vector<EngineAction> b;
    for (std::uint32_t t = 1; t < 200; ++t) {
        bodies[2].x += 3.0f;
        a.clear();
        b.clear();
        host.plan(bodies, rules, l, engines().recipes, {}, a, RevsClocks::world(t));
        player.plan(bodies, rules, l, engines().recipes, {}, b, RevsClocks::client(t + 40, t));
        REQUIRE(a.size() == b.size());
        for (std::size_t i = 0; i < a.size(); ++i) {
            CHECK(a[i].params.trim == b[i].params.trim);
            CHECK(a[i].params.gain == b[i].params.gain);
        }
    }
}

TEST_CASE("A voice's trim turns it up and down, and never counts for which voice makes room") {
    Recipe r;
    r.loop = true;
    r.length = 48'000;
    RecipeVoice tone;
    tone.wave = Wave::Sine;
    tone.pitch = {200'000, 200'000, 0};
    tone.gain = kUnity / 8;
    r.voices.push_back(tone);
    const auto render = [&](float gain, float trim) {
        Mixer m(4, 1);
        VoiceParams v;
        v.gain = gain;
        v.trim = trim;
        (void)m.play_continuous(r, v);
        std::vector<std::int16_t> out(9'600);
        m.mix(out.data(), 4'800);
        return out;
    };
    CHECK(render(0.5f, 1.0f) == render(1.0f, 0.5f));
    CHECK(render(1.0f, 2.0f) == render(2.0f, 1.0f));
    CHECK(render(1.0f, 1.0f) == render(1.0f, 1.0f));
    CHECK(loudness_lufs(render(2.0f, 2.0f)) ==
          doctest::Approx(loudness_lufs(render(1.0f, 1.0f)) + 12.04).epsilon(0.01));
    // Two voices, full: the quieter by its gain goes, though its trim makes it the louder.
    Mixer m(2, 1);
    VoiceParams quiet;
    quiet.gain = 0.2f;
    quiet.trim = 4.0f;
    VoiceParams loud;
    loud.gain = 0.4f;
    loud.trim = 0.1f;
    const VoiceId a = m.play_continuous(r, quiet);
    const VoiceId b = m.play_continuous(r, loud);
    VoiceParams third;
    third.gain = 0.3f;
    CHECK(m.play_continuous(r, third).valid());
    CHECK_FALSE(m.playing(a));
    CHECK(m.playing(b));
}

TEST_CASE("Throttled back, an old engine's backfires are as loud as ever over it") {
    const Recipe& recipe = engines().kept[static_cast<std::size_t>(EngineFamily::Allison)];
    const EngineSound e = engine_sound(PlaneId::P40E, Outfit{});
    const auto peak = [&](std::int32_t level, bool starved) {
        Mixer m(4, 1);
        VoiceParams v;
        v.engine = engine_tune(e, recipe, 0.0f);
        v.engine.level = level;
        v.model[0].rpm = e.rpm * kUnity;
        PlayOptions how;
        how.seed = 9;
        const VoiceId id = m.play_continuous(recipe, v, how);
        if (starved) {
            v.model[0].faults.starve = kUnity / 2;
            v.model[0].faults.bang = 2 * kUnity;
            m.set(id, v);
        }
        std::vector<std::int16_t> out(2 * 144'000);
        m.mix(out.data(), 144'000);
        int most = 0;
        for (const std::int16_t s : out) {
            most = std::max(most, std::abs(static_cast<int>(s)));
        }
        return most;
    };
    const std::int32_t idle = recipe_level(EngineFamily::Allison, 0.0f);
    CHECK(recipe_level(EngineFamily::Allison, 1.0f) == kUnity);
    CHECK(idle < kUnity / 10);
    CHECK(peak(idle, false) < peak(kUnity, false) / 8);
    CHECK(peak(idle, true) > 4 * peak(idle, false));
    CHECK(peak(idle, true) > peak(kUnity, true) / 3);
}

TEST_CASE(
    "The sheet's and the board's little flights still hear another plane with your own engine "
    "hushed") {
    const SoundParams p;
    for (const HearMode mode : {HearMode::Arcade, HearMode::Simulation}) {
        HurtFlight f(Rules{}, PlaneId::Fw190A8, Outfit{}, Trouble::Rough, HurtFlight::From::Beside);
        const SoundParams hushed = f.heard_with(p);
        CHECK(own_engine_gain(mode, hushed) < 1e-5f);
        CHECK(outside_engine_gain(hushed) * hushed.other_engines ==
              doctest::Approx(outside_engine_gain(p) * p.other_engines));
    }
}

TEST_CASE(
    "Hits on another plane sit under your own engine at full throttle even right beside you "
    "(#463), the big guns' louder than the small ones'; and in SIMULATION far further under") {
    const auto engine = [](HearMode mode) {
        Sky sky;
        sky.mode = mode;
        sky.bodies = {flying(sky.rules, PlaneId::Hurricane1, 0.0f, 0.0f)};
        for (int t = 0; t < 3 * kTicksPerSecond; ++t) {
            sky.frame(true);
        }
        return loudness_stereo_lufs(std::span(sky.out).subspan(2 * 48'000));
    };
    static const HitTables bank = build_hit_tables();
    const SoundParams p;
    // A burst of one calibre's, every `every` ticks, `away` u off: its loudest 125 ms, both sides.
    const auto hits = [&p](Calibre c, int every, float away, const Muffle& through) {
        Mixer mixer(8, 2);
        const VoiceId id = mixer.play_hits(&bank, gun_params_of(p), HitBody::Air, false,
                                           outside_hits_heard(HitsBy::You, away, through, p));
        std::vector<std::int16_t> one;
        std::vector<std::int16_t> out(1600);
        for (int t = 0; t < 120; ++t) {
            if (t % every == 0) {
                std::array<HitShot, 2> shots{};
                const auto surface = static_cast<HitSurface>(t / every % 3);
                (void)hit_shots(c, surface, false, t / every % kHitVariants, 0, 0, 800, shots);
                mixer.hit(id, shots[0]);
            }
            mixer.mix(out.data(), 800);
            for (std::size_t i = 0; i < 800; ++i) {
                one.push_back(out[2 * i]);
            }
        }
        return loudest_lufs(one, 0.125) + 3.01;
    };
    const double arcade = engine(HearMode::Arcade);
    const double sim = engine(HearMode::Simulation);
    const double rifle = hits(Calibre::Rifle, 3, 1.0f, {});
    const double cannon = hits(Calibre::Cannon20, 9, 1.0f, {});
    CHECK(rifle < arcade - 6.0);
    CHECK(rifle > arcade - 20.0); // (you can still make it out)
    CHECK(cannon < arcade - 3.0);
    CHECK(cannon > rifle);
    CHECK(hits(Calibre::Cannon57, 60, 1.0f, {}) < arcade);
    // Farther, quieter; and through either cockpit, quieter than in ARCADE and further under your
    // engine, which is louder there.
    CHECK(hits(Calibre::Rifle, 3, 800.0f, {}) < rifle - 9.0);
    for (const Cockpit c : {Cockpit::Closed, Cockpit::Open}) {
        const double through = hits(Calibre::Cannon20, 9, 1.0f, cockpit_muffle(c, p));
        CHECK(through < cannon - 3.0);
        CHECK(through - sim < cannon - arcade - 10.0);
    }
}
