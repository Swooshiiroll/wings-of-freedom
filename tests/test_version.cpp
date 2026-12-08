#include <compare>

#include <doctest/doctest.h>

#include "core/version.hpp"

using namespace wof;

namespace {

Version v(const char* text) {
    Version out;
    REQUIRE(parse_version(text, out));
    return out;
}

} // namespace

TEST_CASE("Release tags read as versions, with or without the v") {
    CHECK(v("v0.1.0") == Version{0, 1, 0, BuildStage::Release, 0});
    CHECK(v("0.1.0-pre.72") == Version{0, 1, 0, BuildStage::Pre, 72});
    CHECK(v("v0.1.0-pre") == Version{0, 1, 0, BuildStage::Pre, 1}); // the first test build
    CHECK(v("0.1.0-alpha.3") == Version{0, 1, 0, BuildStage::Alpha, 3});
    CHECK(v("0.1.1-dev") == Version{0, 1, 1, BuildStage::Dev, 0});
    CHECK(v("12.34.56") == Version{12, 34, 56, BuildStage::Release, 0});
}

TEST_CASE("Anything else isn't a version, and leaves it alone") {
    Version out{9, 9, 9, BuildStage::Pre, 9};
    for (const char* bad :
         {"", "v", "0.1", "0.1.0.0", "0.1.x", "0.1.0-", "0.1.0-beta.1", "0.1.0-pre.", "0.1.0-pre.0",
          "0.1.0-pre.-1", "0.1.0-dev.2", "-0.1.0", "0.1.0 ", "1234567890.0.0"}) {
        CAPTURE(bad);
        CHECK_FALSE(parse_version(bad, out));
    }
    CHECK(out == Version{9, 9, 9, BuildStage::Pre, 9});
}

TEST_CASE("A version writes back as it reads, without the v") {
    for (const char* text : {"0.1.0", "0.1.0-pre.72", "0.1.0-alpha.3", "0.2.0-dev"}) {
        CHECK(version_text(v(text)) == text);
    }
    CHECK(version_text(v("v0.1.0-pre")) == "0.1.0-pre.1");
}

TEST_CASE("Versions order from the oldest test build to the newest release") {
    const char* order[] = {"0.1.0-alpha.1", "0.1.0-alpha.9", "0.1.0-pre",   "0.1.0-pre.2",
                           "0.1.0-pre.72",  "0.1.0-pre.100", "0.1.0-dev",   "0.1.0",
                           "0.1.1-pre.1",   "0.1.1",         "0.2.0-pre.3", "0.2.0",
                           "0.10.0",        "1.0.0"};
    for (std::size_t i = 0; i + 1 < std::size(order); ++i) {
        CAPTURE(order[i]);
        CHECK(std::is_lt(compare_versions(v(order[i]), v(order[i + 1]))));
        CHECK(std::is_gt(compare_versions(v(order[i + 1]), v(order[i]))));
        CHECK(std::is_eq(compare_versions(v(order[i]), v(order[i]))));
    }
    CHECK(is_test_build(v("0.1.0-pre.4")));
    CHECK(is_test_build(v("0.1.0-alpha.4")));
    CHECK_FALSE(is_test_build(v("0.1.0")));
    CHECK_FALSE(is_test_build(v("0.1.0-dev")));
}
