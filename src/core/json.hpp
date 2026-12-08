#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wof {

// A small JSON reader (RFC 8259) for the launcher's release list: GitHub's releases API
// (design/launcher.md, How it's built). It reads a whole document into a tree; nothing writes
// JSON. Pure: the front end fetches the text.

struct Json {
    enum class Kind : std::uint8_t { Null, Bool, Number, String, Array, Object };
    Kind kind = Kind::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<Json> items;                           // an array's
    std::vector<std::pair<std::string, Json>> members; // an object's, in the document's order

    // An object's member, or nullptr (also when this isn't an object).
    [[nodiscard]] const Json* get(std::string_view key) const noexcept;
    // A member's string, number or flag, or the fallback when it's missing or of another kind.
    [[nodiscard]] std::string_view text(std::string_view key,
                                        std::string_view fallback = {}) const noexcept;
    [[nodiscard]] double num(std::string_view key, double fallback = 0.0) const noexcept;
    [[nodiscard]] bool flag(std::string_view key, bool fallback = false) const noexcept;
};

// Arrays and objects nest at most this deep: a deeper document is refused, not a crash.
inline constexpr int kJsonMaxDepth = 64;

// False with a reason ("line 3: expected ':'") if `text` isn't one JSON value (with only white
// space around it); `out` is then left empty.
[[nodiscard]] bool parse_json(std::string_view text, Json& out, std::string& error);

} // namespace wof
