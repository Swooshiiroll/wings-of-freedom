#include <doctest/doctest.h>

#include <string>

#include "core/launcher_state.hpp"

using namespace wof;

TEST_CASE("launcher.txt reads back what it writes") {
    const LauncherState s{{false, true, true}, "v0.1.0-1", true, -2};
    LauncherState back;
    std::string errors;
    CHECK(from_launcher_state(to_launcher_state(s), back, errors));
    CHECK(errors.empty());
    CHECK(back == s);
    // The defaults too: STABLE ticked, FIX and TEST not, nothing played yet.
    CHECK(LauncherState{}.shown == ShownTypes{true, false, false});
    LauncherState fresh{{false, true, true}, "x", true, 3};
    CHECK(from_launcher_state(to_launcher_state(LauncherState{}), fresh, errors));
    CHECK(fresh == LauncherState{});
}

TEST_CASE("An older launcher.txt, with show_test alone, keeps STABLE on and FIX off (#386)") {
    LauncherState s;
    std::string errors;
    CHECK(from_launcher_state("show_test = 1\nlast_played = v0.1.0\nfullscreen = 0\n"
                              "text_size = 0\n",
                              s, errors));
    CHECK(errors.empty());
    CHECK(s.shown == ShownTypes{true, false, true});
}

TEST_CASE("launcher.txt's mistakes are listed by line and skipped") {
    LauncherState s{{true, false, false}, "v0.1.0-pre.77", false, 1};
    std::string errors;
    CHECK_FALSE(from_launcher_state("show_test = 1\nfullscreen = yes\nlast_played = latest\n"
                                    "colour = blue\nnonsense\ntext_size = 99\n",
                                    s, errors));
    CHECK(s.text_size == 1); // kept: out of range
    CHECK(s.shown.test);
    CHECK_FALSE(s.fullscreen);               // kept
    CHECK(s.last_played == "v0.1.0-pre.77"); // kept
    CHECK(errors.find("line 2") != std::string::npos);
    CHECK(errors.find("line 3") != std::string::npos);
    CHECK(errors.find("line 4: unknown key colour") != std::string::npos);
    CHECK(errors.find("line 5") != std::string::npos);
    CHECK(errors.find("line 6: bad value for text_size") != std::string::npos);
}
