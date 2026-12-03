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

bool same_blocks(const std::vector<Block>& a, const std::vector<Block>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!(a[i].colour == b[i].colour) || a[i].part != b[i].part) {
            return false;
        }
        for (std::size_t k = 0; k < 8; ++k) {
            const Vec3 p = a[i].corners[k];
            const Vec3 q = b[i].corners[k];
            if (p.x != q.x || p.y != q.y || p.z != q.z) {
                return false;
            }
        }
    }
    return true;
}

bool has_part(const Wreck& w, Part p) {
    return std::any_of(w.blocks.begin(), w.blocks.end(),
                       [p](const Block& b) { return b.part == p; });
}

float top_of(const std::vector<Block>& blocks) {
    float top = 0.0f;
    for (const Block& b : blocks) {
        for (const Vec3& c : b.corners) {
            top = std::max(top, c.z);
        }
    }
    return top;
}

// The highest and lowest corner of the blocks of one part.
struct Span {
    float lo = 1e9f;
    float hi = -1e9f;
};
Span part_span(const Wreck& w, Part p) {
    Span s;
    for (const Block& b : w.blocks) {
        if (b.part != p) {
            continue;
        }
        for (const Vec3& c : b.corners) {
            s.lo = std::min(s.lo, c.z);
            s.hi = std::max(s.hi, c.z);
        }
    }
    return s;
}

float far_of(const std::vector<WreckBit>& bits) {
    float most = 0.0f;
    for (const WreckBit& b : bits) {
        most = std::max(most, std::sqrt(b.dx * b.dx + b.dy * b.dy));
    }
    return most;
}

int lum(Rgb8 c) {
    return c.r + c.g + c.b;
}

std::vector<WreckBit> bits_at(PlaneId id, float angle, std::uint32_t seed, float heading = 120.0f) {
    const PlaneType& t = plane_type(id);
    return wreck_bits(plane_model(t.model), t.jet, wreck_look(angle), angle, heading, seed);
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

TEST_CASE("A wreck lies on the ground, nothing of it below, drawn turned to its heading") {
    for (const PlaneId id : kShown) {
        for (const WreckLook look : kAllLooks) {
            for (const std::uint32_t seed : {1u, 77u}) {
                const Wreck w = wreck_of(id, look, kAllParts, seed);
                REQUIRE(!w.blocks.empty());
                CHECK(w.look == look);
                float low = 1e9f;
                for (const Block& b : w.blocks) {
                    for (const Vec3& c : b.corners) {
                        low = std::min(low, c.z);
                    }
                }
                CHECK(low >= 0.0f);
                CHECK(low < 0.01f); // and it touches it
            }
        }
    }
    const Pose p = wreck_pose(123.0f);
    CHECK(p.heading_deg == 123.0f);
    CHECK(p.pitch_deg == 0.0f);
    CHECK(p.bank_deg == 0.0f);
}

TEST_CASE("A steep wreck has its nose lowest, buried, and its tail highest") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        for (const std::uint32_t seed : {3u, 40u, 999u}) {
            const Wreck w = wreck_of(id, WreckLook::Steep, kAllParts, seed);
            const Span tail = part_span(w, Part::Tail);
            REQUIRE(tail.hi > 0.0f);
            // The tail reaches highest of everything.
            CHECK(tail.hi == doctest::Approx(top_of(w.blocks)));
            // The engines, where the nose went in, are lower than any of the tail.
            REQUIRE(w.fires >= 1);
            for (int i = 0; i < w.fires; ++i) {
                CHECK(w.fire[static_cast<std::size_t>(i)].z < tail.lo);
            }
            // A single's nose is in the ground.
            if (plane_type(id).engines == 1) {
                CHECK(w.fire[0].z < 0.0f);
            }
        }
    }
}

TEST_CASE("The looks differ: the tail stands highest in Steep, low in Middle, flattest Shallow") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        const Wreck steep = wreck_of(id, WreckLook::Steep, kAllParts, 5);
        const Wreck middle = wreck_of(id, WreckLook::Middle, kAllParts, 5);
        const Wreck shallow = wreck_of(id, WreckLook::Shallow, kAllParts, 5);
        CHECK(part_span(middle, Part::Tail).hi < part_span(steep, Part::Tail).hi * 0.6f);
        CHECK(top_of(shallow.blocks) < top_of(steep.blocks) * 0.6f);
        // Middle: the nose dug in, the engine's middle at or below the ground on a single.
        if (plane_type(id).engines == 1) {
            CHECK(middle.fire[0].z < 0.5f);
            CHECK(shallow.fire[0].z > 0.0f); // on its belly, the nose is out
        }
    }
}

