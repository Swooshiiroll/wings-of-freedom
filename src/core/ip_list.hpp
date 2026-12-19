#pragma once

#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "core/net_msg.hpp"

namespace wof {

// The host's IP list (design/multiplayer.md, The host's powers; #338 PR 7): its bans, and the IPs
// its whitelist lets in. No I/O: multiplayer.txt keeps them (core/mp_files.hpp), and the host's
// game asks admit_refuses as each player's key checks out.

// One entry: an exact IPv4 address (no ranges, owner 2026-12-13), the pilot it was (empty for one
// typed in), and for a ban made by BAN or ADD PILOT their key too.
struct IpEntry {
    std::string ip;
    std::string pilot;
    std::optional<PublicKey> key;
    friend bool operator==(const IpEntry&, const IpEntry&) = default;
};

struct IpList {
    std::vector<IpEntry> bans;    // kept out in both modes
    std::vector<IpEntry> allowed; // whitelist mode: only these IPs come in
    friend bool operator==(const IpList&, const IpList&) = default;
};

// An IPv4 address as the list keeps it: four numbers 0-255, dot-separated, no leading zeros.
[[nodiscard]] bool ip_ok(std::string_view text) noexcept;

// Adds `e` unless the list has it already (the same IP and key); false if it had, or its IP isn't
// one.
bool add_entry(std::vector<IpEntry>& list, IpEntry e);

// Whether the lists keep out a player whose key checked out: banned by key or by IP (owner: by
// either), or in whitelist mode an IP not listed. `own`: the host's own PC, always let in by the
// whitelist (never by a ban of its own key, which can't be made). Nothing: they may come in.
[[nodiscard]] std::optional<RefuseReason> list_refuses(const IpList& lists, bool whitelist,
                                                       const PublicKey& key, std::string_view ip,
                                                       bool own) noexcept;
// Whether a status question (a saved server's, or the LAN list's) from `ip` gets an answer (#388,
// owner 2026-12-18): from anywhere, the internet too, but not from an IP the lists keep out (a
// ban's IP, or in whitelist mode one not listed), so to them the host shows OFFLINE. A question
// carries no key, so a ban counts by its IP alone. `own`: the host's own PC, always answered.
[[nodiscard]] bool status_answered(const IpList& lists, bool whitelist, std::string_view ip,
                                   bool own) noexcept;

// The ping limit's steps on Host setup (owner): OFF (0), then 50 to 300 ms.
inline constexpr std::array<int, 8> kPingSteps{0, 50, 75, 100, 150, 200, 250, 300};
// The step Left (-1) or Right (+1) of `ms`, staying at the ends; a value between steps goes to
// the nearest one that way.
[[nodiscard]] int ping_step(int ms, int dir) noexcept;
// How many pings a joiner is judged on, and their judged ping: the middle one (owner, 2026-12-13:
// one slow packet refuses nobody). -1 for none.
inline constexpr int kPingChecks = 3;
[[nodiscard]] int judged_ping(std::span<const int> samples);
// The pings are timed in each game's frame loop, up to a frame at each end over the network's own
// time: the limit allows one (owner, 2026-12-13: "take a frame off").
inline constexpr int kPingFrameMs = 17;
// Whether a joiner's pings put them over `limit_ms` (0: no limit): the middle one, less a frame.
[[nodiscard]] bool ping_over(std::span<const int> samples, int limit_ms);

} // namespace wof
