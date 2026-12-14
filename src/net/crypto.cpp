#include "net/crypto.hpp"

#include <algorithm>
#include <optional>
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

// --- The secure connection ----------------------------------------------------------------------

OneTime one_time() {
    OneTime k;
    k.secret = random_bytes();
    crypto_x25519_public_key(k.public_key.data(), k.secret.data());
    return k;
}

namespace {

Hash hash_of(std::span<const std::uint8_t> bytes) {
    Hash h{};
    crypto_blake2b(h.data(), h.size(), bytes.data(), bytes.size());
    return h;
}

// The join's keys from the exchange, written straight where they're kept (no copies left about);
// false for their one-time key making an all-zero secret (a low-order point, which anyone could
// have sent to fix the secret).
bool keys_of(const OneTime& mine, const Exchange& theirs, const Hash& record, SessionKeys& out) {
    Key32 shared{};
    crypto_x25519(shared.data(), mine.secret.data(), theirs.data());
    const Key32 zero{};
    if (crypto_verify32(shared.data(), zero.data()) == 0) {
        crypto_wipe(shared.data(), shared.size());
        return false;
    }
    std::array<std::uint8_t, 64> both{};
    crypto_blake2b_keyed(both.data(), both.size(), shared.data(), shared.size(), record.data(),
                         record.size());
    std::copy(both.begin(), both.begin() + 32, out.to_host.begin());
    std::copy(both.begin() + 32, both.end(), out.to_player.begin());
    crypto_wipe(shared.data(), shared.size());
    crypto_wipe(both.data(), both.size());
    return true;
}

std::uint64_t counter_of(std::span<const std::uint8_t> sealed) noexcept {
    std::uint64_t c = 0;
    for (std::size_t i = 0; i < 8; ++i) {
        c |= static_cast<std::uint64_t>(sealed[i]) << (8u * i);
    }
    return c;
}

} // namespace

void forget(OneTime& k) noexcept {
    crypto_wipe(k.secret.data(), k.secret.size());
}

void forget(SessionKeys& k) noexcept {
    crypto_wipe(k.to_host.data(), k.to_host.size());
    crypto_wipe(k.to_player.data(), k.to_player.size());
}

Sealer::~Sealer() {
    reset();
}

void Sealer::reset() noexcept {
    crypto_wipe(send_.data(), send_.size());
    crypto_wipe(receive_.data(), receive_.size());
    sent_ = {};
    seen_ = {};
    ready_ = false;
}

void Sealer::start(const SessionKeys& keys, bool host) {
    send_ = host ? keys.to_player : keys.to_host;
    receive_ = host ? keys.to_host : keys.to_player;
    sent_ = {};
    seen_ = {};
    ready_ = true;
}

std::vector<std::uint8_t> Sealer::seal(std::uint8_t channel,
                                       std::span<const std::uint8_t> message) {
    if (!ready_ || channel >= kChannelCount) {
        return {};
    }
    std::vector<std::uint8_t> out(kSealBytes + message.size());
    const std::uint64_t counter = ++sent_[channel];
    for (std::size_t i = 0; i < 8; ++i) {
        out[i] = static_cast<std::uint8_t>((counter >> (8u * i)) & 0xffu);
    }
    const std::array<std::uint8_t, 24> nonce = seal_nonce(counter, channel);
    std::uint8_t* text = out.data() + 8;
    std::uint8_t* mac = text + message.size();
    crypto_aead_lock(text, mac, send_.data(), nonce.data(), out.data(), 8, message.data(),
                     message.size());
    return out;
}

bool Sealer::open(std::uint8_t channel, std::span<const std::uint8_t> sealed,
                  std::vector<std::uint8_t>& message) {
    if (!ready_ || channel >= kChannelCount || sealed.size() < kSealBytes) {
        return false;
    }
    const std::uint64_t counter = counter_of(sealed);
    if (counter <= seen_[channel]) {
        return false; // replayed, or older than one already taken here
    }
    const std::size_t size = sealed.size() - kSealBytes;
    const std::array<std::uint8_t, 24> nonce = seal_nonce(counter, channel);
    std::vector<std::uint8_t> plain(size);
    if (crypto_aead_unlock(plain.data(), sealed.data() + 8 + size, receive_.data(), nonce.data(),
                           sealed.data(), 8, sealed.data() + 8, size) != 0) {
        return false; // forged or damaged
    }
    seen_[channel] = counter;
    message = std::move(plain);
    return true;
}

// (Each builds its answer in the one object it returns, so no copy of the keys is left behind.)
std::optional<HostSide> host_side(const KeyPair& host, const Hello& hello, const Nonce& nonce,
                                  bool password, const OneTime& mine) {
    std::optional<HostSide> out(std::in_place);
    HostSide& h = *out;
    h.record = hash_of(join_record(nonce, password, hello, host.public_key, mine.public_key));
    if (!keys_of(mine, hello.exchange, h.record, h.keys)) {
        out.reset();
        return out;
    }
    h.challenge.nonce = nonce;
    h.challenge.password = password;
    h.challenge.host_key = host.public_key;
    h.challenge.exchange = mine.public_key;
    h.challenge.host_signature = sign(host, signed_by_host(h.record));
    return out;
}

std::optional<PlayerSide> player_side(const KeyPair& me, const OneTime& mine, const Hello& sent,
                                      const Challenge& challenge, std::string_view password) {
    std::optional<PlayerSide> out(std::in_place);
    PlayerSide& p = *out;
    p.record = hash_of(join_record(challenge.nonce, challenge.password, sent, challenge.host_key,
                                   challenge.exchange));
    // Not the record the host signed (someone in between changed it), or not our own Hello.
    if (sent.key != me.public_key || sent.exchange != mine.public_key ||
        !verify(challenge.host_key, challenge.host_signature, signed_by_host(p.record)) ||
        !keys_of(mine, challenge.exchange, p.record, p.keys)) {
        out.reset();
        return out;
    }
    p.proof.signature = sign(me, signed_by_player(p.record));
    p.proof.password = challenge.password ? password_hash(password, challenge.nonce) : Hash{};
    return out;
}

bool proof_checks(const PublicKey& player, const Proof& proof, const Hash& record) {
    return verify(player, proof.signature, signed_by_player(record));
}

} // namespace wof::net
