#include "core/net_msg.hpp"

#include <algorithm>
#include <bit>
#include <limits>
#include <utility>

#include "core/slots.hpp"

namespace wof {
namespace {

constexpr std::size_t kVersionMax = 40;
constexpr std::size_t kTextMax = 1u << 20; // tuning.txt or a save: a megabyte at most

} // namespace

// --- Bytes ------------------------------------------------------------------------------------

void ByteWriter::u8(std::uint8_t v) {
    out_.push_back(v);
}

void ByteWriter::u16(std::uint16_t v) {
    u8(static_cast<std::uint8_t>(v & 0xffu));
    u8(static_cast<std::uint8_t>(v >> 8u));
}

void ByteWriter::u32(std::uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) {
        u8(static_cast<std::uint8_t>((v >> (8u * i)) & 0xffu));
    }
}

void ByteWriter::u64(std::uint64_t v) {
    u32(static_cast<std::uint32_t>(v & 0xffffffffu));
    u32(static_cast<std::uint32_t>(v >> 32u));
}

void ByteWriter::i8(std::int8_t v) {
    u8(static_cast<std::uint8_t>(v));
}

void ByteWriter::f32(float v) {
    u32(std::bit_cast<std::uint32_t>(v));
}

void ByteWriter::varint(std::uint32_t v) {
    while (v >= 0x80u) {
        u8(static_cast<std::uint8_t>((v & 0x7fu) | 0x80u));
        v >>= 7u;
    }
    u8(static_cast<std::uint8_t>(v));
}

void ByteWriter::str(std::string_view s) {
    varint(static_cast<std::uint32_t>(s.size()));
    for (const char c : s) {
        u8(static_cast<std::uint8_t>(c));
    }
}

void ByteWriter::bytes(std::span<const std::uint8_t> b) {
    out_.insert(out_.end(), b.begin(), b.end());
}

bool ByteReader::have(std::size_t n) noexcept {
    if (!ok_ || in_.size() - at_ < n) {
        ok_ = false;
        return false;
    }
    return true;
}

std::uint8_t ByteReader::u8() noexcept {
    return have(1) ? in_[at_++] : 0;
}

std::uint16_t ByteReader::u16() noexcept {
    const std::uint16_t lo = u8();
    const std::uint16_t hi = u8();
    return static_cast<std::uint16_t>(lo | (hi << 8u));
}

std::uint32_t ByteReader::u32() noexcept {
    std::uint32_t v = 0;
    for (unsigned i = 0; i < 4; ++i) {
        v |= static_cast<std::uint32_t>(u8()) << (8u * i);
    }
    return v;
}

std::uint64_t ByteReader::u64() noexcept {
    const std::uint64_t lo = u32();
    const std::uint64_t hi = u32();
    return lo | (hi << 32u);
}

std::int8_t ByteReader::i8() noexcept {
    return static_cast<std::int8_t>(u8());
}

float ByteReader::f32() noexcept {
    return std::bit_cast<float>(u32());
}

std::uint32_t ByteReader::varint() noexcept {
    std::uint32_t v = 0;
    for (unsigned shift = 0; shift < 35; shift += 7) {
        const std::uint8_t b = u8();
        v |= static_cast<std::uint32_t>(b & 0x7fu) << shift;
        if ((b & 0x80u) == 0) {
            return v;
        }
    }
    fail(); // more than five bytes: no u32
    return 0;
}

std::string ByteReader::str(std::size_t cap) {
    const std::uint32_t n = varint();
    if (n > cap || !have(n)) {
        fail();
        return {};
    }
    std::string s(reinterpret_cast<const char*>(in_.data() + at_), n);
    at_ += n;
    return s;
}

void ByteReader::bytes(std::span<std::uint8_t> out) noexcept {
    if (!have(out.size())) {
        std::fill(out.begin(), out.end(), std::uint8_t{0});
        return;
    }
    std::copy(in_.begin() + static_cast<std::ptrdiff_t>(at_),
              in_.begin() + static_cast<std::ptrdiff_t>(at_ + out.size()), out.begin());
    at_ += out.size();
}

// --- Commands ---------------------------------------------------------------------------------

