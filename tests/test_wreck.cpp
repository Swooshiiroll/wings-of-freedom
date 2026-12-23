#include "core/wreck.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <doctest/doctest.h>

#include "core/crash_sheet.hpp"
#include "core/fighter.hpp"
#include "core/planes.hpp"

using namespace wof;

namespace {

// Every plane but the secret one, as the sheet shows them.
constexpr std::array<PlaneId, 10> kShown{
    PlaneId::P12E,   PlaneId::P26A, PlaneId::P36A,  PlaneId::Ar65E, PlaneId::He51B,
    PlaneId::Bf109B, PlaneId::B6A,  PlaneId::Do23G, PlaneId::B10B,  PlaneId::He111B2};
constexpr std::array<WreckLook, 3> kAllLooks{WreckLook::Steep, WreckLook::Middle,
                                             WreckLook::Shallow};
constexpr float kDeg = 3.14159265f / 180.0f;
constexpr std::uint32_t kNoLeft = kAllParts & ~part_bit(Part::LeftWing);
constexpr std::uint32_t kNoRight = kAllParts & ~part_bit(Part::RightWing);
constexpr std::uint32_t kNoTail = kAllParts & ~part_bit(Part::Tail);

// Every field of every block alike: corners, colour, part, detail, mount, spinner, plate, blade.
bool same_blocks(const std::vector<Block>& a, const std::vector<Block>& b) {
    return a == b;
}

// The model a wreck is made from: the airframe, without its national insignia (#294).
std::vector<Block> model_of(PlaneId id) {
    return airframe_model(plane_type(id).model);
}

bool has_part(const std::vector<Block>& blocks, Part p) {
    return std::any_of(blocks.begin(), blocks.end(), [p](const Block& b) { return b.part == p; });
}
bool has_part(const Wreck& w, Part p) {
    return has_part(w.blocks, p);
}

Vec3 centre_of(const Block& b) {
    Vec3 c{};
    for (const Vec3& k : b.corners) {
        c = {c.x + k.x / 8.0f, c.y + k.y / 8.0f, c.z + k.z / 8.0f};
    }
    return c;
}

// The middle of the centres of the blocks of one part.
Vec3 centroid(const std::vector<Block>& blocks, Part p) {
    Vec3 sum{};
    int n = 0;
    for (const Block& b : blocks) {
        if (b.part == p) {
            const Vec3 c = centre_of(b);
            sum = {sum.x + c.x, sum.y + c.y, sum.z + c.z};
            ++n;
        }
    }
    REQUIRE(n > 0);
    return {sum.x / static_cast<float>(n), sum.y / static_cast<float>(n),
            sum.z / static_cast<float>(n)};
}

float top_of(const Block& b) {
    float top = b.corners[0].z;
    for (const Vec3& c : b.corners) {
        top = std::max(top, c.z);
    }
    return top;
}

// A block's longest reach: the greatest distance between two of its corners.
float reach_of(const Block& b) {
    float most = 0.0f;
    for (const Vec3& p : b.corners) {
        for (const Vec3& q : b.corners) {
            most = std::max(most, std::hypot(p.x - q.x, p.y - q.y, p.z - q.z));
        }
    }
    return most;
}

float lowest(const std::vector<Block>& blocks) {
    float low = 1e9f;
    for (const Block& b : blocks) {
        for (const Vec3& c : b.corners) {
            low = std::min(low, c.z);
        }
    }
    return low;
}

// How far out a wing reaches from the centreline on the model.
float half_span(const std::vector<Block>& model, Part wing) {
    float most = 0.0f;
    for (const Block& b : model) {
        if (b.part == wing) {
            for (const Vec3& c : b.corners) {
                most = std::max(most, std::abs(c.x));
            }
        }
    }
    return most;
}

// The model's main fuselage block's width.
float body_width(const std::vector<Block>& model) {
    float best = -1.0f;
    float wide = 1.5f;
    for (const Block& b : model) {
        if (b.part != Part::Fuselage) {
            continue;
        }
        float lo_x = 1e9f;
        float hi_x = -1e9f;
        float lo_y = 1e9f;
        float hi_y = -1e9f;
        float lo_z = 1e9f;
        float hi_z = -1e9f;
        for (const Vec3& c : b.corners) {
            lo_x = std::min(lo_x, c.x);
            hi_x = std::max(hi_x, c.x);
            lo_y = std::min(lo_y, c.y);
            hi_y = std::max(hi_y, c.y);
            lo_z = std::min(lo_z, c.z);
            hi_z = std::max(hi_z, c.z);
        }
        const float v = (hi_x - lo_x) * (hi_y - lo_y) * (hi_z - lo_z);
        if (v > best) {
            best = v;
            wide = std::max(1.5f, hi_x - lo_x);
        }
    }
    return wide;
}

int blade_blocks(const std::vector<Block>& blocks) {
    return static_cast<int>(std::count_if(blocks.begin(), blocks.end(), [](const Block& b) {
        return b.detail && b.colour == kBladeColour;
    }));
}

// The spinners, by their mark: a fighter's is its real colour (#294).
int spinners(const std::vector<Block>& blocks) {
    return static_cast<int>(std::count_if(blocks.begin(), blocks.end(), [](const Block& b) {
        return b.spinner && !b.detail && (b.part == Part::Engine || b.part == Part::Engine2);
    }));
}

int lum(Rgb8 c) {
    return c.r + c.g + c.b;
}

bool model_colour(const std::vector<Block>& model, Rgb8 c) {
    return std::any_of(model.begin(), model.end(), [c](const Block& b) { return b.colour == c; });
}

float far_of(const std::vector<WreckBit>& bits) {
    float most = 0.0f;
    for (const WreckBit& b : bits) {
        most = std::max(most, std::hypot(b.dx, b.dy));
    }
    return most;
}

std::size_t strewn(const std::vector<WreckBit>& bits) {
    return static_cast<std::size_t>(
        std::count_if(bits.begin(), bits.end(), [](const WreckBit& b) { return !b.torn; }));
}

std::vector<WreckBit> bits_at(PlaneId id, float angle, std::uint32_t seed, float heading = 120.0f,
                              std::uint32_t parts = kAllParts) {
    const PlaneType& t = plane_type(id);
    return wreck_bits(model_of(id), t.jet, wreck_look(angle), angle, heading, seed, parts,
                      propeller_blades(id));
}

DragPath path_at(PlaneId id, float angle, std::uint32_t seed, float heading = 120.0f) {
    return drag_path(model_of(id), wreck_look(angle), angle, heading, seed);
}

} // namespace

