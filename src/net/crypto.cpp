#include "net/crypto.hpp"

#include <random>
#include <vector>

#include <monocypher.h>

namespace wof::net {

KeyPair key_pair(const std::array<std::uint8_t, 32>& seed) {
    KeyPair keys;
    std::array<std::uint8_t, 32> copy = seed; // Monocypher wipes the seed it's given
    crypto_eddsa_key_pair(keys.secret.data(), keys.public_key.data(), copy.data());
    return keys;
}

Signature sign(const KeyPair& keys, std::span<const std::uint8_t> message) {
    Signature sig{};
    crypto_eddsa_sign(sig.data(), keys.secret.data(), message.data(), message.size());
    return sig;
}

bool verify(const PublicKey& key, const Signature& sig, std::span<const std::uint8_t> message) {
    return crypto_eddsa_check(sig.data(), key.data(), message.data(), message.size()) == 0;
}

std::array<std::uint8_t, 32> random_bytes() {
    std::random_device device;
    std::array<std::uint8_t, 32> out{};
    for (std::size_t i = 0; i < out.size(); i += 4) {
        const std::uint32_t v = device();
        for (std::size_t j = 0; j < 4; ++j) {
            out[i + j] = static_cast<std::uint8_t>((v >> (8u * j)) & 0xffu);
        }
    }
    return out;
}

bool same_hash(const Hash& a, const Hash& b) noexcept {
    return crypto_verify32(a.data(), b.data()) == 0;
}

Hash password_hash(std::string_view password, const Nonce& nonce) {
    Hash h{};
    if (password.empty()) {
        return h;
    }
    std::vector<std::uint8_t> message(nonce.begin(), nonce.end());
    message.insert(message.end(), password.begin(), password.end());
    crypto_blake2b(h.data(), h.size(), message.data(), message.size());
    crypto_wipe(message.data(), message.size());
    return h;
}

} // namespace wof::net
