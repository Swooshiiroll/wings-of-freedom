#pragma once

#include <SDL3/SDL.h>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/pad_family.hpp"
#include "core/pad_icons.hpp"

namespace wof::game::ui {

// The plain menus' drawing basics, shared by the game's slot list (game/slots_view.hpp) and the
// launcher (src/launcher): SDL's 8 x 8 debug font, boxes and buttons, all at whole view pixels.

inline constexpr float kGlyph = 8.0f; // the debug font's character size

inline constexpr SDL_Color kBackground{22, 30, 40, 255};
inline constexpr SDL_Color kPanel{28, 36, 48, 255};
inline constexpr SDL_Color kTitle{255, 236, 170, 255};
inline constexpr SDL_Color kText{236, 232, 200, 255};
inline constexpr SDL_Color kDim{140, 140, 128, 255};
inline constexpr SDL_Color kOff{84, 88, 90, 255}; // can't be chosen
inline constexpr SDL_Color kWarn{240, 180, 90, 255};
inline constexpr SDL_Color kBad{235, 110, 90, 255};
inline constexpr SDL_Color kGood{140, 210, 120, 255};
inline constexpr SDL_Color kLitFill{255, 220, 120, 60};

// Whose buttons the prompts show (design/controller.md, Prompts): none while the keyboard or
// mouse was touched last. Set once a frame by the game.
void set_prompting(std::optional<PadFamily> family) noexcept;
[[nodiscard]] std::optional<PadFamily> prompting() noexcept;
// Navigation Tips (#358): whether the menus show their key-prompt lines, set from the settings.
void set_tips(bool shown) noexcept;
[[nodiscard]] bool tips() noexcept;
// All text in capitals (#381): the game turns it on; the launcher, which shares this drawing,
// leaves it off. Only what's drawn changes: the strings themselves (a typed name) stay as they are.
void set_capitals(bool on) noexcept;
// A key-prompt line: the hint as prompt() has it, or "" with Navigation Tips off.
[[nodiscard]] std::string tip(std::string hint);
// A hint written for the keyboard, with the pad's buttons in place of the keys while prompting.
[[nodiscard]] std::string prompt(std::string hint);
// A pad button's picture, 9 px high; returns its width.
float pad_button(SDL_Renderer* r, float x, float y, PadFamily f, PadButton b);

void colour(SDL_Renderer* r, SDL_Color c);
[[nodiscard]] float width_of(std::string_view s) noexcept;
void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c);
// Text ending at `right`.
void text_right(SDL_Renderer* r, float right, float y, const std::string& s, SDL_Color c);
// A text box's highlighted text (Ctrl+A, #456): dark on a bright bar, `top` to `bottom`.
void text_selected(SDL_Renderer* r, float x, float y, const std::string& s, float top,
                   float bottom);
// Text centred across `w` from `left`, `size` view pixels to each of the font's.
void centred(SDL_Renderer* r, float left, float w, float y, const std::string& s, SDL_Color c,
             float size = 1.0f);
void fill(SDL_Renderer* r, SDL_FRect box, SDL_Color c);
void frame(SDL_Renderer* r, SDL_FRect box, SDL_Color c);
// A button: its box, lit or not, and its label centred in it.
void button(SDL_Renderer* r, SDL_FRect box, const std::string& label, bool lit, bool enabled);
// Words wrapped to `chars` a line.
[[nodiscard]] std::vector<std::string> wrap(const std::string& s, std::size_t chars);

} // namespace wof::game::ui
