// One pad press arriving twice, as Steam's key and the pad's own (design/controller.md, One press,
// once): the key that echoes the pad is dropped, whichever comes first, and a real keyboard isn't.
#include <cstdint>

#include <doctest/doctest.h>

#include "core/pad_echo.hpp"

using namespace wof;

namespace {

constexpr std::uint64_t kMs = 1'000'000;

PadState with(PadButton b) {
    PadState p;
    p.press(b);
    return p;
}

PadState stick(float x, float y) {
    PadState p;
    p.left_x = x;
    p.left_y = y;
    return p;
}

// A pad seen at rest, a frame before 1 s.
PadEcho at_rest() {
    PadEcho e;
    e.see(PadState{}, 0, 984 * kMs);
    return e;
}

} // namespace

TEST_CASE("The key Steam types for a pad button is an echo, until it's let go") {
    PadEcho e = at_rest();
    e.see(with(PadButton::DpadDown), 0, 1000 * kMs);
    CHECK(e.key_down(EchoKey::Down, 1010 * kMs));
    CHECK(e.echoing(EchoKey::Down));
    CHECK_FALSE(e.spent(EchoKey::Down)); // the pad's own press still counts
    e.key_up(EchoKey::Down);
    CHECK_FALSE(e.echoing(EchoKey::Down));
}

TEST_CASE("Every button's key in Steam's desktop layouts") {
    struct Pair {
        PadButton button;
        EchoKey key;
    };
    for (const Pair p :
         {Pair{PadButton::A, EchoKey::Enter}, Pair{PadButton::B, EchoKey::Escape},
          Pair{PadButton::Start, EchoKey::Escape}, Pair{PadButton::Y, EchoKey::Space},
          Pair{PadButton::B, EchoKey::Space}, Pair{PadButton::Back, EchoKey::Tab},
          Pair{PadButton::LeftShoulder, EchoKey::LeftCtrl},
          Pair{PadButton::RightShoulder, EchoKey::LeftAlt},
          Pair{PadButton::RightStick, EchoKey::LeftShift}, Pair{PadButton::X, EchoKey::PageUp},
          Pair{PadButton::Y, EchoKey::PageDown}, Pair{PadButton::RightStick, EchoKey::LeftClick},
          Pair{PadButton::RightTrigger, EchoKey::LeftClick},
          Pair{PadButton::LeftTrigger, EchoKey::RightClick}, Pair{PadButton::DpadUp, EchoKey::Up},
          Pair{PadButton::DpadLeft, EchoKey::Left}, Pair{PadButton::DpadRight, EchoKey::Right}}) {
        CAPTURE(static_cast<int>(p.button));
        PadEcho e = at_rest();
        e.see(with(p.button), 0, 1000 * kMs);
        CHECK(e.key_down(p.key, 1010 * kMs));
        CHECK_FALSE(e.key_down(p.button == PadButton::DpadUp ? EchoKey::Down : EchoKey::Up,
                               1010 * kMs)); // another button's key is a real one
    }
}

TEST_CASE("The keyboard works alongside the pad") {
    PadEcho e = at_rest();
    CHECK_FALSE(e.key_down(EchoKey::Enter, 1000 * kMs)); // no pad press at all
    e.key_up(EchoKey::Enter);
    e.see(PadState{}, 0, 2000 * kMs);
    e.see(with(PadButton::A), 0, 2016 * kMs);
    CHECK_FALSE(e.spent(EchoKey::Enter)); // a second later, the pad's press is its own
    CHECK_FALSE(e.key_down(EchoKey::Enter, 2500 * kMs)); // and so is the key, A still held
    CHECK_FALSE(e.echoing(EchoKey::Enter));
}

TEST_CASE("Fast presses on the pad: each one's key is dropped") {
    PadEcho e = at_rest();
    std::uint64_t t = 1000 * kMs;
    for (int i = 0; i < 5; ++i) {
        e.see(with(PadButton::DpadDown), 0, t);
        CHECK(e.key_down(EchoKey::Down, t + 8 * kMs));
        e.see(PadState{}, 0, t + 40 * kMs);
        e.key_up(EchoKey::Down);
        CHECK_FALSE(e.spent(EchoKey::Down));
        t += 80 * kMs;
    }
}

TEST_CASE("The key first: the pad's press doesn't act again, the one after it does") {
    PadEcho e = at_rest();
    CHECK_FALSE(e.key_down(EchoKey::Enter, 990 * kMs)); // acts
    e.see(with(PadButton::A), 0, 1000 * kMs);
    CHECK(e.echoing(EchoKey::Enter)); // held on, it's the pad's now
    CHECK(e.spent(EchoKey::Enter));
    CHECK_FALSE(e.spent(EchoKey::Enter)); // once
    e.key_up(EchoKey::Enter);
    e.see(PadState{}, 0, 1050 * kMs);
    e.see(with(PadButton::A), 0, 1100 * kMs);
    CHECK_FALSE(e.spent(EchoKey::Enter));
}

