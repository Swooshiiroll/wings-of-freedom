// Menus by pad (design/controller.md, Menus; #320): the repeat while held, the stick's half
// travel, what each button means, and directions held as a menu comes up.
#include <array>
#include <cstdint>
#include <vector>

#include <doctest/doctest.h>

#include "core/hangar.hpp"
#include "core/menu_nav.hpp"
#include "core/planes.hpp"

using namespace wof;

namespace {

std::uint32_t bit(PadButton b) {
    return 1u << static_cast<unsigned>(b);
}

// The steps a direction held for `seconds` gives, a frame every `dt`.
int steps_over(float seconds, float dt) {
    RepeatTimer t;
    int steps = t.update(true, 0.0f);
    for (float at = 0.0f; at + dt <= seconds + 1e-6f; at += dt) {
        steps += t.update(true, dt);
    }
    return steps;
}

} // namespace

TEST_CASE("A held direction steps once, then after 0.4 s every 0.1 s") {
    RepeatTimer t;
    CHECK(t.update(true, 0.0f) == 1); // the press
    CHECK(t.update(true, 0.39f) == 0);
    CHECK(t.update(true, 0.01f) == 1); // 0.4 s
    CHECK(t.update(true, 0.05f) == 0);
    CHECK(t.update(true, 0.05f) == 1); // 0.5 s
    CHECK(t.update(true, 0.1f) == 1);  // 0.6 s
    CHECK(t.update(false, 0.1f) == 0); // let go
    CHECK(t.update(true, 0.0f) == 1);  // a new press steps at once
    // The same at any frame rate: a second held is the press and seven repeats (0.4 .. 1.0 s).
    CHECK(steps_over(1.0f, 1.0f / 60.0f) == 8);
    CHECK(steps_over(1.0f, 1.0f / 240.0f) == 8);
    CHECK(steps_over(1.0f, 0.05f) == 8);
    // A long frame catches up.
    RepeatTimer slow;
    (void)slow.update(true, 0.0f);
    CHECK(slow.update(true, 0.65f) == 3); // 0.4, 0.5 and 0.6 s
}

TEST_CASE("The stick moves in menus past half its travel; the D-pad always") {
    PadState pad;
    pad.left_y = -0.5f;
    CHECK_FALSE(pad_dir_held(pad, NavKey::Up));
    pad.left_y = -0.51f;
    CHECK(pad_dir_held(pad, NavKey::Up));
    CHECK_FALSE(pad_dir_held(pad, NavKey::Down));
    pad = PadState{};
    pad.left_x = 0.8f;
    CHECK(pad_dir_held(pad, NavKey::Right));
    CHECK_FALSE(pad_dir_held(pad, NavKey::Left));
    pad = PadState{};
    pad.press(PadButton::DpadLeft);
    CHECK(pad_dir_held(pad, NavKey::Left));
    pad = PadState{};
    pad.left_y = 0.9f;
    CHECK(pad_dir_held(pad, NavKey::Down));
}

TEST_CASE("Each pad button's menu job; buttons never repeat") {
    PadNav nav;
    PadState held;
    held.press(PadButton::A);
    // Pressed this frame: Select. Still held next frame: nothing more.
    CHECK(pad_nav(nav, held, bit(PadButton::A), 0.0f) == std::vector<NavKey>{NavKey::Select});
    CHECK(pad_nav(nav, held, 0u, 1.0f).empty());
    const std::uint32_t all = bit(PadButton::B) | bit(PadButton::X) | bit(PadButton::LeftTrigger) |
                              bit(PadButton::RightTrigger) | bit(PadButton::LeftShoulder) |
                              bit(PadButton::RightShoulder);
    CHECK(pad_nav(nav, PadState{}, all, 0.0f) ==
          std::vector<NavKey>{NavKey::Back, NavKey::Clear, NavKey::PrevNation, NavKey::NextNation,
                              NavKey::PrevPage, NavKey::NextPage});
    // Y, Select (Back), Start and the stick clicks have no menu job.
    CHECK(pad_nav(nav, PadState{},
                  bit(PadButton::Y) | bit(PadButton::Back) | bit(PadButton::Start) |
                      bit(PadButton::LeftStick) | bit(PadButton::RightStick),
                  0.0f)
              .empty());
}

TEST_CASE("Pad directions repeat while held, and a D-pad tap within a frame still counts") {
    PadNav nav;
    PadState down;
    down.press(PadButton::DpadDown);
    CHECK(pad_nav(nav, down, bit(PadButton::DpadDown), 0.0f) == std::vector<NavKey>{NavKey::Down});
    CHECK(pad_nav(nav, down, 0u, 0.3f).empty());
    CHECK(pad_nav(nav, down, 0u, 0.1f) == std::vector<NavKey>{NavKey::Down}); // 0.4 s
    CHECK(pad_nav(nav, PadState{}, 0u, 0.1f).empty());                        // let go
    // Pressed and let go between two frames.
    CHECK(pad_nav(nav, PadState{}, bit(PadButton::DpadUp), 0.016f) ==
          std::vector<NavKey>{NavKey::Up});
}

