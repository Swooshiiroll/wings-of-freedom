#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <cstdint>
#include <vector>

#include "core/controls.hpp"

namespace wof::game {

// The connected pads (design/controller.md). The first one connected is yours; others are ignored
// until the Controller page can choose.
class Gamepads {
  public:
    Gamepads() = default;
    Gamepads(const Gamepads&) = delete;
    Gamepads& operator=(const Gamepads&) = delete;
    ~Gamepads();

    // Pads coming and going, and your pad's button presses.
    void handle(const SDL_Event& e);
    // Your pad now: its sticks, and the buttons held (all zero with none).
    [[nodiscard]] PadState read() const;
    // The buttons pressed since the last call, even if let go again.
    [[nodiscard]] std::uint32_t take_pressed() noexcept;
    // True once after your pad is unplugged.
    [[nodiscard]] bool take_unplugged() noexcept;

  private:
    std::vector<SDL_Gamepad*> pads_;
    std::uint32_t pressed_ = 0;
    bool unplugged_ = false;
};

} // namespace wof::game
