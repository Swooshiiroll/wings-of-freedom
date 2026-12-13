#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/input.hpp"

namespace wof {

// Multiplayer's messages (design/multiplayer.md, The network): their bytes, written and read
// here with no I/O, so the tests pin them. src/net sends them.

// The messages' version: a change to any message bumps it, and a host refuses a player whose
// protocol differs, as it does another game version.
inline constexpr std::uint32_t kNetProtocol = 1;
inline constexpr std::uint16_t kDefaultPort = 47815;    // (proposed, design/multiplayer.md)
inline constexpr std::uint32_t kLanMagic = 0x4C464F57u; // "WOFL": a LAN query or reply
inline constexpr std::size_t kKeyBytes = 32;            // a public key
inline constexpr std::size_t kSignatureBytes = 64;
inline constexpr std::size_t kNonceBytes = 32;
inline constexpr std::size_t kHashBytes = 32;
inline constexpr std::size_t kMaxInputs = 8; // commands in one Inputs: the last few, against loss

using PublicKey = std::array<std::uint8_t, kKeyBytes>;
using Signature = std::array<std::uint8_t, kSignatureBytes>;
using Nonce = std::array<std::uint8_t, kNonceBytes>;
using Hash = std::array<std::uint8_t, kHashBytes>;

// Little-endian bytes, floats as their bits.
class ByteWriter {
  public:
    void u8(std::uint8_t v);
    void u16(std::uint16_t v);
    void u32(std::uint32_t v);
    void u64(std::uint64_t v);
    void i8(std::int8_t v);
    void f32(float v);
    void varint(std::uint32_t v); // 7 bits a byte
    void str(std::string_view s); // its length (varint), then its bytes
    void bytes(std::span<const std::uint8_t> b);
    [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept { return out_; }
    [[nodiscard]] std::vector<std::uint8_t> take() noexcept { return std::move(out_); }

  private:
    std::vector<std::uint8_t> out_;
};

// Reads what a ByteWriter wrote. Reading past the end, or a string past its cap, fails it, and a
// failed reader reads zeros from then on: check ok() (or done()) once at the end.
class ByteReader {
  public:
    explicit ByteReader(std::span<const std::uint8_t> in) noexcept : in_(in) {}
    std::uint8_t u8() noexcept;
    std::uint16_t u16() noexcept;
    std::uint32_t u32() noexcept;
    std::uint64_t u64() noexcept;
    std::int8_t i8() noexcept;
    float f32() noexcept;
    std::uint32_t varint() noexcept;
    std::string str(std::size_t cap);
    void bytes(std::span<std::uint8_t> out) noexcept;
    void fail() noexcept { ok_ = false; }
    [[nodiscard]] bool ok() const noexcept { return ok_; }
    // Read whole: nothing failed and nothing is left over.
    [[nodiscard]] bool done() const noexcept { return ok_ && at_ == in_.size(); }

  private:
    [[nodiscard]] bool have(std::size_t n) noexcept;
    std::span<const std::uint8_t> in_;
    std::size_t at_ = 0;
    bool ok_ = true;
};

// A player's command for one tick, in 5 bytes: the three axes and a word of flags.
void write_command(ByteWriter& w, const InputCommand& c);
[[nodiscard]] InputCommand read_command(ByteReader& r) noexcept;

enum class MsgKind : std::uint8_t {
    Hello = 1, // player to host: who they are
    Challenge, // host to player: prove it
    Proof,     // player to host: the signed nonce, and the password's hash
    Welcome,   // host to player: in, in this seat
    Refuse,    // host to player: not in, and why
    Inputs,    // player to host: the last few ticks' commands
    Bye,       // either way: leaving
    LanQuery,  // a player's broadcast: any games here?
    LanReply,  // a host's answer
};
// The kind a message starts with, or none (0) for one too short.
[[nodiscard]] MsgKind msg_kind(std::span<const std::uint8_t> msg) noexcept;

struct Hello {
    std::uint32_t protocol = kNetProtocol;
    std::string version; // the game's (WOF_BUILD)
    std::string name;
    PublicKey key{};
    friend bool operator==(const Hello&, const Hello&) = default;
};
struct Challenge {
    Nonce nonce{};
    bool password = false; // the game has one: answer with its hash
    friend bool operator==(const Challenge&, const Challenge&) = default;
};
struct Proof {
    Signature signature{}; // over the nonce and the player's key
    Hash password{};       // the password hashed with the nonce (zeros: none)
    friend bool operator==(const Proof&, const Proof&) = default;
};
enum class RefuseReason : std::uint8_t {
    Version,  // another game version
    Protocol, // another message protocol (and so another version)
    Password, // wrong or missing
    Full,
    Banned,
    NotListed, // the host lets only its whitelist in
    Ping,      // over the host's limit
    Name,      // a name another player already has
    BadProof,  // the signature didn't check out
    Closed,    // the host isn't taking players now
};
inline constexpr int kRefuseReasons = 10;
struct Refuse {
    RefuseReason reason = RefuseReason::Version;
    std::string host_version;
    friend bool operator==(const Refuse&, const Refuse&) = default;
};
// What a refused player is told: THE HOST RUNS v0.1.2; YOU HAVE v0.1.1.
[[nodiscard]] std::string refuse_text(const Refuse& r, std::string_view our_version);
struct Welcome {
    std::uint8_t seat = 0;
    std::uint8_t max_players = 8;
    std::string tuning; // the host's tuning.txt: everyone flies by its numbers
    std::string save;   // the player's multiplayer save there, as text
    friend bool operator==(const Welcome&, const Welcome&) = default;
};
struct Inputs {
    std::uint32_t first = 0;            // the first command's tick number
    std::vector<InputCommand> commands; // ticks first, first + 1, ... (at most kMaxInputs)
    std::uint32_t seen = 0;             // the last snapshot the player has
    friend bool operator==(const Inputs&, const Inputs&) = default;
};
struct LanReply {
    std::string host;
    std::uint8_t mode = 0;
    std::uint8_t players = 0;
    std::uint8_t max_players = 8;
    std::string version;
    bool password = false;
    std::uint16_t port = kDefaultPort;
    friend bool operator==(const LanReply&, const LanReply&) = default;
};

[[nodiscard]] std::vector<std::uint8_t> encode(const Hello& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Challenge& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Proof& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Refuse& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Welcome& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Inputs& m);
[[nodiscard]] std::vector<std::uint8_t> encode_bye();
[[nodiscard]] std::vector<std::uint8_t> encode_lan_query();
[[nodiscard]] std::vector<std::uint8_t> encode(const LanReply& m);

// Each reads a whole message of its kind, or returns false (another kind, cut short, too long, or
// a bad value).
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Hello& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Challenge& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Proof& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Refuse& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Welcome& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Inputs& out);
[[nodiscard]] bool decode_lan_query(std::span<const std::uint8_t> msg);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, LanReply& out);

// What a player signs to prove their key: the host's nonce, then their key.
[[nodiscard]] std::vector<std::uint8_t> proof_message(const Nonce& nonce, const PublicKey& key);

// Bytes as lower-case hex, and back (false for anything but hex of the right length).
[[nodiscard]] std::string to_hex(std::span<const std::uint8_t> b);
[[nodiscard]] bool from_hex(std::string_view s, std::span<std::uint8_t> out) noexcept;

} // namespace wof