TEST_CASE("A stick held as a menu comes up waits to be let go") {
    PadState pushed;
    pushed.left_y = -1.0f; // diving when Start opened the pause menu
    PadNav nav;
    nav_hold_off(nav, pushed);
    CHECK(pad_nav(nav, pushed, 0u, 0.0f).empty());
    CHECK(pad_nav(nav, pushed, 0u, 1.0f).empty()); // no running down the menu
    CHECK(pad_nav(nav, PadState{}, 0u, 0.1f).empty());
    CHECK(pad_nav(nav, pushed, 0u, 0.0f) == std::vector<NavKey>{NavKey::Up}); // pushed again
    // Buttons aren't held off: they count when pressed, not while held.
    PadNav fresh;
    PadState a;
    a.press(PadButton::A);
    nav_hold_off(fresh, a);
    CHECK(pad_nav(fresh, a, bit(PadButton::A), 0.0f) == std::vector<NavKey>{NavKey::Select});
}

TEST_CASE("The bumpers step the plane screen's era pages from anywhere on it") {
    Hangar h = hangar_on(fighter_line(Nation::US), 0);
    REQUIRE(line_pages(h.line).size() == 3);
    CHECK(h.page == 0);
    hangar_page_step(h, 1);
    CHECK(h.page == 1);
    CHECK(h.row == kHangarPage); // as Right on the page tab
    hangar_page_step(h, 1);
    CHECK(h.page == 2);
    hangar_page_step(h, 1);
    CHECK(h.page == 0); // round again
    hangar_page_step(h, -1);
    CHECK(h.page == 2);
    // A line with one page: nothing.
    static constexpr std::array<PlaneId, 1> kOne = {PlaneId::P12E};
    Hangar one = hangar_on(FighterLine{kOne}, 0);
    one.row = 0;
    hangar_page_step(one, 1);
    CHECK(one.page == 0);
    CHECK(one.row == 0);
}

TEST_CASE("A diagonal push on the stick moves one way: its stronger axis") {
    PadState pad;
    pad.left_x = 0.7f;
    pad.left_y = 0.6f; // more right than down
    CHECK(pad_dir_held(pad, NavKey::Right));
    CHECK_FALSE(pad_dir_held(pad, NavKey::Down));
    pad.left_y = 0.8f; // now more down
    CHECK(pad_dir_held(pad, NavKey::Down));
    CHECK_FALSE(pad_dir_held(pad, NavKey::Right));
    pad.left_x = -0.7f;
    pad.left_y = -0.7f; // even: up wins
    CHECK(pad_dir_held(pad, NavKey::Up));
    CHECK_FALSE(pad_dir_held(pad, NavKey::Left));
    // Running down a page with the stick a little off: only Down repeats.
    PadNav nav;
    PadState angled;
    angled.left_x = 0.55f;
    angled.left_y = 0.85f;
    CHECK(pad_nav(nav, angled, 0u, 0.0f) == std::vector<NavKey>{NavKey::Down});
    CHECK(pad_nav(nav, angled, 0u, 0.4f) == std::vector<NavKey>{NavKey::Down});
    // The D-pad still gives both when both are held.
    PadNav both;
    PadState corner;
    corner.press(PadButton::DpadDown);
    corner.press(PadButton::DpadRight);
    CHECK(pad_nav(both, corner, 0u, 0.0f) == std::vector<NavKey>{NavKey::Down, NavKey::Right});
}

TEST_CASE("A direction held off as a menu comes up doesn't stop another") {
    PadState up;
    up.press(PadButton::DpadUp);
    PadNav nav;
    nav_hold_off(nav, up);
    PadState both = up;
    both.press(PadButton::DpadLeft);
    CHECK(pad_nav(nav, both, bit(PadButton::DpadLeft), 0.0f) == std::vector<NavKey>{NavKey::Left});
    CHECK(pad_nav(nav, both, 0u, 0.4f) == std::vector<NavKey>{NavKey::Left}); // Up still waits
}