TEST_CASE("A tap shorter than a frame has its echo too") {
    PadEcho e = at_rest();
    e.see(PadState{}, with(PadButton::A).buttons, 1000 * kMs);
    CHECK(e.key_down(EchoKey::Enter, 1005 * kMs));
    PadEcho first = at_rest();
    CHECK_FALSE(first.key_down(EchoKey::Enter, 995 * kMs));
    first.see(PadState{}, with(PadButton::A).buttons, 1000 * kMs);
    CHECK(first.spent(EchoKey::Enter));
}

TEST_CASE("A slow frame doesn't part a press from its echo") {
    PadEcho e = at_rest();
    e.see(PadState{}, 0, 1000 * kMs);
    e.see(with(PadButton::A), 0, 1700 * kMs); // pressed some time since 1000
    CHECK(e.key_down(EchoKey::Enter, 1100 * kMs));
}

TEST_CASE("The stick: Steam may count it sooner, and both ways at once") {
    PadEcho e = at_rest();
    e.see(stick(-0.25f, -0.35f), 0, 1000 * kMs); // short of the game's half travel
    CHECK(e.key_down(EchoKey::Up, 1010 * kMs));
    CHECK(e.key_down(EchoKey::Left, 1010 * kMs));
    CHECK_FALSE(e.key_down(EchoKey::Down, 1010 * kMs));

    // Rolled from up to the left: Left's key comes long after the stick first leaned that way.
    PadEcho roll = at_rest();
    roll.see(stick(-0.3f, -0.9f), 0, 1000 * kMs);
    roll.see(stick(-0.3f, -0.6f), 0, 1500 * kMs);
    CHECK(roll.key_down(EchoKey::Left, 1510 * kMs));
}

TEST_CASE("The stick pushed after its key acted: no second step") {
    PadEcho e = at_rest();
    e.see(stick(0.0f, 0.04f), 0, 1000 * kMs);
    CHECK_FALSE(e.key_down(EchoKey::Down, 1005 * kMs)); // moves the cursor
    e.see(stick(0.0f, 0.4f), 0, 1016 * kMs);
    e.see(stick(0.0f, 0.8f), 0, 1032 * kMs); // the game's own step is due here
    CHECK(e.echoing(EchoKey::Down));         // the key doesn't repeat as well
    CHECK(e.spent(EchoKey::Down));
    // Let go before the game counts it, nothing is owed to the next push.
    PadEcho back = at_rest();
    CHECK_FALSE(back.key_down(EchoKey::Down, 990 * kMs));
    back.see(stick(0.0f, 0.3f), 0, 1000 * kMs);
    back.see(PadState{}, 0, 1100 * kMs);
    CHECK_FALSE(back.spent(EchoKey::Down));
}

TEST_CASE("A gentle push: Steam's arrow is an echo long before the game counts the stick") {
    PadEcho e = at_rest();
    e.see(stick(-0.04f, 0.0f), 0, 1000 * kMs);
    e.see(stick(-0.08f, 0.0f), 0, 1200 * kMs);
    CHECK(e.key_down(EchoKey::Left, 1210 * kMs));
    e.see(stick(-0.15f, 0.0f), 0, 1500 * kMs); // held there, then pushed on much later
    e.see(stick(-0.6f, 0.0f), 0, 3000 * kMs);
    CHECK(e.echoing(EchoKey::Left));
    CHECK_FALSE(e.spent(EchoKey::Left)); // the game's own step still counts
}

TEST_CASE("A spent press doesn't stay owed") {
    const auto owed = [] {
        PadEcho e = at_rest();
        CHECK_FALSE(e.key_down(EchoKey::Down, 990 * kMs));
        e.see(stick(0.0f, 0.3f), 0, 1000 * kMs);
        return e;
    };
    PadEcho soon = owed();
    soon.see(stick(0.0f, 0.6f), 0, 1200 * kMs);
    CHECK(soon.spent(EchoKey::Down));
    PadEcho late = owed(); // resting there, not let go
    late.see(stick(0.0f, 0.6f), 0, 2500 * kMs);
    CHECK_FALSE(late.spent(EchoKey::Down));
    PadEcho menu = owed();
    menu.forget_spent();
    CHECK_FALSE(menu.spent(EchoKey::Down));
}

TEST_CASE("Where Steam's click is the one that counts, the trigger's press is spent") {
    PadState pull;
    pull.right_trigger = 0.3f;
    PadEcho e = at_rest();
    e.see(pull, 0, 1000 * kMs);
    e.key_acts(EchoKey::LeftClick, 1010 * kMs);
    CHECK_FALSE(e.echoing(EchoKey::LeftClick));
    pull.right_trigger = 0.8f;
    pull.press(PadButton::RightTrigger);
    e.see(pull, 0, 1016 * kMs);
    CHECK(e.spent(EchoKey::LeftClick));
    PadEcho first = at_rest(); // the click before the pad is seen to move
    first.key_acts(EchoKey::LeftClick, 990 * kMs);
    first.see(pull, 0, 1000 * kMs);
    CHECK(first.spent(EchoKey::LeftClick));
}

