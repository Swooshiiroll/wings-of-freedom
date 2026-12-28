#pragma once

#include <cstdint>
#include <string_view>

namespace wof {

enum class PlaneId : std::uint8_t;

// A fighter's paint look (design/paint_unlocks.md, #290): its plain factory finish, and the two
// looks earned by flying it. The Ace look (Experte on German planes) unlocks for kills in one
// sortie, the Tour Complete look for clearing a wave in one run. Paint only: a look never changes a
// plane's shape, its hits or how it flies. Enemies and escorts always fly Plain; the bombers and
// the secret planes have no other looks.
enum class Look : std::uint8_t { Plain, Ace, Tour };
inline constexpr int kLookCount = 3;

// A look's name and year, as the message strip, the end screen and the Hangar show them: the name
// in capitals for the game's 3x5 letters, short enough for the strip's message
// ("TOUR COMPLETE - <NAME> UNLOCKED"), at most kLookNameMax characters. The plain look is
// "PLAIN" with no year (0).
struct LookInfo {
    std::string_view name;
    int year = 0;
};
inline constexpr int kLookNameMax = 32;

// `id`'s look: its name and year. A look the plane doesn't have (a bomber's Ace look) gives an
// empty name.
[[nodiscard]] LookInfo look_info(PlaneId id, Look look) noexcept;

// Whether `id` has its Ace and Tour Complete looks: every fighter in a nation's line does.
[[nodiscard]] bool has_looks(PlaneId id) noexcept;

} // namespace wof
