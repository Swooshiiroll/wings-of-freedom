#include "core/secret.hpp"

#include <string_view>

namespace wof {

bool code_feed(CodeEntry& entry, char letter) noexcept {
    constexpr std::string_view kCode = "RAPTOR";
    const char c = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
    const auto at = static_cast<std::size_t>(entry.matched);
    if (c == kCode[at]) {
        ++entry.matched;
    } else {
        entry.matched = c == kCode[0] ? 1 : 0; // a wrong letter starts over
    }
    if (entry.matched < static_cast<int>(kCode.size())) {
        return false;
    }
    entry.matched = 0;
    return true;
}

} // namespace wof