TEST_CASE("Another key in the same slow frame doesn't part a press from its echo") {
    PadEcho e = at_rest();
    e.see(PadState{}, 0, 1000 * kMs);
    const std::uint32_t tap = with(PadButton::Start).buttons; // tapped at 1020, let go by 1300
    e.see(PadState{}, tap, 1300 * kMs);
    CHECK_FALSE(e.key_down(EchoKey::Up, 1025 * kMs));
    e.see(PadState{}, tap, 1301 * kMs);
    CHECK(e.key_down(EchoKey::Escape, 1130 * kMs));
    e.see(PadState{}, tap, 1302 * kMs);
    CHECK_FALSE(e.spent(EchoKey::Escape)); // the pad's press still counts
}

TEST_CASE("Two quick taps in one slow frame: neither key acts") {
    PadEcho e = at_rest();
    e.see(PadState{}, 0, 1000 * kMs);
    e.new_frame(); // 400 ms long: Down tapped at 1020, A at 1080, both let go
    const std::uint32_t taps = with(PadButton::DpadDown).buttons | with(PadButton::A).buttons;
    e.see(PadState{}, taps, 1400 * kMs);
    CHECK(e.key_down(EchoKey::Down, 1030 * kMs));
    e.see(PadState{}, taps, 1401 * kMs);
    CHECK(e.key_down(EchoKey::Enter, 1090 * kMs));
    e.see(PadState{}, taps, 1402 * kMs);
    CHECK_FALSE(e.spent(EchoKey::Down)); // the pad's own presses still count
    CHECK_FALSE(e.spent(EchoKey::Enter));
}

TEST_CASE("The key first, in a frame that looks at the pad again: still spent") {
    PadEcho e = at_rest();
    CHECK_FALSE(e.key_down(EchoKey::Enter, 990 * kMs));
    e.new_frame();
    const std::uint32_t tap = with(PadButton::A).buttons;
    e.see(PadState{}, tap, 1000 * kMs); // for another key
    e.see(PadState{}, tap, 1001 * kMs); // the frame's own look
    CHECK(e.spent(EchoKey::Enter));
}

TEST_CASE("The same button tapped in one frame after another is new each time") {
    PadEcho e = at_rest();
    const std::uint32_t tap = with(PadButton::A).buttons;
    for (std::uint64_t t = 1000; t < 3000; t += 500) {
        e.new_frame();
        e.see(PadState{}, tap, t * kMs);
        CHECK(e.key_down(EchoKey::Enter, (t + 5) * kMs));
        e.key_up(EchoKey::Enter);
    }
}

TEST_CASE("The stick's arrow or the D-pad's: which one typed it") {
    PadEcho e = at_rest();
    e.see(stick(-0.8f, 0.0f), 0, 1000 * kMs);
    CHECK(e.key_down(EchoKey::Left, 1010 * kMs));
    CHECK(e.by_stick(EchoKey::Left)); // it may count as a press where the stick has no job
    CHECK(e.echoing(EchoKey::Left));  // but held on into flight, it's the stick's
    PadEcho d = at_rest();
    d.see(with(PadButton::DpadLeft), 0, 1000 * kMs);
    CHECK(d.key_down(EchoKey::Left, 1010 * kMs));
    CHECK_FALSE(d.by_stick(EchoKey::Left));
    PadEcho both = at_rest(); // a jittery stick, leaning the same way as the D-pad is pressed
    PadState p = with(PadButton::DpadLeft);
    p.left_x = -0.1f;
    both.see(p, 0, 1000 * kMs);
    p.left_x = -0.15f;
    both.see(p, 0, 1016 * kMs);
    CHECK(both.key_down(EchoKey::Left, 1020 * kMs));
    CHECK_FALSE(both.by_stick(EchoKey::Left));
}

TEST_CASE("A stick resting off centre leaves the arrow keys alone") {
    PadEcho e = at_rest();
    e.see(stick(0.0f, 0.3f), 0, 1000 * kMs);
    e.see(stick(0.0f, 0.31f), 0, 1500 * kMs);
    e.see(stick(0.0f, 0.29f), 0, 1516 * kMs);
    CHECK_FALSE(e.key_down(EchoKey::Down, 1520 * kMs));
}

TEST_CASE("A trigger's click is an echo before the game counts the trigger") {
    PadEcho e = at_rest();
    PadState p;
    p.right_trigger = 0.3f;
    e.see(p, 0, 1000 * kMs);
    CHECK(e.key_down(EchoKey::LeftClick, 1010 * kMs));
    CHECK_FALSE(e.key_down(EchoKey::RightClick, 1010 * kMs));
}