TEST_CASE("The crash angle picks the look: Steep over 50, Shallow under 20, Middle 20 to 50") {
    static_assert(wreck_look(50.0f) == WreckLook::Middle);
    static_assert(wreck_look(20.0f) == WreckLook::Middle);
    CHECK(wreck_look(50.0f) == WreckLook::Middle);
    CHECK(wreck_look(50.5f) == WreckLook::Steep);
    CHECK(wreck_look(90.0f) == WreckLook::Steep);
    CHECK(wreck_look(20.0f) == WreckLook::Middle);
    CHECK(wreck_look(19.5f) == WreckLook::Shallow);
    CHECK(wreck_look(0.0f) == WreckLook::Shallow);
    CHECK(wreck_look(35.0f) == WreckLook::Middle);
    CHECK(kWreckSteepDeg == 50.0f);
    CHECK(kWreckShallowDeg == 20.0f);
}

TEST_CASE("Every wreck lies on the ground, nothing of it below, drawn turned to its heading") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        for (const WreckLook look : kAllLooks) {
            CAPTURE(static_cast<int>(look));
            for (const std::uint32_t parts : {kAllParts, kNoLeft, kNoTail}) {
                for (const std::uint32_t seed : {1u, 77u}) {
                    const Wreck w = wreck_of(id, look, parts, seed);
                    REQUIRE(!w.blocks.empty());
                    CHECK(w.look == look);
                    const float low = lowest(w.blocks);
                    CHECK(low >= 0.0f);
                    CHECK(low < 0.01f); // and it touches it
                }
            }
        }
    }
    const Pose p = wreck_pose(123.0f);
    CHECK(p.heading_deg == 123.0f);
    CHECK(p.pitch_deg == 0.0f);
    CHECK(p.bank_deg == 0.0f);
}

TEST_CASE("Steep: a pile of scrap in a small footprint, a part sticking out, no path, no bits") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> model = model_of(id);
        const float length = model_length(model);
        const float span =
            std::max(half_span(model, Part::LeftWing), half_span(model, Part::RightWing));
        for (const std::uint32_t parts : {kAllParts, kNoTail}) {
            const auto still = static_cast<std::size_t>(
                std::count_if(model.begin(), model.end(), [parts](const Block& b) {
                    return (part_bit(b.part) & parts) != 0u;
                }));
            for (std::uint32_t seed = 1; seed <= 8; ++seed) {
                CAPTURE(seed);
                const Wreck w = wreck_of(id, WreckLook::Steep, parts, seed);
                // Many small chunks: more than the plane had blocks, by a quarter (the redone
                // models' struts, legs and paint plates stay whole, #183-#188)...
                CHECK(w.blocks.size() * 4 >= still * 5);
                // ...and smaller than the plane's own: the big pieces (the longest tenth) reach
                // well short of the model's longest tenth, so the eased count can't hide chunking
                // that stopped cutting (whole blocks would keep the model's reach).
                {
                    const auto tenth = [](const std::vector<Block>& blocks) {
                        std::vector<float> reach;
                        for (const Block& b : blocks) {
                            reach.push_back(reach_of(b));
                        }
                        std::sort(reach.begin(), reach.end());
                        return reach[reach.size() * 9 / 10];
                    };
                    CHECK(tenth(w.blocks) <= 0.85f * tenth(model));
                }
                // ...in a heap smaller than the plane: no corner farther from where it hit than
                // half its length or its half span, and every chunk well inside that.
                std::vector<float> tops;
                for (const Block& b : w.blocks) {
                    const Vec3 c = centre_of(b);
                    CHECK(std::hypot(c.x, c.y) <= 0.45f * length);
                    for (const Vec3& k : b.corners) {
                        CHECK(std::hypot(k.x, k.y) <= std::min(0.55f * length, span));
                    }
                    tops.push_back(top_of(b));
                }
                // A part sticking out of it whole (the tail when it's there, else a wing stub or
                // a propeller) stands well above the heap.
                std::sort(tops.begin(), tops.end());
                const float median = tops[tops.size() / 2];
                CHECK(tops.back() >= (parts == kAllParts ? 1.8f : 1.3f) * median);
                // The fire starts at each engine's chunks, in the heap.
                CHECK(w.fires == plane_type(id).engines);
                for (int i = 0; i < w.fires; ++i) {
                    const Vec3 f = w.fire[static_cast<std::size_t>(i)];
                    CHECK(std::hypot(f.x, f.y) <= 0.45f * length);
                    CHECK(f.z >= 0.0f);
                }
                // The scrap is the heap: no drag path, no bits, nothing torn off.
                CHECK(drag_path(model, WreckLook::Steep, 70.0f, 120.0f, seed).empty());
                CHECK(bits_at(id, 70.0f, seed, 120.0f, parts).empty());
                CHECK(torn_parts(model, false, WreckLook::Steep, parts, seed).empty());
            }
        }
    }
}

