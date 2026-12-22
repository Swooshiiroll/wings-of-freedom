#include "core/look.hpp"

#include <cstddef>
#include <ostream>
#include <string_view>
#include <vector>

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/planes.hpp"

using namespace wof;

namespace {

// Every plane, by its id.
std::vector<PlaneId> every_plane() {
    std::vector<PlaneId> out;
    for (int i = 0; i < kPlaneTypes; ++i) {
        out.push_back(static_cast<PlaneId>(i));
    }
    return out;
}

// A look's name is drawn in the game's 3x5 letters (core/pixel_font): capitals, digits, spaces and
// the punctuation the font has. Anything else would draw blank.
bool printable(std::string_view name) {
    for (const char c : name) {
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                        std::string_view(" !%()+,-./:").find(c) != std::string_view::npos;
        if (!ok) {
            return false;
        }
    }
    return true;
}

// Every block's colour, in order.
std::vector<Rgb8> colours(const std::vector<Block>& m) {
    std::vector<Rgb8> out;
    for (const Block& b : m) {
        out.push_back(b.colour);
    }
    return out;
}

// The model's structure: its blocks that aren't paint, in order.
std::vector<const Block*> structure(const std::vector<Block>& m) {
    std::vector<const Block*> out;
    for (const Block& b : m) {
        if (!b.detail && !b.plate) {
            out.push_back(&b);
        }
    }
    return out;
}

// The checks every line's looks pass (#290, design/paint_unlocks.md): each fighter of `nation`
// has an Ace and a Tour Complete look, each named and dated, each paint only.
void check_line(Nation nation) {
    int fighters = 0;
    for (const PlaneId id : every_plane()) {
        const PlaneType& t = plane_type(id);
        if (t.nation != nation || !has_looks(id)) {
            continue;
        }
        ++fighters;
        const std::vector<Block> plain = airframe_model(t.model);
        std::vector<std::vector<Block>> looks;
        for (const Look look : {Look::Ace, Look::Tour}) {
            CAPTURE(t.name);
            CAPTURE(static_cast<int>(look));
            const LookInfo info = look_info(id, look);
            CHECK_FALSE(info.name.empty());
            CHECK(info.name.size() <= static_cast<std::size_t>(kLookNameMax));
            CHECK(printable(info.name));
            CHECK(info.name != "PLAIN");
            CHECK(info.year >= 1930);
            CHECK(info.year <= 1955); // the TT.5 target tug is a post-war scheme (1948)
            const std::vector<Block> m = airframe_model(t.model, look);
            // It's a different look...
            CHECK((m.size() != plain.size() || colours(m) != colours(plain)));
            // ...in paint only: the same structure, block for block, where it was.
            const auto mine = structure(m);
            const auto theirs = structure(plain);
            REQUIRE(mine.size() == theirs.size());
            bool same = true;
            int spinners = 0;
            for (std::size_t i = 0; i < mine.size(); ++i) {
                same = same && mine[i]->corners == theirs[i]->corners &&
                       mine[i]->part == theirs[i]->part && mine[i]->spinner == theirs[i]->spinner;
                spinners += mine[i]->spinner ? 1 : 0;
            }
            CHECK(same);
            CHECK(spinners > 0); // its spinner (or hub) is still marked
            // Flying, it wears insignia, as every fighter does (#294).
            CHECK(plane_model(t.model, look).size() > m.size());
            looks.push_back(m);
        }
        CHECK(colours(looks[0]) != colours(looks[1])); // Ace and Tour Complete differ
    }
    CHECK(fighters == 12);
}

} // namespace

TEST_CASE("The plain look is every plane's, named PLAIN, and the default") {
    for (const PlaneId id : every_plane()) {
        CAPTURE(plane_type(id).name);
        CHECK(look_info(id, Look::Plain).name == "PLAIN");
        const ModelId model = plane_type(id).model;
        CHECK(colours(plane_model(model, Look::Plain)) == colours(plane_model(model)));
    }
}

TEST_CASE("Only the fighters of the lines have looks: not the bombers or the secret plane") {
    for (const PlaneId id : every_plane()) {
        const PlaneType& t = plane_type(id);
        if (line_step(id) >= 0) {
            continue;
        }
        CAPTURE(t.name);
        CHECK_FALSE(has_looks(id));
        for (const Look look : {Look::Ace, Look::Tour}) {
            CHECK(look_info(id, look).name.empty());
            CHECK(colours(plane_model(t.model, look)) == colours(plane_model(t.model)));
        }
    }
}

TEST_CASE("US looks: every fighter's Ace and Tour Complete look, named, dated, paint only (#290)") {
    check_line(Nation::US);
}

TEST_CASE("German looks: every fighter's Experte and Tour Complete look, named, dated, paint only "
          "(#290)") {
    check_line(Nation::Germany);
}

TEST_CASE("UK looks: every fighter's Ace and Tour Complete look, named, dated, paint only (#290)") {
    check_line(Nation::UK);
}

TEST_CASE("Japan's looks: every fighter's Ace and Tour Complete look, named, dated, paint only") {
    check_line(Nation::Japan);
}
