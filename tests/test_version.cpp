#include <compare>
#include <string>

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
    // A stable's fixes (#386).
    CHECK(v("v0.1.0-1") == Version{0, 1, 0, BuildStage::Fix, 1});
    CHECK(v("0.1.0-12") == Version{0, 1, 0, BuildStage::Fix, 12});
}

TEST_CASE("Anything else isn't a version, and leaves it alone") {
    Version out{9, 9, 9, BuildStage::Pre, 9};
    for (const char* bad : {"",
                            "v",
                            "0.1",
                            "0.1.0.0",
                            "0.1.x",
                            "0.1.0-",
                            "0.1.0-beta.1",
                            "0.1.0-pre.",
                            "0.1.0-pre.0",
                            "0.1.0-pre.-1",
                            "0.1.0-dev.2",
                            "-0.1.0",
                            "0.1.0 ",
                            "1234567890.0.0",
                            "0.1.0-0",
                            "0.1.0-01",
                            "0.1.0-1.2",
                            "0.1.0-1a",
                            "0.1.0-1-dev",
                            "0.1.0--1",
                            "0.1.0-1234567890"}) {
        CAPTURE(bad);
        CHECK_FALSE(parse_version(bad, out));
    }
    CHECK(out == Version{9, 9, 9, BuildStage::Pre, 9});
}

TEST_CASE("A version writes back as it reads, without the v") {
    for (const char* text :
         {"0.1.0", "0.1.0-pre.72", "0.1.0-alpha.3", "0.2.0-dev", "0.1.0-1", "0.1.0-12"}) {
        CHECK(version_text(v(text)) == text);
    }
    CHECK(version_text(v("v0.1.0-pre")) == "0.1.0-pre.1");
}

TEST_CASE("Versions order from the oldest test build to the newest release") {
    // A stable's fixes come after it and before the next version's test builds (#386).
    const char* order[] = {"0.1.0-alpha.1", "0.1.0-alpha.9", "0.1.0-pre",   "0.1.0-pre.2",
                           "0.1.0-pre.72",  "0.1.0-pre.100", "0.1.0-dev",   "0.1.0",
                           "0.1.0-1",       "0.1.0-2",       "0.1.0-10",    "0.1.1-pre.1",
                           "0.1.1",         "0.1.1-1",       "0.2.0-pre.3", "0.2.0",
                           "0.10.0",        "1.0.0"};
    for (std::size_t i = 0; i + 1 < std::size(order); ++i) {
        CAPTURE(order[i]);
        CHECK(std::is_lt(compare_versions(v(order[i]), v(order[i + 1]))));
        CHECK(std::is_gt(compare_versions(v(order[i + 1]), v(order[i]))));
        CHECK(std::is_eq(compare_versions(v(order[i]), v(order[i]))));
    }
}

TEST_CASE("Each version's release type: STABLE, FIX or TEST (#386)") {
    CHECK(release_type(v("0.1.0")) == ReleaseType::Stable);
    CHECK(release_type(v("0.1.0-1")) == ReleaseType::Fix);
    CHECK(release_type(v("0.1.1-pre.3")) == ReleaseType::Test);
    CHECK(release_type(v("0.1.0-alpha.2")) == ReleaseType::Test);
    CHECK(release_type(v("0.1.0-dev")) == ReleaseType::Test); // never released
    CHECK(std::string(release_type_name(ReleaseType::Stable)) == "STABLE");
    CHECK(std::string(release_type_name(ReleaseType::Fix)) == "FIX");
    CHECK(std::string(release_type_name(ReleaseType::Test)) == "TEST");
}

TEST_CASE("Multiplayer: the same build, or builds of the same stable, play together (#386)") {
    CHECK(play_together("0.1.0", "0.1.0"));
    CHECK(play_together("0.1.0", "0.1.0-1"));
    CHECK(play_together("0.1.0-2", "0.1.0-1"));
    CHECK(play_together("0.1.1-pre.3", "0.1.1-pre.3"));
    CHECK(play_together("0.1.1-dev", "0.1.1-dev"));
    CHECK_FALSE(play_together("0.1.1-pre.3", "0.1.1-pre.4"));
    CHECK_FALSE(play_together("0.1.0", "0.1.1"));
    CHECK_FALSE(play_together("0.1.0-1", "0.1.1-1"));
    CHECK_FALSE(play_together("0.1.1", "0.1.1-pre.3"));
    CHECK_FALSE(play_together("0.1.0", "0.1.0-dev"));
    CHECK_FALSE(play_together("", "0.1.0"));
}

TEST_CASE("Builds of the same stable: the stable itself and its fixes, nothing else") {
    CHECK(same_stable(v("0.1.0"), v("0.1.0-1")));
    CHECK(same_stable(v("0.1.0-1"), v("0.1.0-2")));
    CHECK(same_stable(v("0.1.0"), v("0.1.0")));
    CHECK_FALSE(same_stable(v("0.1.0"), v("0.1.1-1")));
    CHECK_FALSE(same_stable(v("0.1.0"), v("0.1.0-pre.3"))); // a test build before it
    CHECK_FALSE(same_stable(v("0.1.0"), v("0.1.0-dev")));
    CHECK_FALSE(same_stable(v("0.2.0-1"), v("0.1.0-1")));
}