TEST_CASE("Middle: torn up, in two halves a little apart, both wings off and clear of the body") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> model = model_of(id);
        const float length = model_length(model);
        const float body = body_width(model);
        // How far back the tail lies on the whole plane.
        const Vec3 tail0 = centroid(model, Part::Tail);
        const float back0 = std::hypot(tail0.x, tail0.y);
        for (std::uint32_t seed = 1; seed <= 8; ++seed) {
            CAPTURE(seed);
            const Wreck w = wreck_of(id, WreckLook::Middle, kAllParts, seed);
            // Snapped behind the wing: the tail half lies a little apart, farther back than the
            // tail of the whole plane, however it's turned at the kink.
            const Vec3 tail = centroid(w.blocks, Part::Tail);
            CHECK(std::hypot(tail.x, tail.y) >= back0 + 0.05f * length);
            CHECK(tail.y < 0.0f);
            // Both wings ripped off, lying clear of the body beside it.
            for (const Part wing : {Part::LeftWing, Part::RightWing}) {
                REQUIRE(has_part(w, wing));
                float nearest = 1e9f;
                for (const Block& b : w.blocks) {
                    if (b.part == wing) {
                        for (const Vec3& c : b.corners) {
                            nearest = std::min(nearest, std::abs(c.x));
                        }
                    }
                }
                CHECK(nearest > 0.5f * body + 0.3f);
            }
            // The fire starts at each engine: a single's in the front half, a twin's on the
            // wings lying beside it.
            REQUIRE(w.fires == plane_type(id).engines);
            if (w.fires == 1) {
                CHECK(w.fire[0].y > tail.y);
            } else {
                for (const Vec3& f : w.fire) {
                    CHECK(std::abs(f.x) > 0.5f * body + 0.3f);
                }
            }
            // A drag path and some bits; nothing torn off apart from the wings.
            CHECK(!path_at(id, 35.0f, seed).empty());
            const auto bits = bits_at(id, 35.0f, seed);
            CHECK(!bits.empty());
            CHECK(strewn(bits) == bits.size());
            CHECK(torn_parts(model, false, WreckLook::Middle, kAllParts, seed).empty());
        }
    }
}

TEST_CASE("Shallow: scratched up, mostly whole on its belly, 1 to 3 parts torn off") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const PlaneType& t = plane_type(id);
        const std::vector<Block> model = model_of(id);
        for (std::uint32_t seed = 1; seed <= 12; ++seed) {
            CAPTURE(seed);
            const std::vector<Torn> torn =
                torn_parts(model, t.jet, WreckLook::Shallow, kAllParts, seed);
            CHECK(torn.size() >= 1u);
            CHECK(torn.size() <= 3u);
            // At most one wing, wingtip or not.
            CHECK(std::count_if(torn.begin(), torn.end(), [](const Torn& tp) {
                      return tp.what == TornPart::Wing || tp.what == TornPart::Wingtip;
                  }) <= 1);
            const Wreck w = wreck_of(id, WreckLook::Shallow, kAllParts, seed);
            const auto torn_off = [&](TornPart what) {
                return std::any_of(torn.begin(), torn.end(),
                                   [what](const Torn& tp) { return tp.what == what; });
            };
            // The body is all there, and its engines, but for a twin's on a whole torn-off wing.
            CHECK(has_part(w, Part::Fuselage));
            CHECK(has_part(w, Part::Cockpit));
            const bool engine_gone = t.engines == 2 && torn_off(TornPart::Wing);
            CHECK(w.fires == t.engines - (engine_gone ? 1 : 0));
            CHECK(has_part(w, Part::Tail) == !torn_off(TornPart::Tail));
            for (const Torn& tp : torn) {
                switch (tp.what) {
                case TornPart::Wing:
                    CHECK(!has_part(w, tp.part));
                    if (t.engines == 2) { // its engine went with it
                        CHECK(
                            !has_part(w, tp.part == Part::LeftWing ? Part::Engine : Part::Engine2));
                    }
                    break;
                case TornPart::Wingtip: {
                    // What's left of that wing is shorter than the whole one.
                    REQUIRE(has_part(w, tp.part));
                    float reach = 0.0f;
                    for (const Block& b : w.blocks) {
                        if (b.part == tp.part) {
                            for (const Vec3& c : b.corners) {
                                reach = std::max(reach, std::hypot(c.x, c.y));
                            }
                        }
                    }
                    CHECK(reach < 0.92f * half_span(model, tp.part));
                    CHECK(tp.from >= 0.5f);
                    break;
                }
                case TornPart::Propeller:
                    CHECK(std::none_of(w.blocks.begin(), w.blocks.end(), [&](const Block& b) {
                        return b.spinner && b.part == tp.part;
                    }));
                    break;
                case TornPart::Wheels:
                case TornPart::Tail:
                    break;
                }
            }
            // Its skin scratched, with 1 to 3 panels torn out of it (a gap the wing's bend or the
            // tail's kink runs across is in two pieces).
            const auto gaps = std::count_if(w.blocks.begin(), w.blocks.end(), [](const Block& b) {
                return b.colour == kSkinGapColour;
            });
            CHECK(gaps >= 1);
            CHECK(gaps <= 6);
            // What tore off lies along the path among the bits.
            const auto bits = bits_at(id, 5.0f, seed);
            std::size_t torn_bits = 0;
            for (const WreckBit& b : bits) {
                torn_bits += b.torn ? 1u : 0u;
            }
            CHECK(torn_bits >= torn.size());
            CHECK(strewn(bits) >= 1u);
            CHECK(!path_at(id, 5.0f, seed).empty());
        }
    }
}