void write_command(ByteWriter& w, const InputCommand& c) {
    w.i8(c.turn);
    w.i8(c.pitch);
    w.i8(c.throttle);
    const bool flags[] = {c.guns,       c.cannons, c.heavy, c.switch_heavy, c.next_wave,
                          c.extinguish, c.sos,     c.tight, c.pitch_follows};
    std::uint16_t word = 0;
    for (unsigned i = 0; i < 9; ++i) {
        word = static_cast<std::uint16_t>(word | (flags[i] ? 1u << i : 0u));
    }
    word = static_cast<std::uint16_t>(word | (static_cast<unsigned>(c.level) << 9u));
    w.u16(word);
}

InputCommand read_command(ByteReader& r) noexcept {
    InputCommand c;
    c.turn = r.i8();
    c.pitch = r.i8();
    c.throttle = r.i8();
    const std::uint16_t word = r.u16();
    const auto bit = [word](unsigned i) { return ((word >> i) & 1u) != 0; };
    c.guns = bit(0);
    c.cannons = bit(1);
    c.heavy = bit(2);
    c.switch_heavy = bit(3);
    c.next_wave = bit(4);
    c.extinguish = bit(5);
    c.sos = bit(6);
    c.tight = bit(7);
    c.pitch_follows = bit(8);
    const unsigned level = (word >> 9u) & 0x7u;
    if (level > static_cast<unsigned>(AutoLevel::Joystick) || (word >> 12u) != 0) {
        r.fail(); // no such auto-level, or bits nothing uses
        return {};
    }
    c.level = static_cast<AutoLevel>(level);
    return c;
}

// --- Messages ---------------------------------------------------------------------------------

MsgKind msg_kind(std::span<const std::uint8_t> msg) noexcept {
    return msg.empty() ? MsgKind{} : static_cast<MsgKind>(msg[0]);
}

ByteWriter start_msg(MsgKind kind) {
    ByteWriter w;
    w.u8(static_cast<std::uint8_t>(kind));
    return w;
}

bool open_msg(std::span<const std::uint8_t> msg, MsgKind kind, ByteReader& r) {
    r = ByteReader(msg);
    return r.u8() == static_cast<std::uint8_t>(kind);
}

std::vector<std::uint8_t> encode(const Hello& m) {
    ByteWriter w = start_msg(MsgKind::Hello);
    w.u32(m.protocol);
    w.str(m.version);
    w.str(m.name);
    w.bytes(m.key);
    w.bytes(m.exchange);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Hello& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Hello, r)) {
        return false;
    }
    Hello m;
    m.protocol = r.u32();
    m.version = r.str(kVersionMax);
    m.name = r.str(kSlotNameMax);
    r.bytes(m.key);
    r.bytes(m.exchange);
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

bool peek_hello(std::span<const std::uint8_t> msg, std::uint32_t& protocol, std::string& version) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Hello, r)) {
        return false;
    }
    const std::uint32_t p = r.u32();
    std::string v = r.str(kVersionMax);
    if (!r.ok()) {
        return false;
    }
    protocol = p;
    version = std::move(v);
    return true;
}

std::vector<std::uint8_t> encode(const Challenge& m) {
    ByteWriter w = start_msg(MsgKind::Challenge);
    w.bytes(m.nonce);
    w.u8(m.password ? 1 : 0);
    w.bytes(m.host_key);
    w.bytes(m.exchange);
    w.bytes(m.host_signature);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Challenge& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Challenge, r)) {
        return false;
    }
    Challenge m;
    r.bytes(m.nonce);
    const std::uint8_t password = r.u8();
    r.bytes(m.host_key);
    r.bytes(m.exchange);
    r.bytes(m.host_signature);
    if (!r.done() || password > 1) {
        return false;
    }
    m.password = password == 1;
    out = m;
    return true;
}

std::vector<std::uint8_t> encode(const Proof& m) {
    ByteWriter w = start_msg(MsgKind::Proof);
    w.bytes(m.signature);
    w.bytes(m.password);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Proof& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Proof, r)) {
        return false;
    }
    Proof m;
    r.bytes(m.signature);
    r.bytes(m.password);
    if (!r.done()) {
        return false;
    }
    out = m;
    return true;
}

