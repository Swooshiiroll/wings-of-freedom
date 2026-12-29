#include "core/secret.hpp"

#include <string_view>

namespace wof {
namespace {

bool feed(CodeEntry& entry, char letter, std::string_view code) noexcept {
    const char c = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
    const auto at = static_cast<std::size_t>(entry.matched);
    if (c == code[at]) {
        ++entry.matched;
    } else {
        entry.matched = c == code[0] ? 1 : 0; // a wrong letter starts over
    }
    if (entry.matched < static_cast<int>(code.size())) {
        return false;
    }
    entry.matched = 0;
    return true;
}

} // namespace

bool code_feed(CodeEntry& entry, char letter) noexcept {
    return feed(entry, letter, "RAPTOR");
}

bool code_feed_xwing(CodeEntry& entry, char letter) noexcept {
    return feed(entry, letter, "STARFIGHTER");
}

} // namespace wof