TEST_CASE("Nothing torn off a Shallow wreck was already lost in the air") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const PlaneType& t = plane_type(id);
        const std::vector<Block> model = model_of(id);
        for (const std::uint32_t parts : {kNoLeft, kNoRight, kNoTail}) {
            for (std::uint32_t seed = 1; seed <= 30; ++seed) {
                for (const Torn& tp : torn_parts(model, t.jet, WreckLook::Shallow, parts, seed)) {
                    CHECK((part_bit(tp.part) & parts) != 0u);
                }
                for (const WreckBit& b : bits_at(id, 5.0f, seed, 120.0f, parts)) {
                    if (b.torn) {
                        CHECK((part_bit(b.part) & parts) != 0u);
                    }
                }
            }
        }
    }
}

TEST_CASE("A Shallow twin can lose a whole wing, its engine and propeller going with it") {
    // The middle of an engine's blocks, not its blades: where its fire starts.
    const auto engine_middle = [](const std::vector<Block>& blocks, Part engine) {
        Vec3 sum{};
        int n = 0;
        for (const Block& b : blocks) {
            if (b.part == engine && !b.detail) {
                const Vec3 c = centre_of(b);
                sum = {sum.x + c.x, sum.y + c.y, sum.z + c.z};
                ++n;
            }
        }
        REQUIRE(n > 0);
        return Vec3{sum.x / static_cast<float>(n), sum.y / static_cast<float>(n),
                    sum.z / static_cast<float>(n)};
    };
    for (const PlaneId id : {PlaneId::B6A, PlaneId::Do23G, PlaneId::B10B, PlaneId::He111B2}) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> model = model_of(id);
        const int n = propeller_blades(id);
        for (const std::uint32_t parts : {kAllParts, kNoLeft}) {
            int found = 0;
            for (std::uint32_t seed = 1; seed <= 300 && found < 4; ++seed) {
                const auto torn = torn_parts(model, false, WreckLook::Shallow, parts, seed);
                const auto wing = std::find_if(torn.begin(), torn.end(), [](const Torn& t) {
                    return t.what == TornPart::Wing;
                });
                if (wing == torn.end()) {
                    continue;
                }
                CAPTURE(seed);
                ++found;
                // A wing already lost in the air can't tear off again.
                CHECK((part_bit(wing->part) & parts) != 0u);
                const Part gone = wing->part == Part::LeftWing ? Part::Engine : Part::Engine2;
                const Part kept = gone == Part::Engine ? Part::Engine2 : Part::Engine;
                // That engine's propeller isn't torn off on its own as well.
                for (const Torn& t : torn) {
                    CHECK(!(t.what == TornPart::Propeller && t.part == gone));
                }
                // The wreck keeps the other engine (lying on the ground if its wing was lost in
                // the air), and its fire starts there only.
                const Wreck w = wreck_of(id, WreckLook::Shallow, parts, seed);
                CHECK(!has_part(w, wing->part));
                CHECK(!has_part(w, gone));
                REQUIRE(has_part(w, kept));
                REQUIRE(w.fires == 1);
                const Vec3 at = engine_middle(w.blocks, kept);
                CHECK(std::hypot(w.fire[0].x - at.x, w.fire[0].y - at.y) < 0.5f);
                // The wing lies along the drag path in one piece, with its engine and its bent
                // propeller: a torn-off bit, so it doesn't burn.
                int with_engine = 0;
                for (const WreckBit& b : bits_at(id, 5.0f, seed, 120.0f, parts)) {
                    if (!has_part(b.blocks, gone)) {
                        continue;
                    }
                    ++with_engine;
                    CHECK(b.torn);
                    CHECK(b.kind == BitKind::Wing);
                    CHECK(b.part == wing->part);
                    CHECK(has_part(b.blocks, wing->part));
                    CHECK(blade_blocks(b.blocks) == 2 * n);
                    CHECK(lowest(b.blocks) == doctest::Approx(0.0f).epsilon(0.001));
                }
                CHECK(with_engine == 1);
                // The gear under that engine went with the wing: torn-off wheels are only the
                // other side's.
                if (std::any_of(torn.begin(), torn.end(),
                                [](const Torn& t) { return t.what == TornPart::Wheels; })) {
                    int wheels = 0;
                    for (const WreckBit& b : bits_at(id, 5.0f, seed, 120.0f, parts)) {
                        wheels += b.torn && b.kind == BitKind::Wheel ? 1 : 0;
                    }
                    CHECK(wheels == 1);
                }
            }
            CHECK(found >= 1);
        }
    }
    // A single is unchanged: its whole wing goes alone, the engine stays in the nose.
    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        const auto torn =
            torn_parts(model_of(PlaneId::P26A), false, WreckLook::Shallow, kAllParts, seed);
        if (std::any_of(torn.begin(), torn.end(),
                        [](const Torn& t) { return t.what == TornPart::Wing; })) {
            const Wreck w = wreck_of(PlaneId::P26A, WreckLook::Shallow, kAllParts, seed);
            CHECK(has_part(w, Part::Engine));
            CHECK(w.fires == 1);
        }
    }
}

