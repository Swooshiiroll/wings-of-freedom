#pragma once

namespace wof {

// The codes that unlock the secret planes (design/menus.md): RAPTOR for the F-22A and STARFIGHTER
// for the XF-77 Starling (internal id xwing), typed a letter at a time on the plane screen. No SDL;
// the front end feeds them the letter keys.
struct CodeEntry {
    int matched = 0; // how many letters of the code are in
};

// Feeds a typed letter, either case. True when it completes RAPTOR.
[[nodiscard]] bool code_feed(CodeEntry& entry, char letter) noexcept;
// Feeds a typed letter, either case. True when it completes STARFIGHTER.
[[nodiscard]] bool code_feed_xwing(CodeEntry& entry, char letter) noexcept;

} // namespace wof
