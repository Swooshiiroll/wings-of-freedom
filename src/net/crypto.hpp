#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "core/net_msg.hpp"

namespace wof::net {

// A player's keys (design/multiplayer.md, Players, names and saves), from the secret seed in
// multiplayer.txt (Monocypher's EdDSA). The secret half never leaves the player's game.
struct KeyPair {
    std::array<std::uint8_t, 64> secret{};
    PublicKey public_key{};
};
[[nodiscard]] KeyPair key_pair(const std::array<std::uint8_t, 32>& seed);
[[nodiscard]] Signature sign(const KeyPair& keys, std::span<const std::uint8_t> message);
[[nodiscard]] bool verify(const PublicKey& key, const Signature& sig,
                          std::span<const std::uint8_t> message);

// Bytes from the system's random source (std::random_device): a new seed, a host's nonce.
[[nodiscard]] std::array<std::uint8_t, 32> random_bytes();

// Whether two hashes match, in constant time (Monocypher's crypto_verify32).
[[nodiscard]] bool same_hash(const Hash& a, const Hash& b) noexcept;

// A game password as the player proves it: hashed with the host's nonce, so it never crosses the
// network as it is and a heard hash is no use for the next join. Zeros for no password.
[[nodiscard]] Hash password_hash(std::string_view password, const Nonce& nonce);

} // namespace wof::net
