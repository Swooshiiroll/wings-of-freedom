#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "core/net_msg.hpp"
#include "net/crypto.hpp"

#include <doctest/doctest.h>

using namespace wof;
using namespace wof::net;

// The secure connection (design/multiplayer.md, The network; owner, 2026-12-13): a join proves who
// the player is and agrees keys only its two ends know, and every packet after it is sealed. A
// third party relaying the join can't take the player's place.

namespace {

KeyPair keys(std::uint8_t fill) {
    std::array<std::uint8_t, 32> seed{};
    seed.fill(fill);
    return key_pair(seed);
}

Hello hello_of(const KeyPair& me, const OneTime& mine) {
    Hello h;
    h.version = "0.1.1";
    h.name = "WREN";
    h.key = me.public_key;
    h.exchange = mine.public_key;
    return h;
}

const std::vector<std::uint8_t> kWords = {'W', 'R', 'E', 'N', ' ', 'I', 'N'};

} // namespace

TEST_CASE("An honest join: both ends agree the keys, and each opens what the other seals") {
    const KeyPair host = keys(1);
    const KeyPair wren = keys(2);
    const OneTime hosts = one_time();
    const OneTime wrens = one_time();
    const Nonce nonce = random_bytes();
    const std::optional<HostSide> h = host_side(host, hello_of(wren, wrens), nonce, true, hosts);
    REQUIRE(h);
    CHECK(h->challenge.host_key == host.public_key);
    CHECK(h->challenge.password);
    const std::optional<PlayerSide> p =
        player_side(wren, wrens, hello_of(wren, wrens), h->challenge, "hawk");
    REQUIRE(p);
    CHECK(p->record == h->record);
    CHECK(proof_checks(wren.public_key, p->proof, h->record));
    CHECK(p->proof.password == password_hash("hawk", nonce));
    CHECK(p->keys.to_host == h->keys.to_host);
    CHECK(p->keys.to_player == h->keys.to_player);
    CHECK(p->keys.to_host != p->keys.to_player); // a key each way
    Sealer at_host;
    Sealer at_player;
    at_host.start(h->keys, true);
    at_player.start(p->keys, false);
    std::vector<std::uint8_t> got;
    const std::vector<std::uint8_t> up = at_player.seal(2, kWords);
    CHECK(up.size() == kWords.size() + kSealBytes);
    REQUIRE(at_host.open(2, up, got));
    CHECK(got == kWords);
    const std::vector<std::uint8_t> down = at_host.seal(0, kWords);
    REQUIRE(at_player.open(0, down, got));
    CHECK(got == kWords);
    // Not readable as it crosses: the words aren't in the sealed bytes.
    CHECK(std::search(up.begin(), up.end(), kWords.begin(), kWords.end()) == up.end());
    // One end can't open what it sealed itself (each way has its own key).
    CHECK_FALSE(at_host.open(0, down, got));
}

TEST_CASE("A sealed packet forged, damaged, replayed or out of its order doesn't open") {
    SessionKeys k;
    k.to_host.fill(7);
    k.to_player.fill(9);
    Sealer from;
    Sealer to;
    from.start(k, false);
    to.start(k, true);
    std::vector<std::uint8_t> got;
    const std::vector<std::uint8_t> first = from.seal(1, kWords);
    const std::vector<std::uint8_t> second = from.seal(1, kWords);
    // Damaged anywhere: the counter, the words, the check.
    for (const std::size_t at : {std::size_t{0}, std::size_t{9}, second.size() - 1}) {
        std::vector<std::uint8_t> bad = second;
        bad[at] ^= 0x01u;
        CHECK_FALSE(to.open(1, bad, got));
    }
    CHECK_FALSE(to.open(2, second, got));                          // sealed for another channel
    CHECK_FALSE(to.open(1, std::vector<std::uint8_t>(5, 0), got)); // too short to be one
    REQUIRE(to.open(1, second, got));
    CHECK_FALSE(to.open(1, second, got)); // replayed
    CHECK_FALSE(to.open(1, first, got));  // older than one taken on its channel
    // Each channel counts on its own.
    const std::vector<std::uint8_t> other = from.seal(2, kWords);
    CHECK(to.open(2, other, got));
    // Keys from anyone else don't open it.
    SessionKeys guess = k;
    guess.to_host[0] ^= 1u;
    Sealer wrong;
    wrong.start(guess, true);
    CHECK_FALSE(wrong.open(1, from.seal(1, kWords), got));
    // Before a join's keys, nothing seals or opens.
    Sealer none;
    CHECK(none.seal(1, kWords).empty());
    CHECK_FALSE(none.open(1, first, got));
    to.reset();
    CHECK_FALSE(to.ready());
}

