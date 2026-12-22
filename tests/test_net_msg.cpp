#include "core/net_msg.hpp"

#include <cstdint>
#include <limits>
#include <vector>

#include "core/rng.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's messages (design/multiplayer.md, The network; #338).

namespace {

// Every proper prefix of a message, and the message with a byte added, fail to decode.
template <typename Msg> void cut_and_padded_fail(const std::vector<std::uint8_t>& bytes) {
    for (std::size_t n = 0; n < bytes.size(); ++n) {
        Msg m;
        CAPTURE(n);
        CHECK_FALSE(decode(std::span<const std::uint8_t>(bytes.data(), n), m));
    }
    std::vector<std::uint8_t> longer = bytes;
    longer.push_back(0);
    Msg m;
    CHECK_FALSE(decode(longer, m));
}

} // namespace

TEST_CASE("Bytes round-trip little-endian, floats by their bits, varints and strings") {
    ByteWriter w;
    w.u8(0xab);
    w.u16(0x1234);
    w.u32(0xdeadbeef);
    w.u64(0x0123456789abcdefull);
    w.i8(-5);
    w.f32(-1.25f);
    w.varint(300);
    w.str("hello");
    CHECK(w.data()[1] == 0x34); // little-endian
    ByteReader r(w.data());
    CHECK(r.u8() == 0xab);
    CHECK(r.u16() == 0x1234);
    CHECK(r.u32() == 0xdeadbeef);
    CHECK(r.u64() == 0x0123456789abcdefull);
    CHECK(r.i8() == -5);
    CHECK(r.f32() == -1.25f);
    CHECK(r.varint() == 300);
    CHECK(r.str(16) == "hello");
    CHECK(r.done());
}

TEST_CASE("Reading past the end, or a string past its cap, fails the reader") {
    ByteWriter w;
    w.str("a long string");
    ByteReader capped(w.data());
    CHECK(capped.str(4).empty());
    CHECK_FALSE(capped.ok());
    ByteReader past(std::span<const std::uint8_t>(w.data().data(), 1));
    (void)past.u32();
    CHECK_FALSE(past.ok());
    CHECK(past.u8() == 0); // a failed reader reads zeros
}

TEST_CASE("A command packs into 5 bytes and comes back exactly") {
    InputCommand c;
    c.turn = -127;
    c.pitch = 64;
    c.throttle = 127;
    c.guns = true;
    c.heavy = true;
    c.sos = true;
    c.pitch_follows = true;
    c.level = AutoLevel::Joystick;
    ByteWriter w;
    write_command(w, c);
    CHECK(w.data().size() == 5);
    ByteReader r(w.data());
    CHECK(read_command(r) == c);
    CHECK(r.done());
    // A level that doesn't exist is refused.
    std::vector<std::uint8_t> bad = w.data();
    bad[4] = 0xff;
    ByteReader rb(bad);
    (void)read_command(rb);
    CHECK_FALSE(rb.ok());
}

TEST_CASE("Every message round-trips, and a cut or padded one is refused") {
    Hello hello{kNetProtocol, "0.1.1", "Kestrel", {}};
    hello.key[0] = 7;
    hello.key[31] = 9;
    hello.exchange[3] = 11; // the one-time key (the secure connection)
    Hello h2;
    REQUIRE(decode(encode(hello), h2));
    CHECK(h2 == hello);
    cut_and_padded_fail<Hello>(encode(hello));

    Challenge challenge{{}, true};
    challenge.nonce[5] = 42;
    challenge.host_key[1] = 3;
    challenge.exchange[30] = 4;
    challenge.host_signature[62] = 5;
    Challenge c2;
    REQUIRE(decode(encode(challenge), c2));
    CHECK(c2 == challenge);
    cut_and_padded_fail<Challenge>(encode(challenge));

    Proof proof;
    proof.signature[63] = 1;
    proof.password[0] = 2;
    Proof p2;
    REQUIRE(decode(encode(proof), p2));
    CHECK(p2 == proof);
    cut_and_padded_fail<Proof>(encode(proof));

    const Refuse refuse{RefuseReason::Password, "0.1.2"};
    Refuse r2;
    REQUIRE(decode(encode(refuse), r2));
    CHECK(r2 == refuse);
    cut_and_padded_fail<Refuse>(encode(refuse));

    const Welcome welcome{3, 8, "format = 43\n", "pilot = Kestrel\n"};
    Welcome w2;
    REQUIRE(decode(encode(welcome), w2));
    CHECK(w2 == welcome);
    cut_and_padded_fail<Welcome>(encode(welcome));

    Inputs inputs;
    inputs.first = 1000;
    inputs.seen = 990;
    inputs.commands.resize(3);
    inputs.commands[1].guns = true;
    Inputs i2;
    REQUIRE(decode(encode(inputs), i2));
    CHECK(i2 == inputs);
    cut_and_padded_fail<Inputs>(encode(inputs));

    const PingCheck ping{2};
    PingCheck p3;
    REQUIRE(decode(encode(ping), p3));
    CHECK(p3 == ping);
    cut_and_padded_fail<PingCheck>(encode(ping));

    LanReply lan{kNetProtocol, "0.1.1", "Kestrel", 0, 3, 8, true, 47815};
    lan.save = "THURSDAY CREW"; // its co-op save (design/coop_saves.md)
    LanReply l2;
    REQUIRE(decode(encode(lan), l2));
    CHECK(l2 == lan);
    const std::vector<std::uint8_t> reply = encode(lan);
    // Cut short it fails, except where an older host's reply ends: before the save's name.
    const std::size_t older = reply.size() - 1 - lan.save.size();
    for (std::size_t n = 0; n < reply.size(); ++n) {
        LanReply cut;
        CAPTURE(n);
        CHECK(decode(std::span<const std::uint8_t>(reply.data(), n), cut) == (n == older));
    }
    LanReply old;
    REQUIRE(decode(std::span<const std::uint8_t>(reply.data(), older), old));
    CHECK(old.save.empty());
}