TEST_CASE("Shallow and Middle wrecks of a propeller plane show bent blades; a jet has none") {
    const auto blades = [](const Wreck& w) {
        return std::count_if(w.blocks.begin(), w.blocks.end(), [](const Block& b) {
            return b.detail && (b.part == Part::Engine || b.part == Part::Engine2) &&
                   b.colour == kBladeColour;
        });
    };
    CHECK(blades(wreck_of(PlaneId::P26A, WreckLook::Shallow, kAllParts, 2)) >= 3);
    CHECK(blades(wreck_of(PlaneId::B10B, WreckLook::Shallow, kAllParts, 2)) >= 6); // both engines
    CHECK(blades(wreck_of(PlaneId::P26A, WreckLook::Steep, kAllParts, 2)) == 0);
    CHECK(blades(wreck_of(PlaneId::F22A, WreckLook::Shallow, kAllParts, 2)) == 0);
}

TEST_CASE("Parts lost in the air are missing from the wreck; a twin keeps both engines") {
    const std::uint32_t no_left = kAllParts & ~part_bit(Part::LeftWing);
    const std::uint32_t no_right = kAllParts & ~part_bit(Part::RightWing);
    const std::uint32_t no_tail = kAllParts & ~part_bit(Part::Tail);
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        for (const WreckLook look : kAllLooks) {
            const Wreck whole = wreck_of(id, look, kAllParts, 8);
            CHECK(has_part(whole, Part::LeftWing));
            CHECK(has_part(whole, Part::RightWing));
            CHECK(has_part(whole, Part::Tail));
            const Wreck left = wreck_of(id, look, no_left, 8);
            CHECK(!has_part(left, Part::LeftWing));
            CHECK(has_part(left, Part::RightWing));
            const Wreck right = wreck_of(id, look, no_right, 8);
            CHECK(!has_part(right, Part::RightWing));
            CHECK(has_part(right, Part::LeftWing));
            const Wreck tail = wreck_of(id, look, no_tail, 8);
            CHECK(!has_part(tail, Part::Tail));
            if (plane_type(id).engines == 2 && look != WreckLook::Steep) {
                for (const Wreck* w : {&whole, &left, &right, &tail}) {
                    CHECK(has_part(*w, Part::Engine));
                    CHECK(has_part(*w, Part::Engine2));
                    CHECK(w->fires == 2);
                }
            }
        }
    }
    // A twin's engine stays even with its wing gone, lying on the ground.
    const Wreck w = wreck_of(PlaneId::B10B, WreckLook::Shallow, no_right, 4);
    CHECK(part_span(w, Part::Engine2).lo < 0.2f);
}

TEST_CASE("A wreck repeats from its seed, and another seed crumples it differently") {
    for (const PlaneId id : {PlaneId::P26A, PlaneId::He51B, PlaneId::He111B2}) {
        for (const WreckLook look : kAllLooks) {
            const Wreck a = wreck_of(id, look, kAllParts, 12345);
            const Wreck b = wreck_of(id, look, kAllParts, 12345);
            const Wreck c = wreck_of(id, look, kAllParts, 12346);
            CHECK(same_blocks(a.blocks, b.blocks));
            CHECK(!same_blocks(a.blocks, c.blocks));
        }
    }
}

TEST_CASE("The model itself is not changed, and the wreck keeps its paint") {
    const std::vector<Block> model = plane_model(ModelId::P36);
    const std::vector<Block> before = model;
    const Wreck w = crumple(model, WreckLook::Shallow, kAllParts, 6);
    CHECK(same_blocks(model, before));
    for (const Block& b : w.blocks) {
        const bool painted = std::any_of(model.begin(), model.end(),
                                         [&](const Block& m) { return m.colour == b.colour; });
        CHECK((painted || b.detail)); // the paint, or the propeller's blades
    }
}