TEST_CASE("A relay passing a join on untouched can't send a word as the player") {
    // WREN joins MALLORY's game; MALLORY passes it all on to KESTREL's, where WREN has a save.
    const KeyPair kestrel = keys(1);
    const KeyPair wren = keys(2);
    const OneTime kestrels = one_time();
    const OneTime wrens = one_time();
    const Nonce nonce = random_bytes();
    const std::optional<HostSide> h =
        host_side(kestrel, hello_of(wren, wrens), nonce, false, kestrels);
    REQUIRE(h);
    const std::optional<PlayerSide> p =
        player_side(wren, wrens, hello_of(wren, wrens), h->challenge, "");
    REQUIRE(p);
    REQUIRE(proof_checks(wren.public_key, p->proof, h->record)); // KESTREL lets "WREN" in...
    Sealer at_kestrel;
    at_kestrel.start(h->keys, true);
    // ...but MALLORY has neither one-time secret, so any keys it can make aren't the join's: here,
    // those of a join of its own with what it saw pass. What it seals doesn't open at KESTREL.
    const OneTime mallorys = one_time();
    const std::optional<HostSide> own =
        host_side(keys(3), hello_of(wren, wrens), nonce, false, mallorys);
    REQUIRE(own);
    Sealer as_wren;
    as_wren.start(own->keys, false);
    std::vector<std::uint8_t> got;
    CHECK_FALSE(at_kestrel.open(2, as_wren.seal(2, kWords), got));
    // Nor can it read WREN's packets on the way.
    Sealer at_wren;
    at_wren.start(p->keys, false);
    const std::vector<std::uint8_t> passing = at_wren.seal(2, kWords);
    Sealer reading;
    reading.start(own->keys, true);
    CHECK_FALSE(reading.open(2, passing, got));
    CHECK(at_kestrel.open(2, passing, got)); // KESTREL can: it's WREN's own, passed on
}

TEST_CASE("A relay putting its own one-time key in breaks the join, whichever way it tries") {
    const KeyPair kestrel = keys(1);
    const KeyPair wren = keys(2);
    const KeyPair mallory = keys(3);
    const OneTime kestrels = one_time();
    const OneTime wrens = one_time();
    const OneTime mallorys = one_time();
    const Nonce nonce = random_bytes();
    // Toward the host: MALLORY's one-time key in WREN's Hello, to share keys with KESTREL. WREN
    // gets KESTREL's Challenge, signed over another record, and won't go on.
    Hello swapped = hello_of(wren, wrens);
    swapped.exchange = mallorys.public_key;
    const std::optional<HostSide> h = host_side(kestrel, swapped, nonce, false, kestrels);
    REQUIRE(h);
    CHECK_FALSE(player_side(wren, wrens, hello_of(wren, wrens), h->challenge, ""));
    // Toward the player: MALLORY's one-time key in KESTREL's Challenge. Its signature no longer
    // fits it.
    const std::optional<HostSide> real =
        host_side(kestrel, hello_of(wren, wrens), nonce, false, kestrels);
    REQUIRE(real);
    Challenge changed = real->challenge;
    changed.exchange = mallorys.public_key;
    CHECK_FALSE(player_side(wren, wrens, hello_of(wren, wrens), changed, ""));
    // MALLORY's own Challenge, as its own host: WREN signs a record with MALLORY's key in it,
    // which KESTREL's record of the join isn't.
    const std::optional<HostSide> fake =
        host_side(mallory, hello_of(wren, wrens), nonce, false, mallorys);
    REQUIRE(fake);
    const std::optional<PlayerSide> signed_for_mallory =
        player_side(wren, wrens, hello_of(wren, wrens), fake->challenge, "");
    REQUIRE(signed_for_mallory); // WREN joins MALLORY's game: that's fine
    CHECK_FALSE(proof_checks(wren.public_key, signed_for_mallory->proof, real->record));
    // An old Proof, from another join, is no use either: another nonce, another record.
    const std::optional<HostSide> later =
        host_side(kestrel, hello_of(wren, wrens), random_bytes(), false, kestrels);
    REQUIRE(later);
    const std::optional<PlayerSide> earlier =
        player_side(wren, wrens, hello_of(wren, wrens), real->challenge, "");
    REQUIRE(earlier);
    CHECK_FALSE(proof_checks(wren.public_key, earlier->proof, later->record));
}