TEST_CASE("Messages stay readable across versions where they must") {
    // A newer LAN answer with more after it still lists (greyed by its version).
    LanReply newer{kNetProtocol + 1, "0.2.0", "Osprey", 0, 2, 8, false, 47815};
    std::vector<std::uint8_t> bytes = encode(newer);
    bytes.push_back(0x42);
    LanReply read;
    REQUIRE(decode(bytes, read));
    CHECK(read.version == "0.2.0");
    CHECK(read.protocol == kNetProtocol + 1);
    // A newer Hello's layout fails a full read, but its protocol and version still show.
    std::vector<std::uint8_t> hello = encode(Hello{kNetProtocol + 1, "0.2.0", "Wren", {}});
    hello.push_back(7);
    Hello h;
    CHECK_FALSE(decode(hello, h));
    std::uint32_t protocol = 0;
    std::string version;
    REQUIRE(peek_hello(hello, protocol, version));
    CHECK(protocol == kNetProtocol + 1);
    CHECK(version == "0.2.0");
    // A refusal for a reason added later reads, and says plain REFUSED.
    std::vector<std::uint8_t> refuse = encode(Refuse{});
    refuse[1] = 200;
    Refuse r;
    REQUIRE(decode(refuse, r));
    CHECK(refuse_text(r, "0.1.1") == "REFUSED");
}

TEST_CASE("A LAN query is padded to the size of an answer, so it can't multiply traffic") {
    const std::vector<std::uint8_t> query = encode_lan_query();
    CHECK(query.size() == kLanQueryBytes);
    CHECK(decode_lan_query(query));
    LanReply biggest{kNetProtocol, std::string(40, '9'), std::string(24, 'K'), 0, 8, 8, true,
                     47815};
    biggest.save = std::string(40, 'S'); // a co-op save's name (#361): sent cut to 24
    CHECK(encode(biggest).size() <= kLanQueryBytes);
    LanReply back;
    REQUIRE(decode(encode(biggest), back));
    CHECK(back.save == std::string(24, 'S'));
    // An unpadded one is ignored.
    CHECK_FALSE(decode_lan_query(std::span<const std::uint8_t>(query.data(), 9)));
}

TEST_CASE("A message of another kind, or a bad value, is refused") {
    Hello h;
    CHECK_FALSE(decode(encode(Challenge{}), h));
    // A seat past the game's size.
    std::vector<std::uint8_t> welcome = encode(Welcome{1, 2, "", ""});
    welcome[1] = 5;
    Welcome w;
    CHECK_FALSE(decode(welcome, w));
    // More commands than an Inputs carries.
    Inputs many;
    many.commands.resize(kMaxInputs);
    std::vector<std::uint8_t> bytes = encode(many);
    bytes[9] = static_cast<std::uint8_t>(kMaxInputs + 1);
    Inputs i;
    CHECK_FALSE(decode(bytes, i));
}

TEST_CASE("Random garbage never decodes into a message, nor crashes") {
    Rng rng(12345);
    for (int trial = 0; trial < 2000; ++trial) {
        std::vector<std::uint8_t> junk(rng.next_below(40));
        for (std::uint8_t& b : junk) {
            b = static_cast<std::uint8_t>(rng.next_below(256));
        }
        if (!junk.empty()) {
            junk[0] = static_cast<std::uint8_t>(1 + rng.next_below(9)); // a real kind
        }
        Hello h;
        Challenge c;
        Proof p;
        Refuse r;
        Welcome w;
        Inputs in;
        LanReply l;
        (void)decode(junk, h);
        (void)decode(junk, c);
        (void)decode(junk, p);
        (void)decode(junk, r);
        (void)decode(junk, w);
        (void)decode(junk, in);
        (void)decode(junk, l);
    }
    CHECK(true);
}

