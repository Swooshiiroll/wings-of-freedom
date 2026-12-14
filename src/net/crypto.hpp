#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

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
// network as it is and a heard hash is no use for the next join. Zeros for no password. (It goes
// sealed, so nobody listening hears even the hash.)
[[nodiscard]] Hash password_hash(std::string_view password, const Nonce& nonce);

// --- The secure connection (design/multiplayer.md, The network) ---------------------------------

using Key32 = std::array<std::uint8_t, 32>;

// A one-time key pair for one join's key exchange (X25519): made fresh, never kept.
struct OneTime {
    Key32 secret{};
    Exchange public_key{};
};
[[nodiscard]] OneTime one_time();

// A join's two keys, one for each way, from the shared secret and the join's record.
struct SessionKeys {
    Key32 to_host{};
    Key32 to_player{};
};
// Wiped once they're done with (a one-time key once the join's keys are made, the keys once a
// Sealer has them).
void forget(OneTime& k) noexcept;
void forget(SessionKeys& k) noexcept;

// One end's sealing of a connection's packets: encrypted, tamper-checked, and counted on each
// channel, so a packet forged, damaged or replayed (or older than one already taken on its
// channel) doesn't open. ENet delivers each channel in order, so nothing real is refused.
class Sealer {
  public:
    Sealer() = default;
    ~Sealer();
    Sealer(const Sealer&) = delete;
    Sealer& operator=(const Sealer&) = delete;

    // The join's keys: the host seals with to_player and opens with to_host, a player the other
    // way round.
    void start(const SessionKeys& keys, bool host);
    // No keys again (a new join): nothing seals or opens.
    void reset() noexcept;
    [[nodiscard]] bool ready() const noexcept { return ready_; }
    [[nodiscard]] std::vector<std::uint8_t> seal(std::uint8_t channel,
                                                 std::span<const std::uint8_t> message);
    // The message, or false.
    bool open(std::uint8_t channel, std::span<const std::uint8_t> sealed,
              std::vector<std::uint8_t>& message);

    static constexpr std::size_t kChannelCount = 8; // ENet's channels here (net/session.hpp)

  private:
    Key32 send_{};
    Key32 receive_{};
    std::array<std::uint64_t, kChannelCount> sent_{}; // the last counter sealed, by channel
    std::array<std::uint64_t, kChannelCount> seen_{}; // the last counter opened, by channel
    bool ready_ = false;
};

// The handshake's two ends, without the network: net/session sends what they make, and the tests
// play them through a relay.
struct HostSide {
    Challenge challenge;
    SessionKeys keys;
    Hash record{};
};
// The host, from a player's Hello: its Challenge and the join's keys. Nothing for a one-time key
// that makes no secret (a bad point).
[[nodiscard]] std::optional<HostSide> host_side(const KeyPair& host, const Hello& hello,
                                                const Nonce& nonce, bool password,
                                                const OneTime& mine);
struct PlayerSide {
    Proof proof;
    SessionKeys keys;
    Hash record{};
};
// The player, from the host's Challenge to the Hello they `sent` (with `mine`, the one-time key it
// carried): their Proof and the join's keys. Nothing if the host's signature doesn't check out
// over that Hello, or its one-time key makes no secret.
[[nodiscard]] std::optional<PlayerSide> player_side(const KeyPair& me, const OneTime& mine,
                                                    const Hello& sent, const Challenge& challenge,
                                                    std::string_view password);
// The host checks a Proof's signature against its own record of the join.
[[nodiscard]] bool proof_checks(const PublicKey& player, const Proof& proof, const Hash& record);

} // namespace wof::net