TEST_CASE("A one-time key that makes no secret is refused, at either end") {
    const KeyPair host = keys(1);
    const KeyPair wren = keys(2);
    const OneTime hosts = one_time();
    const OneTime wrens = one_time();
    Hello zero = hello_of(wren, wrens);
    zero.exchange = Exchange{}; // a low-order point: the secret would be all zeros
    CHECK_FALSE(host_side(host, zero, random_bytes(), false, hosts));
    // The host's, the same (it signs it, so only a host set on it could send it).
    OneTime bad_host = hosts;
    bad_host.public_key = Exchange{};
    const std::optional<HostSide> h =
        host_side(host, hello_of(wren, wrens), random_bytes(), false, bad_host);
    REQUIRE(h);
    CHECK_FALSE(player_side(wren, wrens, hello_of(wren, wrens), h->challenge, ""));
}

TEST_CASE("A relay changing the Hello (the name you join under, the version) breaks the join") {
    const KeyPair kestrel = keys(1);
    const KeyPair wren = keys(2);
    const OneTime kestrels = one_time();
    const OneTime wrens = one_time();
    const Nonce nonce = random_bytes();
    const Hello sent = hello_of(wren, wrens);
    for (int field = 0; field < 2; ++field) {
        Hello passed_on = sent;
        if (field == 0) {
            passed_on.name = "MALLORY'S PICK";
        } else {
            passed_on.version = "0.1.2";
        }
        const std::optional<HostSide> h = host_side(kestrel, passed_on, nonce, false, kestrels);
        REQUIRE(h);
        CHECK_FALSE(player_side(wren, wrens, sent, h->challenge, ""));
    }
    // A password flag turned off on the way, the same (and its hash stays sealed anyway).
    const std::optional<HostSide> asks = host_side(kestrel, sent, nonce, true, kestrels);
    REQUIRE(asks);
    Challenge quiet = asks->challenge;
    quiet.password = false;
    CHECK_FALSE(player_side(wren, wrens, sent, quiet, ""));
    // And a Hello that isn't the player's own is never signed for.
    Hello other = sent;
    other.key = keys(3).public_key;
    const std::optional<HostSide> h = host_side(kestrel, other, nonce, false, kestrels);
    REQUIRE(h);
    CHECK_FALSE(player_side(wren, wrens, other, h->challenge, ""));
}

TEST_CASE("The join's record covers every field, and each end signs it under its own tag") {
    const Nonce n{};
    const PublicKey a{};
    PublicKey b{};
    b[0] = 1;
    Exchange x{};
    Exchange y{};
    y[31] = 2;
    Hello h;
    h.version = "0.1.1";
    h.name = "WREN";
    h.key = a;
    h.exchange = x;
    const std::vector<std::uint8_t> base = join_record(n, false, h, a, x);
    Nonce n2{};
    n2[5] = 1;
    CHECK(join_record(n2, false, h, a, x) != base);
    CHECK(join_record(n, true, h, a, x) != base);
    CHECK(join_record(n, false, h, b, x) != base);
    CHECK(join_record(n, false, h, a, y) != base);
    for (int field = 0; field < 5; ++field) {
        Hello changed = h;
        switch (field) {
        case 0:
            changed.key = b;
            break;
        case 1:
            changed.exchange = y;
            break;
        case 2:
            changed.name = "WRE";
            break;
        case 3:
            changed.version = "0.1.2";
            break;
        default:
            changed.protocol = kNetProtocol + 1;
            break;
        }
        CHECK(join_record(n, false, changed, a, x) != base);
    }
    // Text can't slide from one field to the next: "0.1.1W" + "REN" isn't "0.1.1" + "WREN".
    Hello slid = h;
    slid.version = "0.1.1W";
    slid.name = "REN";
    CHECK(join_record(n, false, slid, a, x) != base);
    const Hash r{};
    CHECK(signed_by_player(r) != signed_by_host(r));
    // A packet's nonce: its counter and channel.
    const auto s = seal_nonce(0x0102030405060708ull, 2);
    CHECK(s[0] == 0x08);
    CHECK(s[7] == 0x01);
    CHECK(s[8] == 2);
    CHECK(seal_nonce(1, 0) != seal_nonce(1, 1));
}