TEST_CASE("Bits: none for Steep, a few close for Middle, a trail behind for Shallow") {
    for (const PlaneId id : kShown) {
        CAPTURE(static_cast<int>(id));
        for (std::uint32_t seed = 1; seed <= 12; ++seed) {
            CHECK(bits_at(id, 70.0f, seed).empty());
            CHECK(bits_at(id, 50.5f, seed).empty());
            const auto very = bits_at(id, 2.0f, seed);
            const auto shallow = bits_at(id, 18.0f, seed);
            const auto middle = bits_at(id, 35.0f, seed);
            const auto steepish = bits_at(id, 49.0f, seed);
            // More the shallower...
            CHECK(very.size() >= 8u);
            CHECK(very.size() <= 10u);
            const std::size_t flat = bits_at(id, 0.0f, seed).size();
            CHECK(flat >= 9u);
            CHECK(flat <= 10u);
            CHECK(very.size() > shallow.size());
            CHECK(shallow.size() > middle.size());
            CHECK(middle.size() >= steepish.size());
            CHECK(!steepish.empty());
            // ...and farther.
            const float length = model_length(plane_model(plane_type(id).model));
            CHECK(far_of(very) > far_of(shallow));
            CHECK(far_of(shallow) > far_of(middle));
            CHECK(far_of(very) > 2.0f * length);
            CHECK(far_of(very) <= 3.4f * length);
            CHECK(far_of(middle) <= 1.1f * length);
            // A shallow trail lies behind, opposite the heading (120 degrees: ahead is
            // east-south-east).
            const float fx = std::sin(120.0f * 3.14159265f / 180.0f);
            const float fy = std::cos(120.0f * 3.14159265f / 180.0f);
            for (const WreckBit& b : very) {
                CHECK(b.dx * fx + b.dy * fy < 0.0f);
            }
            // One or two big ones at most, and at least one in a shallow crash.
            const auto bigs = [](const std::vector<WreckBit>& v) {
                return std::count_if(v.begin(), v.end(),
                                     [](const WreckBit& b) { return big_bit(b.kind); });
            };
            CHECK(bigs(very) >= 1);
            CHECK(bigs(very) <= 2);
            CHECK(bigs(middle) <= 1);
        }
    }
}

TEST_CASE("Bits repeat from the seed, lie on the ground and wear the plane's colours") {
    const std::vector<Block> model = plane_model(ModelId::He111);
    const auto a = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 31);
    const auto b = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 31);
    const auto c = wreck_bits(model, false, WreckLook::Shallow, 4.0f, 200.0f, 32);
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
    for (const WreckBit& bit : a) {
        REQUIRE(!bit.blocks.empty());
        float low = 1e9f;
        for (const Block& k : bit.blocks) {
            for (const Vec3& p : k.corners) {
                low = std::min(low, p.z);
            }
        }
        CHECK(low == doctest::Approx(0.0f).epsilon(0.001));
        if (bit.kind == BitKind::Panel || bit.kind == BitKind::WingPiece) {
            const Rgb8 colour = bit.blocks.front().colour;
            CHECK(std::any_of(model.begin(), model.end(),
                              [&](const Block& m) { return m.colour == colour; }));
        }
    }
}

TEST_CASE("A jet's bits are panels, a tail fin and an intake lip: no propeller") {
    const std::vector<Block> jet = plane_model(ModelId::F22);
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
        for (const float angle : {1.0f, 12.0f, 30.0f}) {
            for (const WreckBit& b : wreck_bits(jet, true, wreck_look(angle), angle, 0.0f, seed)) {
                CHECK(b.kind != BitKind::Propeller);
                CHECK(b.kind != BitKind::Wheel);
                CHECK((b.kind == BitKind::Panel || b.kind == BitKind::TailFin ||
                       b.kind == BitKind::IntakeLip));
            }
        }
    }
    // A plane with its wheels down can lose one; the propeller only comes off when the nose digs
    // in.
    bool wheel = false;
    bool prop_shallow = false;
    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        for (const WreckBit& b : bits_at(PlaneId::P26A, 3.0f, seed)) {
            wheel = wheel || b.kind == BitKind::Wheel;
            prop_shallow = prop_shallow || b.kind == BitKind::Propeller;
        }
    }
    CHECK(wheel);
    CHECK(!prop_shallow);
}

TEST_CASE("Charring: 0 is the paint, it darkens steadily from the engines out, 1 a burnt shell") {
    for (const PlaneId id : {PlaneId::P36A, PlaneId::B10B, PlaneId::He51B}) {
        CAPTURE(static_cast<int>(id));
        const Wreck w = wreck_of(id, WreckLook::Shallow, kAllParts, 21);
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
        // Early on, the engines have caught and the tail hasn't.
        float engine_least = 1.0f;
        float engine_most = 0.0f;
        float tail_most = 0.0f;
        for (const Block& b : w.blocks) {
            const float k = block_char(w, b, 0.2f);
            if (b.part == Part::Engine || b.part == Part::Engine2) {
                engine_least = std::min(engine_least, k);
                engine_most = std::max(engine_most, k);
            }
            if (b.part == Part::Tail) {
                tail_most = std::max(tail_most, k);
            }
        }
        CHECK(engine_most > 0.25f);
        CHECK(tail_most == 0.0f);
        CHECK(engine_least >= tail_most);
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
