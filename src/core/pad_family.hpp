#pragma once

#include <cstdint>

namespace wof {

// Whose pictures a pad prompt shows: Steam Controller and Deck take the Xbox ones.
enum class PadFamily : std::uint8_t { Xbox, PlayStation };

} // namespace wof