TEST_CASE("Parts lost in the air are missing from the wreck; a twin keeps both engines") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const bool twin = plane_type(id).engines == 2;
        const std::vector<Block> model = model_of(id);
        // Whether a Shallow crash of this seed tears off a whole wing (and a twin's engine on it).
        const auto loses_wing = [&](std::uint32_t parts) {
            const auto torn = torn_parts(model, false, WreckLook::Shallow, parts, 8);
            return std::any_of(torn.begin(), torn.end(),
                               [](const Torn& t) { return t.what == TornPart::Wing; });
        };
        for (const WreckLook look : kAllLooks) {
            CAPTURE(static_cast<int>(look));
            if (look != WreckLook::Shallow) { // a Shallow wreck may tear one off
                const Wreck whole = wreck_of(id, look, kAllParts, 8);
                CHECK(has_part(whole, Part::LeftWing));
                CHECK(has_part(whole, Part::RightWing));
                CHECK(has_part(whole, Part::Tail));
            }
            const Wreck left = wreck_of(id, look, kNoLeft, 8);
            CHECK(!has_part(left, Part::LeftWing));
            const Wreck right = wreck_of(id, look, kNoRight, 8);
            CHECK(!has_part(right, Part::RightWing));
            const Wreck tail = wreck_of(id, look, kNoTail, 8);
            CHECK(!has_part(tail, Part::Tail));
            if (twin) {
                const std::array<std::uint32_t, 3> masks{kNoLeft, kNoRight, kNoTail};
                const std::array<const Wreck*, 3> wrecks{&left, &right, &tail};
                for (std::size_t i = 0; i < masks.size(); ++i) {
                    if (look == WreckLook::Shallow && loses_wing(masks[i])) {
                        CHECK(wrecks[i]->fires == 1);
                        continue;
                    }
                    CHECK(has_part(*wrecks[i], Part::Engine));
                    CHECK(has_part(*wrecks[i], Part::Engine2));
                    CHECK(wrecks[i]->fires == 2);
                }
            }
        }
    }
    // A twin's engine stays even with its wing gone, lying on the ground.
    const Wreck w = wreck_of(PlaneId::B10B, WreckLook::Shallow, kNoRight, 4);
    REQUIRE(has_part(w, Part::Engine2));
    float low = 1e9f;
    for (const Block& b : w.blocks) {
        if (b.part == Part::Engine2) {
            for (const Vec3& c : b.corners) {
                low = std::min(low, c.z);
            }
        }
    }
    CHECK(low < 0.2f);
}

TEST_CASE("The drag path runs back from the wreck opposite its heading, longer the shallower") {
    CHECK(drag_path_length(WreckLook::Steep, 70.0f, 20.0f) == 0.0f);
    CHECK(drag_path_length(WreckLook::Middle, 50.0f, 20.0f) == doctest::Approx(20.0f));
    CHECK(drag_path_length(WreckLook::Shallow, 0.0f, 20.0f) == doctest::Approx(60.0f));
    float last = 1e9f;
    for (float a = 0.0f; a <= 50.0f; a += 2.5f) {
        const float len = drag_path_length(wreck_look(a), a, 20.0f);
        CHECK(len < last);
        last = len;
    }
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> model = model_of(id);
        const float length = model_length(model);
        for (const float heading : {0.0f, 120.0f, 250.0f}) {
            CAPTURE(heading);
            const float fx = std::sin(heading * kDeg);
            const float fy = std::cos(heading * kDeg);
            for (const float angle : {3.0f, 35.0f}) {
                CAPTURE(angle);
                const DragPath p = path_at(id, angle, 17, heading);
                REQUIRE(p.points.size() >= 8u);
                CHECK(p.length_u ==
                      doctest::Approx(drag_path_length(wreck_look(angle), angle, length)));
                CHECK(p.width_u >= 2.0f);
                // From the wreck's origin...
                CHECK(std::abs(p.points.front().x) < 1e-4f);
                CHECK(std::abs(p.points.front().y) < 1e-4f);
                // ...steadily back, opposite the heading, to its full length...
                float back = 0.0f;
                float wander = 0.0f;
                for (const GroundPt& g : p.points) {
                    const float along = g.x * fx + g.y * fy;
                    CHECK(along <= back + 1e-3f);
                    back = along;
                    wander = std::max(wander, std::abs(g.x * fy - g.y * fx));
                }
                CHECK(back == doctest::Approx(-p.length_u).epsilon(0.001));
                // ...a little wavy, never far off straight.
                CHECK(wander > 0.1f);
                CHECK(wander < 0.3f * length);
            }
            // A Shallow crash's is a little wider than a Middle one's.
            CHECK(path_at(id, 3.0f, 17, heading).width_u > path_at(id, 35.0f, 17, heading).width_u);
        }
        // Repeatable by its seed, different with another.
        const DragPath a = path_at(id, 8.0f, 41);
        const DragPath b = path_at(id, 8.0f, 41);
        const DragPath c = path_at(id, 8.0f, 42);
        REQUIRE(a.points.size() == b.points.size());
        bool differs = false;
        for (std::size_t i = 0; i < a.points.size(); ++i) {
            CHECK(a.points[i].x == b.points[i].x);
            CHECK(a.points[i].y == b.points[i].y);
            differs = differs || a.points[i].x != c.points[i].x;
        }
        CHECK(differs);
    }
}

