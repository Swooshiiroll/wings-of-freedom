#pragma once

namespace wof {

// The code that unlocks the secret plane (design/menus.md): RAPTOR, typed a letter at a time on
// the plane screen. No SDL; the front end feeds it the letter keys.
struct CodeEntry {
    int matched = 0; // how many letters of the code are in
};

// Feeds a typed letter, either case. True when it completes the code.
[[nodiscard]] bool code_feed(CodeEntry& entry, char letter) noexcept;

} // namespace wof