TEST_CASE("A refused player is told why, the version one naming both") {
    CHECK(refuse_text(Refuse{RefuseReason::Version, "0.1.2"}, "0.1.1") ==
          "THE HOST RUNS v0.1.2; YOU HAVE v0.1.1");
    CHECK(refuse_text(Refuse{RefuseReason::Full, "0.1.1"}, "0.1.1") == "THE GAME IS FULL");
    for (int i = 0; i < kRefuseReasons; ++i) {
        CHECK_FALSE(refuse_text(Refuse{static_cast<RefuseReason>(i), "x"}, "y").empty());
    }
}

TEST_CASE("Hex round-trips, and anything but hex of the right length is refused") {
    const std::vector<std::uint8_t> b = {0x00, 0x7f, 0xab, 0xff};
    CHECK(to_hex(b) == "007fabff");
    std::vector<std::uint8_t> back(4);
    CHECK(from_hex("007fabff", back));
    CHECK(back == b);
    CHECK(from_hex("007FABFF", back));
    CHECK_FALSE(from_hex("007fab", back));
    CHECK_FALSE(from_hex("007fabfg", back));
}

TEST_CASE("BANKED's figures cross whole, blanks and the vault too; anything else is refused") {
    // #380: by seat what each player can spend (-1 blank), the vault under Banks Shared, and the
    // names of pilots who left in the air.
    const Banked each{{1450, -1, 0, 2'000'000'000}, -1};
    const Banked shared{{-1, -1, -1}, 3200};
    const Banked left{{1450, 600, 2100}, -1, {"", "WREN", ""}};
    for (const Banked& b : {each, shared, left, Banked{}}) {
        Banked got;
        REQUIRE(decode(encode(b), got));
        CHECK(got == b);
    }
    CHECK(kNetProtocol == 14); // (13: this message; 14: Japan's planes and its rules' tick)
    cut_and_padded_fail<Banked>(encode(each));
    cut_and_padded_fail<Banked>(encode(left));
    Banked got;
    CHECK_FALSE(decode(encode(Banked{std::vector<int>(65, 0), -1}), got)); // too many seats
    CHECK_FALSE(decode(encode(Banked{{}, -1, std::vector<std::string>(65)}), got));
    CHECK_FALSE(decode(encode(Banked{{0}, -1, {std::string(80, 'A')}}), got)); // too long a name
    CHECK_FALSE(decode(encode(Roster{{"KESTREL"}}), got));                     // another kind
    // Below -1 is a blank; the largest figure still crosses.
    REQUIRE(decode(encode(Banked{{-7, std::numeric_limits<int>::max()}, -1}), got));
    CHECK(got.seats == std::vector<int>{-1, std::numeric_limits<int>::max() - 1});
}

TEST_CASE("The roster and a player's requests cross whole; anything else is refused") {
    const Roster roster{{"KESTREL", "", "WREN"}};
    Roster got;
    REQUIRE(decode(encode(roster), got));
    CHECK(got == roster);
    const std::vector<std::uint8_t> bytes = encode(roster);
    for (std::size_t n = 0; n < bytes.size(); ++n) {
        CHECK_FALSE(decode(std::span<const std::uint8_t>(bytes.data(), n), got));
    }
    std::vector<std::uint8_t> padded = bytes;
    padded.push_back(0);
    CHECK_FALSE(decode(padded, got));
    CHECK_FALSE(decode(encode(Roster{std::vector<std::string>(65, "A")}), got)); // too many seats
    CHECK_FALSE(decode(encode(Roster{{std::string(80, 'A')}}), got));            // too long a name

    for (const Request r :
         {Request::TakeOff, Request::AimForgiving, Request::AimStrict, Request::AimAuto}) {
        Request back = Request::TakeOff;
        REQUIRE(decode(encode(r), back));
        CHECK(back == r);
    }
    std::vector<std::uint8_t> unknown = encode(Request::TakeOff);
    unknown[1] = 99;
    Request r;
    CHECK_FALSE(decode(unknown, r));
    CHECK_FALSE(decode(std::span<const std::uint8_t>(unknown.data(), 1), r));
    // The aim rules and their requests, both ways.
    for (const HeightRule rule : {HeightRule::Forgiving, HeightRule::Strict, HeightRule::AutoAim}) {
        CHECK(requested_aim(aim_request(rule)) == rule);
    }
    CHECK_FALSE(requested_aim(Request::TakeOff));
}