TEST_CASE("Torn-off parts and the bits lie along and beside the drag path, behind the wreck") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const float length = model_length(model_of(id));
        for (const float heading : {0.0f, 120.0f}) {
            const float fx = std::sin(heading * kDeg);
            const float fy = std::cos(heading * kDeg);
            for (const float angle : {2.0f, 12.0f, 30.0f, 45.0f}) {
                for (std::uint32_t seed = 1; seed <= 8; ++seed) {
                    CAPTURE(angle);
                    CAPTURE(seed);
                    const DragPath p = path_at(id, angle, seed, heading);
                    for (const WreckBit& b : bits_at(id, angle, seed, heading)) {
                        CHECK(drag_path_distance(p, b.dx, b.dy) <=
                              0.5f * p.width_u + 0.2f * length);
                        CHECK(b.dx * fx + b.dy * fy <= -0.5f * length);
                        CHECK(std::hypot(b.dx, b.dy) <= p.length_u + 0.3f * length);
                    }
                }
            }
        }
    }
}

TEST_CASE("Strewn bits: none for Steep, more and farther the shallower") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const float length = model_length(model_of(id));
        for (std::uint32_t seed = 1; seed <= 12; ++seed) {
            CAPTURE(seed);
            CHECK(bits_at(id, 70.0f, seed).empty());
            CHECK(bits_at(id, 50.5f, seed).empty());
            const auto flat = bits_at(id, 0.0f, seed);
            const auto very = bits_at(id, 2.0f, seed);
            const auto shallow = bits_at(id, 18.0f, seed);
            const auto middle = bits_at(id, 35.0f, seed);
            const auto steepish = bits_at(id, 49.0f, seed);
            // More the shallower...
            CHECK(strewn(flat) >= 9u);
            CHECK(strewn(flat) <= 10u);
            CHECK(strewn(very) >= 8u);
            CHECK(strewn(very) <= 10u);
            CHECK(strewn(very) > strewn(shallow));
            CHECK(strewn(shallow) > strewn(middle));
            CHECK(strewn(middle) >= strewn(steepish));
            CHECK(strewn(steepish) >= 1u);
            // ...and farther, two to three plane lengths for a very shallow one.
            CHECK(far_of(very) > far_of(shallow));
            CHECK(far_of(shallow) > far_of(middle));
            CHECK(far_of(very) > 2.0f * length);
            CHECK(far_of(very) <= 3.4f * length);
            CHECK(far_of(middle) <= 1.9f * length);
            // One big strewn bit at most (the torn-off parts aside).
            for (const auto* v : {&very, &middle}) {
                CHECK(std::count_if(v->begin(), v->end(), [](const WreckBit& b) {
                          return big_bit(b.kind) && !b.torn;
                      }) <= 1);
            }
        }
    }
}

TEST_CASE("Bits repeat from the seed, lie on the ground and keep the plane's paint") {
    const std::vector<Block> model = plane_model(ModelId::He111);
    const auto a = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 31, kAllParts, 3);
    const auto b = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 31, kAllParts, 3);
    const auto c = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 32, kAllParts, 3);
    REQUIRE(a.size() == b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(a[i].kind == b[i].kind);
        CHECK(a[i].dx == b[i].dx);
        CHECK(a[i].dy == b[i].dy);
        CHECK(same_blocks(a[i].blocks, b[i].blocks));
    }
    bool differs = a.size() != c.size();
    for (std::size_t i = 0; !differs && i < a.size(); ++i) {
        differs = a[i].dx != c[i].dx || a[i].kind != c[i].kind;
    }
    CHECK(differs);
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const std::vector<Block> m = model_of(id);
        for (std::uint32_t seed = 1; seed <= 6; ++seed) {
            for (const WreckBit& bit : bits_at(id, 4.0f, seed)) {
                REQUIRE(!bit.blocks.empty());
                CHECK(lowest(bit.blocks) == doctest::Approx(0.0f).epsilon(0.001));
                // They keep their paint (they never char): the plane's own colours, and on a
                // torn-off propeller its blades.
                if (bit.torn || bit.kind == BitKind::Panel || bit.kind == BitKind::WingPiece) {
                    for (const Block& k : bit.blocks) {
                        CHECK((model_colour(m, k.colour) || k.colour == kBladeColour));
                    }
                }
            }
        }
    }
}

