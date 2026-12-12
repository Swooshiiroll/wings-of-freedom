#pragma once

#include <cstdint>

namespace wof {

// The buttons. The first fifteen are in SDL's order (SDL_GamepadButton); the triggers are buttons
// too, once past half their travel.
enum class PadButton : std::uint8_t {
    A, // bottom face button: Cross
    B, // right: Circle
    X, // left: Square
    Y, // top: Triangle
    Back,
    Guide,
    Start,
    LeftStick,
    RightStick,
    LeftShoulder,
    RightShoulder,
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,
    LeftTrigger,
    RightTrigger,
};
inline constexpr int kPadButtons = 17;

} // namespace wof
