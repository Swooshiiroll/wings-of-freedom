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