TEST_CASE("A jet tears off no propeller or wheels; its bits are panels, a tail fin and a lip") {
    const std::vector<Block> jet = plane_model(ModelId::F22);
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
        for (const Torn& t : torn_parts(jet, true, WreckLook::Shallow, kAllParts, seed)) {
            CHECK(t.what != TornPart::Propeller);
            CHECK(t.what != TornPart::Wheels);
        }
        for (const float angle : {1.0f, 12.0f, 30.0f}) {
            for (const WreckBit& b : wreck_bits(jet, true, wreck_look(angle), angle, 0.0f, seed)) {
                CHECK(b.kind != BitKind::Propeller);
                CHECK(b.kind != BitKind::Wheel);
                if (!b.torn) {
                    CHECK((b.kind == BitKind::Panel || b.kind == BitKind::TailFin ||
                           b.kind == BitKind::IntakeLip));
                }
            }
        }
    }
    // A plane with its wheels down loses them torn off a Shallow wreck or strewn from a Middle
    // one; its propeller only ever comes off torn off.
    bool torn_wheel = false;
    bool strewn_wheel = false;
    bool strewn_prop = false;
    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        for (const float angle : {3.0f, 30.0f}) {
            for (const WreckBit& b : bits_at(PlaneId::P26A, angle, seed)) {
                torn_wheel = torn_wheel || (b.kind == BitKind::Wheel && b.torn);
                strewn_wheel = strewn_wheel || (b.kind == BitKind::Wheel && !b.torn);
                strewn_prop = strewn_prop || (b.kind == BitKind::Propeller && !b.torn);
            }
        }
    }
    CHECK(torn_wheel);
    CHECK(strewn_wheel);
    CHECK(!strewn_prop);
}

TEST_CASE("Propellers: each plane's real blade count, a jet none") {
    static_assert(propeller_blades(PlaneId::P36A) == 3);
    static_assert(propeller_blades(PlaneId::B10B) == 3);
    static_assert(propeller_blades(PlaneId::He111B2) == 3);
    static_assert(propeller_blades(PlaneId::F22A) == 0);
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::P12E, PlaneId::Ar65E,
                             PlaneId::Bf109B, PlaneId::B6A, PlaneId::Do23G, PlaneId::Fury1,
                             PlaneId::Gladiator1, PlaneId::A2N3, PlaneId::Ki27b, PlaneId::Ki43}) {
        CHECK(propeller_blades(id) == 2);
    }
    // The later planes, from their research (design/planes/<id>.md).
    static_assert(propeller_blades(PlaneId::Gauntlet2) == 3); // the Fairey metal
    static_assert(propeller_blades(PlaneId::Spitfire1) == 3);
    static_assert(propeller_blades(PlaneId::Heyford) == 4);   // the Mk IA's
    static_assert(propeller_blades(PlaneId::Typhoon1b) == 3); // the 1942 Ib's
    for (const PlaneId id :
         {PlaneId::Spitfire9, PlaneId::Tempest5, PlaneId::P47D, PlaneId::P51B, PlaneId::P51D}) {
        CHECK(propeller_blades(id) == 4);
    }
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CHECK((propeller_blades(id) >= 2 || plane_type(id).jet));
    }
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const int n = propeller_blades(id);
        const std::vector<Block> model = model_of(id);
        bool seen_torn = false;
        bool seen_on = false;
        for (std::uint32_t seed = 1; seed <= 200 && !(seen_torn && seen_on); ++seed) {
            const auto torn = torn_parts(model, false, WreckLook::Shallow, kAllParts, seed);
            const bool prop_off = std::any_of(torn.begin(), torn.end(), [](const Torn& t) {
                return t.what == TornPart::Propeller;
            });
            if (prop_off && !seen_torn) {
                // Lying on the path, whole: two blocks to a bent blade.
                for (const WreckBit& b : bits_at(id, 5.0f, seed)) {
                    if (b.torn && b.kind == BitKind::Propeller) {
                        CHECK(blade_blocks(b.blocks) == 2 * n);
                        seen_torn = true;
                    }
                }
            } else if (!prop_off && !seen_on) {
                // Still on the nose (or each nacelle left on it): the blades' inner halves at
                // least.
                const Wreck w = wreck_of(id, WreckLook::Shallow, kAllParts, seed);
                const int props = spinners(w.blocks);
                CHECK(props == w.fires); // one on each engine still on the wreck
                CHECK(props >= 1);
                CHECK(blade_blocks(w.blocks) >= n * props);
                CHECK(blade_blocks(w.blocks) <= 2 * n * props);
                seen_on = true;
            }
        }
        CHECK(seen_torn);
        CHECK(seen_on);
    }
    // A jet has none, in any look.
    for (const WreckLook look : kAllLooks) {
        CHECK(blade_blocks(wreck_of(PlaneId::F22A, look, kAllParts, 2).blocks) == 0);
    }
}

TEST_CASE("A wreck repeats from its seed, and another seed breaks it up differently") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::He111B2}) {
        for (const float angle : {70.0f, 35.0f, 5.0f}) {
            CAPTURE(angle);
            const CrashWreck a = crash_wreck(id, angle, 120.0f, kAllParts, 12345);
            const CrashWreck b = crash_wreck(id, angle, 120.0f, kAllParts, 12345);
            const CrashWreck c = crash_wreck(id, angle, 120.0f, kAllParts, 12346);
            CHECK(same_blocks(a.wreck.blocks, b.wreck.blocks));
            CHECK(a.wreck.fires == b.wreck.fires);
            CHECK(a.wreck.fire[0].x == b.wreck.fire[0].x);
            CHECK(a.path.points.size() == b.path.points.size());
            CHECK(a.bits.size() == b.bits.size());
            CHECK(!same_blocks(a.wreck.blocks, c.wreck.blocks));
        }
    }
}

