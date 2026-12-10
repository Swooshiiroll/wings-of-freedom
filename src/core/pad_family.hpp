#pragma once

#include <cstdint>

namespace wof {

// Whose pictures a pad prompt shows (design/controller.md, Prompts).
enum class PadFamily : std::uint8_t {
    Xbox,        // and every pad the game doesn't know
    PlayStation, // cross, circle, square, triangle
    Steam,       // the Steam Controllers and the Deck: white letters on grey
};

// Which pad the Controller page draws.
enum class PadModel : std::uint8_t {
    Xbox,
    DualSense,           // and the DualShock 4
    SteamController,     // the 2026 one
    SteamController2015, // two round trackpads, one stick
    SteamDeck,           // its own controls, either side of the screen
};
inline constexpr int kPadModels = 5;

[[nodiscard]] constexpr PadFamily family_of(PadModel m) noexcept {
    switch (m) {
    case PadModel::Xbox:
        return PadFamily::Xbox;
    case PadModel::DualSense:
        return PadFamily::PlayStation;
    case PadModel::SteamController:
    case PadModel::SteamController2015:
    case PadModel::SteamDeck:
        return PadFamily::Steam;
    }
    return PadFamily::Xbox;
}

} // namespace wof