std::vector<std::uint8_t> encode(const Refuse& m) {
    ByteWriter w = start_msg(MsgKind::Refuse);
    w.u8(static_cast<std::uint8_t>(m.reason));
    w.str(m.host_version);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Refuse& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Refuse, r)) {
        return false;
    }
    Refuse m;
    const std::uint8_t reason = r.u8(); // any: a newer reason reads as plain REFUSED
    m.host_version = r.str(kVersionMax);
    if (!r.done()) {
        return false;
    }
    m.reason = static_cast<RefuseReason>(reason);
    out = std::move(m);
    return true;
}

std::string refuse_text(const Refuse& r, std::string_view our_version) {
    switch (r.reason) {
    case RefuseReason::Version:
    case RefuseReason::Protocol:
        return "THE HOST RUNS v" + r.host_version + "; YOU HAVE v" + std::string(our_version);
    case RefuseReason::Password:
        return "WRONG PASSWORD";
    case RefuseReason::Full:
        return "THE GAME IS FULL";
    case RefuseReason::Banned:
        return "YOU'RE BANNED FROM THIS GAME";
    case RefuseReason::NotListed:
        return "THE HOST ONLY LETS LISTED PLAYERS IN";
    case RefuseReason::Ping:
        return "PING TOO HIGH: OVER THE HOST'S LIMIT";
    case RefuseReason::Name:
        return "THAT NAME IS TAKEN HERE";
    case RefuseReason::BadProof:
        return "YOUR KEY DIDN'T CHECK OUT";
    case RefuseReason::Closed:
        return "THE HOST ISN'T TAKING PLAYERS NOW";
    }
    return "REFUSED";
}

std::string refuse_advice(RefuseReason r) {
    switch (r) {
    case RefuseReason::Version:
    case RefuseReason::Protocol:
        return "Switch versions in the launcher.";
    case RefuseReason::NotListed:
        return "Ask the host to add your IP to their list.";
    case RefuseReason::Name:
        return "Change it with Pilot name on the Multiplayer menu.";
    default:
        return "";
    }
}

std::vector<std::uint8_t> encode(const Welcome& m) {
    ByteWriter w = start_msg(MsgKind::Welcome);
    w.u8(m.seat);
    w.u8(m.max_players);
    w.str(m.tuning);
    w.str(m.save);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Welcome& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Welcome, r)) {
        return false;
    }
    Welcome m;
    m.seat = r.u8();
    m.max_players = r.u8();
    m.tuning = r.str(kTextMax);
    m.save = r.str(kTextMax);
    if (!r.done() || m.max_players == 0 || m.seat >= m.max_players) {
        return false;
    }
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode(const Inputs& m) {
    ByteWriter w = start_msg(MsgKind::Inputs);
    w.u32(m.first);
    w.u32(m.seen);
    w.u8(static_cast<std::uint8_t>(std::min(m.commands.size(), kMaxInputs)));
    for (std::size_t i = 0; i < m.commands.size() && i < kMaxInputs; ++i) {
        write_command(w, m.commands[i]);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Inputs& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Inputs, r)) {
        return false;
    }
    Inputs m;
    m.first = r.u32();
    m.seen = r.u32();
    const std::uint8_t n = r.u8();
    if (n > kMaxInputs) {
        return false;
    }
    for (std::uint8_t i = 0; i < n; ++i) {
        m.commands.push_back(read_command(r));
    }
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode_bye() {
    return start_msg(MsgKind::Bye).take();
}

namespace {

// A figure that may be -1 (none), as a varint of one more.
void write_figure(ByteWriter& w, int v) {
    w.varint(
        static_cast<std::uint32_t>(std::clamp(v, -1, std::numeric_limits<int>::max() - 1) + 1));
}
[[nodiscard]] int read_figure(ByteReader& r) noexcept {
    const std::uint32_t v = r.varint();
    if (v > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
        r.fail();
        return -1;
    }
    return static_cast<int>(v) - 1;
}

} // namespace

