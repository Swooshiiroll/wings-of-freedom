#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/input.hpp"
#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

// Multiplayer's messages (design/multiplayer.md, The network): their bytes, written and read
// here with no I/O, so the tests pin them. src/net sends them.

// The messages' version: a change to any message bumps it, and a host refuses a player whose
// protocol differs, as it does another game version.
// 2: the lobby; 3: the secure connection; 4: multiplayer saves; 5: the host's powers (#338);
// 6: armour by zone's six more fit parts in every plane's fits (#315), and GameStart's co-op
// opening flag (#233); 7: the game rules in GameStart, the runway's windows in the snapshot, a
// seat's own SOS, and each flak gun's nation (#361); 8: the game rules in the lobby message, in
// place of its enemy, friendly fire, penalty, aim and collisions (#361, step 2C); 9: the co-op
// save's name in the lobby message and the LAN reply (design/coop_saves.md); 10: a SaveUpdate says
// whether the host refused the Hangar change it answers (INSUFFICIENT FUNDS, coop_saves.md); 11:
// bots (#361 step 3): a bot's mark in the lobby message's seats, the roster's and the snapshot's;
// 12: a bot saying no to an SOS (EventKind::SosRefused, #361 step 3B); 13: Banked, each seat's
// points to spend and the vault (#380); 14: a round's gun slot and a round hit's, for the guns'
// sounds (#408); 15: Japan's twelve fighters in the plane list (design/japan.md), as a plane
// crosses as its number, and Japan's tick in the game rules; 16: the kill feed's losses
// (EventKind::PlaneLost, #469); 17: the XF-77 Starling in the plane list
// (design/planes/xwing.md), as a plane crosses as its number.
inline constexpr std::uint32_t kNetProtocol = 17;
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
// A one-time public key for a join's key exchange (X25519, design/multiplayer.md, The secure
// connection).
using Exchange = std::array<std::uint8_t, 32>;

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
    Proof,     // player to host, sealed: the signed join record, and the password's hash
    Welcome,   // host to player: in, in this seat
    Refuse,    // host to player: not in, and why
    Inputs,    // player to host: the last few ticks' commands
    Bye,       // either way: leaving
    LanQuery,  // a player's broadcast: any games here?
    LanReply,  // a host's answer
    // The game itself (core/net_sync.hpp).
    GameStart,  // host to player: the battle's setup
    Snapshot,   // host to player, 30 times a second: the world now
    Events,     // host to player: a tick's events
    FlakGuns,   // host to player: the enemy's guns on the ground, when they change
    Roster,     // host to player: every seat's pilot, when one joins or leaves
    Request,    // player to host: something that isn't a command (take off now)
    Lobby,      // host to player: the lobby, when it changes (core/lobby.hpp)
    SaveUpdate, // host to player: their multiplayer save (SaveText)
    SaveChange, // player to host: their Hangar's changes to it (SaveText)
    FitChange, // host to player: a seat's plane and fits, for its next take-off (core/net_sync.hpp)
    PingCheck, // host to joiner, and back at once: the ping limit's measure (#338 PR 7)
    Banked,    // host to player: each seat's points to spend, and the vault, when they change
};
// The kind a message starts with, or none (0) for one too short.
[[nodiscard]] MsgKind msg_kind(std::span<const std::uint8_t> msg) noexcept;
// A message of `kind` to write; and a reader past a message's kind byte, false if it's another
// kind.
[[nodiscard]] ByteWriter start_msg(MsgKind kind);
[[nodiscard]] bool open_msg(std::span<const std::uint8_t> msg, MsgKind kind, ByteReader& r);