TEST_CASE("The model itself is not changed; a torn-up wreck keeps the plane's paint") {
    const std::vector<Block> model = plane_model(ModelId::P36);
    const std::vector<Block> before = model;
    for (const WreckLook look : kAllLooks) {
        (void)crumple(model, look, kAllParts, 6, false, 3);
        CHECK(same_blocks(model, before));
    }
    for (const PlaneId id : kShown) {
        const std::vector<Block> m = model_of(id);
        for (const Block& b : wreck_of(id, WreckLook::Middle, kAllParts, 6).blocks) {
            CHECK((model_colour(m, b.colour) || b.colour == kBladeColour));
        }
    }
}

TEST_CASE("Charring: 0 is the paint, it darkens steadily from the engines out, 1 a burnt shell") {
    for (const PlaneId id : {PlaneId::P36A, PlaneId::B10B, PlaneId::He51B}) {
        for (const WreckLook look : kAllLooks) {
            CAPTURE(static_cast<int>(id));
            CAPTURE(static_cast<int>(look));
            const Wreck w = wreck_of(id, look, kAllParts, 21);
            const std::vector<Block> none = char_model(w, 0.0f);
            CHECK(same_blocks(none, w.blocks));
            std::vector<Block> last = none;
            for (int step = 1; step <= 20; ++step) {
                const std::vector<Block> now = char_model(w, static_cast<float>(step) / 20.0f);
                REQUIRE(now.size() == last.size());
                for (std::size_t i = 0; i < now.size(); ++i) {
                    CHECK(now[i].colour.r <= last[i].colour.r);
                    CHECK(now[i].colour.g <= last[i].colour.g);
                    CHECK(now[i].colour.b <= last[i].colour.b);
                    // Only the colour changes.
                    CHECK(now[i].corners[3].y == w.blocks[i].corners[3].y);
                }
                last = now;
            }
            // At 1, every block is burnt through, as dark as soot or a little ashen.
            for (std::size_t i = 0; i < last.size(); ++i) {
                CHECK(block_char(w, w.blocks[i], 1.0f) == 1.0f);
                CHECK(lum(last[i].colour) <= 92 + 88 + 82);
                CHECK(lum(last[i].colour) <= lum(w.blocks[i].colour));
            }
            // Early on, the engines have caught and the farthest part hasn't.
            float engine_most = 0.0f;
            float least = 1.0f;
            for (const Block& b : w.blocks) {
                const float k = block_char(w, b, 0.2f);
                if (b.part == Part::Engine || b.part == Part::Engine2) {
                    engine_most = std::max(engine_most, k);
                }
                least = std::min(least, k);
            }
            CHECK(engine_most > 0.25f);
            CHECK(least == 0.0f);
            // And half way, more of it is charred than at a quarter.
            float quarter = 0.0f;
            float half = 0.0f;
            for (const Block& b : w.blocks) {
                quarter += block_char(w, b, 0.25f);
                half += block_char(w, b, 0.5f);
            }
            CHECK(half > quarter);
        }
    }
}

TEST_CASE("The crash sheet builds, with every plane but the secret one, and isn't empty") {
    const std::vector<CrashSection> sections = crash_sheet_sections();
    REQUIRE(sections.size() >= 4u);
    for (const CrashSection& s : sections) {
        CHECK(!s.title.empty());
        CHECK(s.canvas.width() > 0);
        CHECK(s.canvas.height() > 0);
    }
    const Canvas sheet = compose_crash_sheet(sections);
    CHECK(sheet.width() > 400);
    CHECK(sheet.height() > 400);
    int ground = 0;
    int drawn = 0;
    for (const Colour c : sheet.pixels()) {
        ground += c == kCrashGround ? 1 : 0;
        drawn += c != kCrashGround && c != kCrashBack ? 1 : 0;
    }
    CHECK(ground > 10000);
    CHECK(drawn > 10000);
}

TEST_CASE("Wrecks keep no national insignia (owner): no plate on any wreck, torn part or bit") {
    const auto plates = [](const std::vector<Block>& blocks) {
        return std::count_if(blocks.begin(), blocks.end(), [](const Block& b) { return b.plate; });
    };
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto id = static_cast<PlaneId>(i);
        CAPTURE(i);
        for (const WreckLook look : kAllLooks) {
            CAPTURE(static_cast<int>(look));
            for (const std::uint32_t parts : {kAllParts, kNoLeft, kNoTail}) {
                CHECK(plates(wreck_of(id, look, parts, 7).blocks) == 0);
            }
        }
        for (const float angle : {70.0f, 35.0f, 5.0f}) {
            CAPTURE(angle);
            for (const std::uint32_t seed : {1u, 2u, 3u}) {
                const CrashWreck c = crash_wreck(id, angle, 40.0f, kAllParts, seed);
                CHECK(plates(c.wreck.blocks) == 0);
                for (const WreckBit& bit : c.bits) {
                    CHECK(plates(bit.blocks) == 0); // the torn-off parts among them
                }
            }
        }
    }
}