std::vector<std::uint8_t> encode(const Banked& m) {
    ByteWriter w = start_msg(MsgKind::Banked);
    w.varint(static_cast<std::uint32_t>(m.seats.size()));
    for (const int v : m.seats) {
        write_figure(w, v);
    }
    write_figure(w, m.vault);
    w.varint(static_cast<std::uint32_t>(m.left.size()));
    for (const std::string& n : m.left) {
        w.str(n);
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Banked& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Banked, r)) {
        return false;
    }
    Banked m;
    const std::uint32_t n = r.varint();
    if (n > 64) {
        return false;
    }
    for (std::uint32_t i = 0; i < n && r.ok(); ++i) {
        m.seats.push_back(read_figure(r));
    }
    m.vault = read_figure(r);
    const std::uint32_t gone = r.varint();
    if (gone > 64) {
        return false;
    }
    for (std::uint32_t i = 0; i < gone && r.ok(); ++i) {
        m.left.push_back(r.str(kSlotNameMax));
    }
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode(const Roster& m) {
    ByteWriter w = start_msg(MsgKind::Roster);
    w.varint(static_cast<std::uint32_t>(m.names.size()));
    for (const std::string& n : m.names) {
        w.str(n);
    }
    w.u32(m.bots);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Roster& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Roster, r)) {
        return false;
    }
    Roster m;
    const std::uint32_t n = r.varint();
    if (n > 64) {
        return false;
    }
    for (std::uint32_t i = 0; i < n && r.ok(); ++i) {
        m.names.push_back(r.str(kSlotNameMax));
    }
    m.bots = r.u32();
    if (!r.done()) {
        return false;
    }
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode(const PingCheck& m) {
    ByteWriter w = start_msg(MsgKind::PingCheck);
    w.u8(m.n);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, PingCheck& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::PingCheck, r)) {
        return false;
    }
    PingCheck m;
    m.n = r.u8();
    if (!r.done()) {
        return false;
    }
    out = m;
    return true;
}

std::vector<std::uint8_t> encode(const SaveText& m, MsgKind kind) {
    ByteWriter w = start_msg(kind);
    w.u8(static_cast<std::uint8_t>(m.nation));
    w.str(m.progress);
    w.varint(m.change);
    w.u8(m.refused ? 1 : 0);
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, MsgKind kind, SaveText& out) {
    if (kind != MsgKind::SaveUpdate && kind != MsgKind::SaveChange) {
        return false;
    }
    ByteReader r(msg);
    if (!open_msg(msg, kind, r)) {
        return false;
    }
    SaveText m;
    const std::uint8_t nation = r.u8();
    m.progress = r.str(kSaveTextMax);
    m.change = r.varint();
    const std::uint8_t refused = r.u8();
    m.refused = refused == 1;
    if (!r.done() || refused > 1 ||
        std::none_of(kRosterNations.begin(), kRosterNations.end(),
                     [nation](Nation n) { return static_cast<std::uint8_t>(n) == nation; })) {
        return false;
    }
    m.nation = static_cast<Nation>(nation);
    out = std::move(m);
    return true;
}

std::vector<std::uint8_t> encode(Request req) {
    ByteWriter w = start_msg(MsgKind::Request);
    w.u8(static_cast<std::uint8_t>(req));
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Request& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Request, r)) {
        return false;
    }
    const std::uint8_t v = r.u8();
    if (!r.done() || v > static_cast<std::uint8_t>(Request::HangarDone)) {
        return false;
    }
    out = static_cast<Request>(v);
    return true;
}

std::vector<std::uint8_t> encode_lan_query() {
    ByteWriter w = start_msg(MsgKind::LanQuery);
    w.u32(kLanMagic);
    w.u32(kNetProtocol);
    std::vector<std::uint8_t> q = w.take();
    q.resize(kLanQueryBytes, 0); // as big as an answer: no use for multiplying traffic
    return q;
}

bool decode_lan_query(std::span<const std::uint8_t> msg) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::LanQuery, r)) {
        return false;
    }
    const std::uint32_t magic = r.u32();
    (void)r.u32(); // the asker's protocol: a host answers anyway, and the list greys another one
    // Padded to at least kLanQueryBytes (the rest is zeros, or whatever a newer query adds).
    return r.ok() && msg.size() >= kLanQueryBytes && magic == kLanMagic;
}