// Hello's first fields, its protocol and the game's version, never move: a host reads just those
// (peek_hello) to refuse another version with its message, whatever else a newer Hello holds.
struct Hello {
    std::uint32_t protocol = kNetProtocol;
    std::string version; // the game's (WOF_BUILD)
    std::string name;
    PublicKey key{};
    Exchange exchange{}; // the player's one-time key for this join
    friend bool operator==(const Hello&, const Hello&) = default;
};
struct Challenge {
    Nonce nonce{};
    bool password = false;      // the game has one: answer with its hash
    PublicKey host_key{};       // the host's own key
    Exchange exchange{};        // the host's one-time key for this join
    Signature host_signature{}; // the host's, over the join's record (signed_by_host)
    friend bool operator==(const Challenge&, const Challenge&) = default;
};
// Sent sealed, under the keys the join agreed.
struct Proof {
    Signature signature{}; // the player's, over the join's record (signed_by_player)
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
// Refuse's layout never changes, and any reason byte is read: an older game shows a newer reason
// as plain REFUSED.
struct Refuse {
    RefuseReason reason = RefuseReason::Version;
    std::string host_version;
    friend bool operator==(const Refuse&, const Refuse&) = default;
};
// What a refused player is told: THE HOST RUNS v0.1.2; YOU HAVE v0.1.1.
[[nodiscard]] std::string refuse_text(const Refuse& r, std::string_view our_version);
// And what they can do about it, under that ("" for nothing to say).
[[nodiscard]] std::string refuse_advice(RefuseReason r);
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
// A LAN answer: its protocol and version first, and anything a newer one adds after is skipped, so
// a host of another version still shows in the list, greyed.
struct LanReply {
    std::uint32_t protocol = kNetProtocol;
    std::string version;
    std::string host;
    std::uint8_t mode = 0;
    std::uint8_t players = 0;
    std::uint8_t max_players = 8;
    bool password = false;
    std::uint16_t port = kDefaultPort;
    std::string save{}; // the co-op save it plays (design/coop_saves.md); after the rest
    friend bool operator==(const LanReply&, const LanReply&) = default;
};

[[nodiscard]] std::vector<std::uint8_t> encode(const Hello& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Challenge& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Proof& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Refuse& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Welcome& m);
[[nodiscard]] std::vector<std::uint8_t> encode(const Inputs& m);
[[nodiscard]] std::vector<std::uint8_t> encode_bye();

// Every seat's pilot name, by seat ("" for an empty seat), and which are bots' (a bit per seat,
// #361 step 3: a bot coming or going isn't news).
struct Roster {
    std::vector<std::string> names;
    std::uint32_t bots = 0;
    friend bool operator==(const Roster&, const Roster&) = default;
};
[[nodiscard]] std::vector<std::uint8_t> encode(const Roster& m);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Roster& out);

// The players' table's BANKED (#380, owner 2026-12-17): by seat, the points its player can spend,
// their save's for the nation they fly (-1: none shown, for a seat that never had a save, a bot's
// own, one whose save isn't found yet, or any seat under Banks Shared). Under Banks Shared, the
// co-op save's vault (-1 if not). And by seat, the name of a pilot who left in the air while their
// plane falls ("" for none; owner 2026-12-18): the roster has cleared it, and their row keeps it,
// with their figure in `seats` as it was (core/mp_screens.hpp table_keep, the host's).
struct Banked {
    std::vector<int> seats;
    int vault = -1;
    std::vector<std::string> left{};
    friend bool operator==(const Banked&, const Banked&) = default;
};
[[nodiscard]] std::vector<std::uint8_t> encode(const Banked& m);
// False for a message cut short, too long, with more than 64 seats or too long a name.
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Banked& out);

// A player's multiplayer save between the host and their game (#338, PR 6b): the nation tab and
// the progress, in progress.txt's text (core/progress.hpp). As a SaveUpdate, the host's copy, to
// the player; as a SaveChange, the player's Hangar's, to the host (core/mp_files.hpp checks it).
// `change` numbers them: a SaveChange's is the Hangar's count of changes sent (1, 2, ...), and a
// SaveUpdate's the last change the host has taken (0 for none), so the player's game knows the
// answer to its last change from an update the host sent of its own (a landing banked).
struct SaveText {
    Nation nation = Nation::US;
    std::string progress;
    std::uint32_t change = 0;
    // A SaveUpdate's: the host refused that change (it costs more than the points, or the vault,
    // hold now: a teammate spent it first), and the player's Hangar says INSUFFICIENT FUNDS (owner,
    // design/coop_saves.md). Always false in a SaveChange.
    bool refused = false;
    friend bool operator==(const SaveText&, const SaveText&) = default;
};
// The same save, whatever their numbers.
[[nodiscard]] inline bool same_save(const SaveText& a, const SaveText& b) noexcept {
    return a.nation == b.nation && a.progress == b.progress;
}
inline constexpr std::size_t kSaveTextMax = 1u << 16;
[[nodiscard]] std::vector<std::uint8_t> encode(const SaveText& m, MsgKind kind);
// False for another kind (`kind` is SaveUpdate or SaveChange), a nation not on the roster, or a
// message cut short or too long.
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, MsgKind kind, SaveText& out);

