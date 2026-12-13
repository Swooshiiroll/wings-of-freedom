#include "core/lobby.hpp"

#include <algorithm>
#include <cmath>

#include "core/net_msg.hpp"
#include "core/slots.hpp"

namespace wof {

namespace {

constexpr int kMostSeats = 16; // Squadrons' most (phase 3); Co-op's is 8

bool seat_ok(const Lobby& l, int seat) noexcept {
    return seat >= 0 && static_cast<std::size_t>(seat) < l.seats.size();
}

} // namespace

Lobby open_lobby(const LobbySettings& settings, const std::string& host, PlaneId plane) {
    Lobby l;
    l.settings = settings;
    l.seats.resize(static_cast<std::size_t>(std::clamp(settings.max_players, 1, kMostSeats)));
    lobby_join(l, 0, host, plane);
    return l;
}

void lobby_join(Lobby& l, int seat, const std::string& name, PlaneId plane) {
    if (!seat_ok(l, seat)) {
        return;
    }
    l.seats[static_cast<std::size_t>(seat)] = LobbySeat{true, name, plane, false, 0};
    l.countdown_s = -1.0f; // someone new, not Ready yet
}

void lobby_leave(Lobby& l, int seat) noexcept {
    if (seat_ok(l, seat)) {
        l.seats[static_cast<std::size_t>(seat)] = LobbySeat{};
    }
}

void lobby_ready(Lobby& l, int seat, bool ready) noexcept {
    if (l.in_game || !seat_ok(l, seat) || !l.seats[static_cast<std::size_t>(seat)].taken) {
        return;
    }
    l.seats[static_cast<std::size_t>(seat)].ready = ready;
}

int lobby_count(const Lobby& l) noexcept {
    return static_cast<int>(
        std::count_if(l.seats.begin(), l.seats.end(), [](const LobbySeat& s) { return s.taken; }));
}

bool lobby_all_ready(const Lobby& l) noexcept {
    return lobby_count(l) > 0 &&
           std::all_of(l.seats.begin(), l.seats.end(),
                       [](const LobbySeat& s) { return !s.taken || s.ready; });
}

std::uint32_t lobby_taken(const Lobby& l) noexcept {
    std::uint32_t bits = 0;
    for (std::size_t s = 0; s < l.seats.size() && s < 32; ++s) {
        if (l.seats[s].taken) {
            bits |= 1u << s;
        }
    }
    return bits;
}

bool lobby_tick(Lobby& l, float dt, float full_s) noexcept {
    if (l.in_game || !lobby_all_ready(l)) {
        l.countdown_s = -1.0f;
        return false;
    }
    if (l.countdown_s < 0.0f) {
        l.countdown_s = std::max(0.0f, full_s);
    }
    l.countdown_s = std::max(0.0f, l.countdown_s - dt);
    return l.countdown_s <= 0.0f;
}

void lobby_start(Lobby& l) noexcept {
    l.in_game = true;
    l.countdown_s = -1.0f;
}

void lobby_end(Lobby& l) noexcept {
    l.in_game = false;
    l.countdown_s = -1.0f;
    for (LobbySeat& s : l.seats) {
        s.ready = false;
    }
}

std::vector<LobbyPlayer> lobby_players(const Lobby& l) {
    std::vector<LobbyPlayer> out;
    for (std::size_t s = 0; s < l.seats.size(); ++s) {
        const LobbySeat& seat = l.seats[s];
        if (seat.taken) {
            out.push_back(
                {seat.name, static_cast<int>(s), seat.plane, seat.ready, s == 0, seat.ping_ms});
        }
    }
    return out;
}

// --- The message ---------------------------------------------------------------------------------

std::vector<std::uint8_t> encode(const Lobby& l) {
    ByteWriter w = start_msg(MsgKind::Lobby);
    const LobbySettings& s = l.settings;
    w.u8(static_cast<std::uint8_t>(s.mode));
    w.u8(static_cast<std::uint8_t>(s.enemy));
    w.u8(static_cast<std::uint8_t>(s.enemy_height_rule));
    w.u8(static_cast<std::uint8_t>(std::clamp(s.max_players, 1, kMostSeats)));
    w.u8(static_cast<std::uint8_t>((s.friendly_fire ? 1u : 0u) | (s.teamkill_penalty ? 2u : 0u) |
                                   (s.enemy_collisions ? 4u : 0u) |
                                   (!s.password.empty() ? 8u : 0u) | (s.whitelist ? 16u : 0u) |
                                   (l.in_game ? 32u : 0u)));
    w.u16(static_cast<std::uint16_t>(std::clamp(s.ping_limit_ms, 0, 0xffff)));
    w.u16(static_cast<std::uint16_t>(std::clamp(s.port, 0, 0xffff)));
    // The countdown in tenths of a second, 0 when not running (it shows whole seconds).
    w.u16(static_cast<std::uint16_t>(
        l.countdown_s < 0.0f ? 0
                             : std::clamp(std::lround(l.countdown_s * 10.0f) + 1, 1L, 0xffffL)));
    w.varint(static_cast<std::uint32_t>(std::min<std::size_t>(l.seats.size(), kMostSeats)));
    for (std::size_t i = 0; i < l.seats.size() && i < kMostSeats; ++i) {
        const LobbySeat& seat = l.seats[i];
        w.u8(static_cast<std::uint8_t>((seat.taken ? 1u : 0u) | (seat.ready ? 2u : 0u)));
        if (seat.taken) {
            w.str(seat.name);
            w.u8(static_cast<std::uint8_t>(seat.plane));
            w.u16(static_cast<std::uint16_t>(std::clamp(seat.ping_ms, 0, 0xffff)));
        }
    }
    return w.take();
}

bool decode(std::span<const std::uint8_t> msg, Lobby& out) {
    ByteReader r(msg);
    if (!open_msg(msg, MsgKind::Lobby, r)) {
        return false;
    }
    Lobby l;
    LobbySettings& s = l.settings;
    const std::uint8_t mode = r.u8();
    const std::uint8_t enemy = r.u8();
    const std::uint8_t aim = r.u8();
    const std::uint8_t most = r.u8();
    const std::uint8_t flags = r.u8();
    s.ping_limit_ms = r.u16();
    s.port = r.u16();
    const std::uint16_t countdown = r.u16();
    const std::uint32_t seats = r.varint();
    if (!r.ok() || mode != static_cast<std::uint8_t>(MpMode::CoopEscalation) ||
        enemy > static_cast<std::uint8_t>(Nation::USSR) || aim >= kHeightRules || most < 1 ||
        most > kMostSeats || flags > 63 || seats > kMostSeats) {
        return false;
    }
    s.mode = static_cast<MpMode>(mode);
    s.enemy = static_cast<Nation>(enemy);
    s.enemy_height_rule = static_cast<HeightRule>(aim);
    s.max_players = most;
    s.friendly_fire = (flags & 1u) != 0;
    s.teamkill_penalty = (flags & 2u) != 0;
    s.enemy_collisions = (flags & 4u) != 0;
    s.password = (flags & 8u) != 0 ? kPasswordMark : "";
    s.whitelist = (flags & 16u) != 0;
    l.in_game = (flags & 32u) != 0;
    l.countdown_s = countdown == 0 ? -1.0f : static_cast<float>(countdown - 1) / 10.0f;
    for (std::uint32_t i = 0; i < seats && r.ok(); ++i) {
        LobbySeat seat;
        const std::uint8_t bits = r.u8();
        if (bits > 3) {
            return false;
        }
        seat.taken = (bits & 1u) != 0;
        seat.ready = (bits & 2u) != 0;
        if (seat.taken) {
            seat.name = r.str(kSlotNameMax);
            const std::uint8_t plane = r.u8();
            if (plane >= kPlaneTypes) {
                return false;
            }
            seat.plane = static_cast<PlaneId>(plane);
            seat.ping_ms = r.u16();
        }
        l.seats.push_back(std::move(seat));
    }
    if (!r.done()) {
        return false;
    }
    out = std::move(l);
    return true;
}

} // namespace wof