std::vector<std::uint8_t> encode(const LanReply& m) {
    ByteWriter w = start_msg(MsgKind::LanReply);
    w.u32(kLanMagic);
    w.u32(m.protocol);
    w.str(m.version);
    w.str(m.host);
    w.u8(m.mode);
    w.u8(m.players);
    w.u8(m.max_players);
    w.u8(m.password ? 1 : 0);
    w.u16(m.port);
    w.str(std::string_view(m.save).substr(0, kSlotNameMax)); // (#361; clipped as it is read)
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, LanReply& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::LanReply, r)) {
        return false;
    }
    LanReply m;
    const std::uint32_t magic = r.u32();
    m.protocol = r.u32();
    m.version = r.str(kVersionMax);
    m.host = r.str(kSlotNameMax);
    m.mode = r.u8();
    m.players = r.u8();
    m.max_players = r.u8();
    const std::uint8_t password = r.u8();
    m.port = r.u16();
    if (r.ok() && !r.done()) {
        m.save = r.str(kSlotNameMax); // a co-op save's name (protocol 9)
    }
    // Whatever a newer host adds after is skipped (ok, not done), so it still lists, greyed.
    if (!r.ok() || magic != kLanMagic || password > 1) {
        return false;
    }
    m.password = password == 1;
    out = std::move(m);
    return true;
}

namespace {

std::vector<std::uint8_t> tagged(std::string_view tag, std::span<const std::uint8_t> body) {
    std::vector<std::uint8_t> m(tag.begin(), tag.end());
    m.insert(m.end(), body.begin(), body.end());
    return m;
}

} // namespace

std::vector<std::uint8_t> join_record(const Nonce& nonce, bool password, const Hello& hello,
                                      const PublicKey& host, const Exchange& host_exchange) {
    ByteWriter w;
    w.u32(kNetProtocol);
    w.bytes(nonce);
    w.u8(password ? 1 : 0);
    w.u32(hello.protocol);
    w.str(hello.version); // (strings carry their length: no two field lists read the same)
    w.str(hello.name);
    w.bytes(hello.key);
    w.bytes(hello.exchange);
    w.bytes(host);
    w.bytes(host_exchange);
    return tagged("WOF join record v3", w.data());
}

std::vector<std::uint8_t> signed_by_player(const Hash& record) {
    return tagged("WOF join v3: the player", record);
}

std::vector<std::uint8_t> signed_by_host(const Hash& record) {
    return tagged("WOF join v3: the host", record);
}

std::array<std::uint8_t, 24> seal_nonce(std::uint64_t counter, std::uint8_t channel) noexcept {
    std::array<std::uint8_t, 24> n{};
    for (std::size_t i = 0; i < 8; ++i) {
        n[i] = static_cast<std::uint8_t>((counter >> (8u * i)) & 0xffu);
    }
    n[8] = channel;
    return n;
}

std::string to_hex(std::span<const std::uint8_t> b) {
    constexpr char kDigits[] = "0123456789abcdef";
    std::string s;
    s.reserve(b.size() * 2);
    for (const std::uint8_t v : b) {
        s += kDigits[v >> 4u];
        s += kDigits[v & 0xfu];
    }
    return s;
}

bool from_hex(std::string_view s, std::span<std::uint8_t> out) noexcept {
    if (s.size() != out.size() * 2) {
        return false;
    }
    const auto digit = [](char c) -> int {
        return c >= '0' && c <= '9'   ? c - '0'
               : c >= 'a' && c <= 'f' ? c - 'a' + 10
               : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                      : -1;
    };
    for (std::size_t i = 0; i < out.size(); ++i) {
        const int hi = digit(s[2 * i]);
        const int lo = digit(s[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        out[i] = static_cast<std::uint8_t>(hi * 16 + lo);
    }
    return true;
}

} // namespace wof

namespace wof {

Request aim_request(HeightRule rule) noexcept {
    switch (rule) {
    case HeightRule::Strict:
        return Request::AimStrict;
    case HeightRule::AutoAim:
        return Request::AimAuto;
    case HeightRule::Forgiving:
        break;
    }
    return Request::AimForgiving;
}

std::optional<HeightRule> requested_aim(Request r) noexcept {
    switch (r) {
    case Request::AimForgiving:
        return HeightRule::Forgiving;
    case Request::AimStrict:
        return HeightRule::Strict;
    case Request::AimAuto:
        return HeightRule::AutoAim;
    case Request::TakeOff:
    case Request::Ready:
    case Request::NotReady:
    case Request::HangarDone:
        break;
    }
    return std::nullopt;
}

} // namespace wof