// The ping limit's measure (#338 PR 7): the host sends a joiner whose key checked out kPingChecks
// of these one at a time, sealed, and the joiner sends each straight back. `n` tells them apart.
struct PingCheck {
    std::uint8_t n = 0;
    friend bool operator==(const PingCheck&, const PingCheck&) = default;
};
[[nodiscard]] std::vector<std::uint8_t> encode(const PingCheck& m);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, PingCheck& out);

// A player's request to the host, sent reliably.
enum class Request : std::uint8_t {
    TakeOff, // at base: take off now, before the time there is up
    // Your own aim height rule (Options): how the host judges your rounds (design/multiplayer.md).
    AimForgiving,
    AimStrict,
    AimAuto,
    // In the lobby: Ready, or not (design/multiplayer.md, The lobby).
    Ready,
    NotReady,
    // A late joiner out of the Hangar: take off at the wave's clear (core/seats.hpp).
    HangarDone,
};
// The request that sets an aim rule, and the rule a request sets (none for another request).
[[nodiscard]] Request aim_request(HeightRule rule) noexcept;
[[nodiscard]] std::optional<HeightRule> requested_aim(Request r) noexcept;
[[nodiscard]] std::vector<std::uint8_t> encode(Request r);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Request& out);
[[nodiscard]] std::vector<std::uint8_t> encode_lan_query();
[[nodiscard]] std::vector<std::uint8_t> encode(const LanReply& m);

// Each reads a whole message of its kind, or returns false (another kind, cut short, too long, or
// a bad value).
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Hello& out);
// Just a Hello's protocol and version, from any Hello, however much else it holds.
[[nodiscard]] bool peek_hello(std::span<const std::uint8_t> msg, std::uint32_t& protocol,
                              std::string& version);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Challenge& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Proof& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Refuse& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Welcome& out);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, Inputs& out);
[[nodiscard]] bool decode_lan_query(std::span<const std::uint8_t> msg);
[[nodiscard]] bool decode(std::span<const std::uint8_t> msg, LanReply& out);

// A LAN query is padded to the size of the largest answer, so the answer can't be used to multiply
// traffic aimed at someone else.
inline constexpr std::size_t kLanQueryBytes = 128;

// A join's record (design/multiplayer.md, The secure connection), the bytes both ends hash: a
// fixed tag and the protocol, the host's nonce and whether it asks for a password, the player's
// whole Hello (version, name, key and one-time key), and the host's key and one-time key. Both
// sign its hash, and the session's keys come from it: a third party relaying the join can't change
// any of it (not even the name you join under) and still have it agree.
[[nodiscard]] std::vector<std::uint8_t> join_record(const Nonce& nonce, bool password,
                                                    const Hello& hello, const PublicKey& host,
                                                    const Exchange& host_exchange);
// What each end signs: its own fixed tag, then the record's hash. Neither signature can be taken
// for the other's, nor for anything else.
[[nodiscard]] std::vector<std::uint8_t> signed_by_player(const Hash& record);
[[nodiscard]] std::vector<std::uint8_t> signed_by_host(const Hash& record);

// A sealed packet: its counter (8 bytes, little-endian), the encrypted message, then its 16-byte
// tamper check. Its nonce (24 bytes) is the counter and the channel, so none repeats under a key.
inline constexpr std::size_t kSealBytes = 8 + 16;
[[nodiscard]] std::array<std::uint8_t, 24> seal_nonce(std::uint64_t counter,
                                                      std::uint8_t channel) noexcept;

// Bytes as lower-case hex, and back (false for anything but hex of the right length).
[[nodiscard]] std::string to_hex(std::span<const std::uint8_t> b);
[[nodiscard]] bool from_hex(std::string_view s, std::span<std::uint8_t> out) noexcept;

} // namespace wof
