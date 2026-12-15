#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "core/flak.hpp"
#include "core/map.hpp"
#include "core/tuning.hpp"
#include "core/waves.hpp"
#include "core/world.hpp"

#include <doctest/doctest.h>

using namespace wof;

// A fingerprint of a scripted singleplayer Escalation fight (#361, step 2): run by hand on main
// and on a branch, the two must match when a change must leave singleplayer's defaults alone (as
// #338's PR 1 checked). Skipped in the normal run: `wof_tests -tc="*fingerprint*" --no-skip`.

namespace {

struct Fnv {
    std::uint64_t h = 1469598103934665603ull;
    void bytes(const void* p, std::size_t n) {
        const auto* c = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) {
            h = (h ^ c[i]) * 1099511628211ull;
        }
    }
    void f(float v) { bytes(&v, sizeof v); }
    void i(std::int64_t v) { bytes(&v, sizeof v); }
};

} // namespace

TEST_CASE("A singleplayer fight's fingerprint" * doctest::skip()) {
    const Rules r;
    World w;
    Body me = new_plane(r, PlaneId::P36A, static_cast<float>(kMapWidthU) * 0.5f, 3000.0f, 0.0f);
    w.bodies.push_back(me);
    w.waves = start_waves(r, Nation::Germany, 3);
    w.flak = place_flak(Nation::Germany, r.flak, w.rng);
    w.base.closed_s = 40.0f; // shut, so the SOS can be called
    Fnv fp;
    const int ticks = 4 * 60 * static_cast<int>(kTicksPerSecond);
    for (int t = 0; t < ticks; ++t) {
        InputCommand c;
        c.turn = static_cast<std::int8_t>((t / 150) % 2 == 0 ? 100 : -70);
        c.pitch = static_cast<std::int8_t>((t / 400) % 3 == 0 ? 20 : 0);
        c.guns = (t % 90) < 40;
        c.sos = t == 600;
        step(w, std::vector<InputCommand>{c}, r);
        if (t % 30 == 0) {
            for (const Body& b : w.bodies) {
                fp.f(b.x);
                fp.f(b.y);
                fp.f(b.z);
                fp.f(b.heading_deg);
                fp.f(b.speed_u_s);
                fp.i(static_cast<std::int64_t>(b.outcome));
            }
            fp.i(static_cast<std::int64_t>(w.pilots.size()));
            fp.i(w.waves.current);
            fp.i(w.waves.kills);
            fp.f(w.base.closed_s);
            fp.i(w.base.sos_used ? 1 : 0);
        }
    }
    MESSAGE("fingerprint " << fp.h << " bodies " << w.bodies.size() << " wave " << w.waves.current
                           << " kills " << w.waves.kills);
}
