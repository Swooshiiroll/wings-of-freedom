#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/controls.hpp"
#include "core/pad_family.hpp"

namespace wof::game {

// A or B pressed on a pad that isn't yours: the offer to use it, and its answer.
struct OtherPress {
    SDL_JoystickID id = 0;
    PadButton button = PadButton::A;
};

// The connected pads (design/controller.md). Yours is the one remembered by name, else the first
// one connected; others are ignored but for the offer.
class Gamepads {
  public:
    Gamepads() = default;
    Gamepads(const Gamepads&) = delete;
    Gamepads& operator=(const Gamepads&) = delete;
    ~Gamepads();

    // Pads coming and going, and button presses.
    void handle(const SDL_Event& e);
    // Your pad now: its sticks, and the buttons held (all zero with none).
    [[nodiscard]] PadState read() const;
    // The buttons pressed since the last call, even if let go again.
    [[nodiscard]] std::uint32_t take_pressed() noexcept;
    // True once after your pad is unplugged.
    [[nodiscard]] bool take_unplugged() noexcept;
    // True once after your pad connects (at start too): auto-leveling turns to Joystick
    // Relative (#325).
    [[nodiscard]] bool take_connected() noexcept;
    // Whether any pad is connected: yours is one of them.
    [[nodiscard]] bool any() const noexcept { return !pads_.empty(); }

    // The connected pads' names, which is yours, and whose buttons yours shows.
    [[nodiscard]] std::vector<std::string> names() const;
    [[nodiscard]] std::size_t yours() const;
    [[nodiscard]] PadModel model() const;
    [[nodiscard]] PadFamily family() const { return family_of(model()); }
    // The remembered pad's name, from the settings.
    void prefer(const std::string& name);
    // Take this one (of names()) or that one (by id) as yours now.
    void choose(std::size_t index);
    void choose_id(SDL_JoystickID id);
    [[nodiscard]] std::string name_of(SDL_JoystickID id) const; // "" once unplugged
    [[nodiscard]] std::optional<OtherPress> take_other() noexcept;

  private:
    std::vector<SDL_Gamepad*> pads_;
    std::string wanted_;        // the remembered name
    SDL_JoystickID chosen_ = 0; // picked this run: wins over the name
    std::optional<OtherPress> other_;
    std::uint32_t pressed_ = 0;
    bool unplugged_ = false;
    bool connected_ = false;
};

} // namespace wof::game