TEST_CASE("A pad button that closes a menu isn't a flight input until it's let go") {
    const std::uint32_t b = bit(PadButton::B);
    PadGate gate;
    // In the pause menu, B resumes (it's Back): pressed this frame and still held.
    gate.begin(b);
    gate.settle(false, b, b);    // the menu closed this frame
    CHECK(gate.flight(b) == 0u); // not Next target as well
    // Still held next frame: still not.
    gate.begin(b);
    gate.settle(false, b, 0u);
    CHECK(gate.flight(b) == 0u);
    // Let go, then pressed again in flight: it's a flight press.
    gate.begin(0u);
    gate.settle(false, 0u, 0u);
    gate.begin(b);
    gate.settle(false, b, b);
    CHECK(gate.flight(b) == b);
    // A tapped so fast it's up again by the frame the menu closes (A on Fly): held off for
    // that frame.
    const std::uint32_t a = bit(PadButton::A);
    PadGate fly;
    fly.begin(0u);
    fly.settle(false, 0u, a);
    CHECK(fly.flight(a) == 0u);
    fly.begin(0u); // and free once the frame is past
    CHECK(fly.flight(a) == a);
    // A menu opening blocks nothing; in a menu, nothing is flight input anyway.
    PadGate open;
    open.was_busy = false;
    open.begin(a);
    open.settle(true, a, a);
    CHECK(open.blocked == 0u);
}

TEST_CASE(
    "A menu that takes over from flight takes no click until the pointer clearly moves (#445)") {
    ClickWait wait;
    CHECK_FALSE(wait.on);
    wait.start(300.0f, 200.0f);
    REQUIRE(wait.on);
    // Nudges from clicking, there and back, however many: never clearly moved.
    for (int i = 0; i < 20; ++i) {
        wait.moved(i % 2 == 0 ? 305.0f : 298.0f, i % 3 == 0 ? 204.0f : 197.0f);
    }
    CHECK(wait.on);
    wait.moved(311.0f, 200.0f); // 11 pixels from where it was
    CHECK(wait.on);
    wait.moved(312.0f, 200.0f); // 12
    CHECK_FALSE(wait.on);
    wait.moved(300.0f, 200.0f); // and moving back doesn't bring the wait back
    CHECK_FALSE(wait.on);
    wait.start(10.0f, 10.0f);
    wait.moved(19.0f, 19.0f); // on a slant
    CHECK_FALSE(wait.on);
    wait.start(10.0f, 10.0f);
    wait.stop(); // flying again
    CHECK_FALSE(wait.on);
}

TEST_CASE("The pad's code: with Select held, and a wrong press or letting go starts it over") {
    const auto bit = [](PadButton b) { return 1u << static_cast<unsigned>(b); };
    const std::array<PadButton, 8> code{PadButton::RightTrigger,  PadButton::A,
                                        PadButton::LeftStick,     PadButton::B,
                                        PadButton::LeftShoulder,  PadButton::LeftShoulder,
                                        PadButton::RightShoulder, PadButton::DpadUp};
    const std::uint32_t select = bit(PadButton::Back);
    const auto type = [&](PadCode& c, std::size_t from, std::size_t to) {
        bool done = false;
        for (std::size_t i = from; i < to; ++i) {
            done = c.feed(select | bit(code[i]), bit(code[i]));
            CHECK_FALSE(c.feed(select, 0u)); // between presses
        }
        return done;
    };
    PadCode c;
    CHECK(type(c, 0, code.size()));
    CHECK_FALSE(type(c, 0, 4));
    (void)c.feed(select, bit(PadButton::Y)); // wrong
    CHECK_FALSE(type(c, 4, code.size()));
    CHECK_FALSE(type(c, 0, 4));
    (void)c.feed(0u, 0u); // Select let go
    CHECK_FALSE(type(c, 4, code.size()));
    CHECK(type(c, 0, code.size()));
}

TEST_CASE("The pad's XF-77 Starling code is the Konami sequence, with Select held") {
    const auto bit = [](PadButton b) { return 1u << static_cast<unsigned>(b); };
    const std::uint32_t select = bit(PadButton::Back);
    PadCode c(kPadCodeXwing);
    for (std::size_t i = 0; i < kPadCodeXwing.size(); ++i) {
        const bool done = c.feed(select | bit(kPadCodeXwing[i]), bit(kPadCodeXwing[i]));
        CHECK(done == (i + 1 == kPadCodeXwing.size()));
        CHECK_FALSE(c.feed(select, 0u));
    }
    // The F-22A's code doesn't complete it; letting Select go starts it over.
    PadCode wrong(kPadCodeXwing);
    for (const PadButton b : kPadCodeRaptor) {
        CHECK_FALSE(wrong.feed(select | bit(b), bit(b)));
    }
    CHECK_FALSE(wrong.feed(0u, 0u));
    CHECK(wrong.step == 0);
    // Nor does the XF-77 Starling's sequence complete the default (F-22A) code.
    PadCode raptor;
    for (const PadButton b : kPadCodeXwing) {
        CHECK_FALSE(raptor.feed(select | bit(b), bit(b)));
    }
}
