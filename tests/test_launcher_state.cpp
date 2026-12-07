#include <doctest/doctest.h>

#include <string>

#include "core/launcher_state.hpp"

using namespace wof;

TEST_CASE("launcher.txt reads back what it writes") {
    const LauncherState s{true, "v0.1.0-pre.81", true};
    LauncherState back;
    std::string errors;
    CHECK(from_launcher_state(to_launcher_state(s), back, errors));
    CHECK(errors.empty());
    CHECK(back == s);
    // The defaults too: nothing played yet.
    LauncherState fresh{true, "x", true};
    CHECK(from_launcher_state(to_launcher_state(LauncherState{}), fresh, errors));
    CHECK(fresh == LauncherState{});
}

TEST_CASE("launcher.txt's mistakes are listed by line and skipped") {
    LauncherState s{false, "v0.1.0-pre.77", false};
    std::string errors;
    CHECK_FALSE(from_launcher_state("show_test = 1\nfullscreen = yes\nlast_played = latest\n"
                                    "colour = blue\nnonsense\n",
                                    s, errors));
    CHECK(s.show_test);
    CHECK_FALSE(s.fullscreen);               // kept
    CHECK(s.last_played == "v0.1.0-pre.77"); // kept
    CHECK(errors.find("line 2") != std::string::npos);
    CHECK(errors.find("line 3") != std::string::npos);
    CHECK(errors.find("line 4: unknown key colour") != std::string::npos);
    CHECK(errors.find("line 5") != std::string::npos);
}
