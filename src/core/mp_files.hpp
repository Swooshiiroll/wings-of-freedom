#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/ip_list.hpp"
#include "core/mp_screens.hpp"
#include "core/net_msg.hpp"
#include "core/progress.hpp"
#include "core/slots.hpp"
#include "core/world.hpp"

namespace wof {

// Multiplayer's files (design/multiplayer.md, Players, names and saves), as text, with no I/O:
// the game directory's `multiplayer.txt`, and the saves a host keeps in each co-op save's `pilots/`
// (design/coop_saves.md, in `mp_saves/coop/`; loose in `mp_saves/` before them).

// Who you are: your pilot name and the secret seed your key pair comes from (src/net makes the
// pair). Keep the seed secret: a host only ever sees the public key. The same file remembers Host
// setup as you last left it, the password too (owner, 2026-12-13), and the last address you typed
// on Join.
struct MpIdentity {
    std::string name;
    std::array<std::uint8_t, 32> seed{};
    LobbySettings host;
    std::string address;
    IpList lists; // the host's bans and whitelist (#338 PR 7)
};
[[nodiscard]] std::string to_identity(const MpIdentity& id);
// False, with "line N: ..." in `errors`, if the text has no usable name or seed. A bad host
// setting or address is reported and left at its default.
bool from_identity(std::string_view text, MpIdentity& id, std::string& errors);

// Join's saved servers (#388), in the game directory's `servers.txt`, a file of their own (owner,
// 2026-12-18: an older build rewriting multiplayer.txt would drop lines it doesn't know): one
// `server = <address> <name>` line each, in their order. Reading skips (and reports in `errors`,
// as "line N: ...") a line it can't use, and any past kMaxServers.
[[nodiscard]] std::string to_servers(const std::vector<SavedServer>& servers);
[[nodiscard]] std::vector<SavedServer> from_servers(std::string_view text, std::string& errors);

// A player's multiplayer save on a host: whose it is (name, key, last IP) and their progress, in
// the slot format.
struct MpSave {
    std::string pilot;
    PublicKey key{};
    std::string ip;
    Nation nation = Nation::US; // the nation tab: whose line the save flies from
    Progress progress;
    SlotStamp stamp;
};
[[nodiscard]] std::string to_mp_save(const MpSave& s);
// False only for a save without its key (whose it is unknown). Anything else it couldn't read (a
// newer version's line, say) goes in `errors`, and the rest is kept, as a slot's is.
bool from_mp_save(std::string_view text, MpSave& s, std::string& errors, const Prices& prices = {});

// One battle tick for a seat's save (#338, PR 6b): its landing banked into the nation of the plane
// flown (as singleplayer banks), and the paint looks that plane earned by singleplayer's goals
// (core/unlocks.hpp), its sortie's kills and `waves_cleared` the waves cleared since it took off.
// Nothing for an empty seat, a leaving one (its pilot gone, the seat perhaps someone else's now)
// or one not flying. The looks, bests and points are earned under any game rules (Red-Settings
// removed, #389). `vault`: under Banks Shared, the co-op save's vault (design/coop_saves.md),
// which takes the landing's points in place of the save. True if the save (or the vault) changed.
bool seat_save_tick(Progress& save, const World& w, int seat, int waves_cleared,
                    int* vault = nullptr);
// The players' table's BANKED (#380, owner 2026-12-17): for each of `seats` seats, the points its
// player can spend, their save's for its nation tab (the nation they fly), from `saves` by
// `seat_save` (a save's index, -1 for none: that seat's figure is -1; a seat its player left keeps
// their save there, and so their figure, until another takes it). Under Banks Shared (`vault`
// set) every seat's is -1 and the vault is the one figure.
[[nodiscard]] Banked banked_points(const std::vector<MpSave>& saves,
                                   const std::vector<int>& seat_save, std::size_t seats,
                                   const int* vault = nullptr);
// The file a save goes in, under a co-op save's pilots/: the key's first 8 bytes in hex.
[[nodiscard]] std::string mp_save_file(const PublicKey& key);

// Which save is a joining player's (owner, 2026-12-12): the one with their key; else, for a lost
// key, the one with their name (any case) from the same IP, handed to the new key; else none.
struct SaveMatch {
    int index = -1;     // in the host's saves; -1: a new player
    bool rekey = false; // found by name and IP: the save takes the new key
};
[[nodiscard]] SaveMatch match_save(const std::vector<MpSave>& saves, std::string_view name,
                                   const PublicKey& key, std::string_view ip) noexcept;
// The name rule (owner, 2026-12-13; design/multiplayer.md, The host's powers): a name belongs to
// the save that has it, so a joiner is refused when a save here has their name (any case) and
// isn't the one match_save finds for them (their key, or their name and IP). The pilots in the
// game are the session's to check.
[[nodiscard]] bool name_refused(const std::vector<MpSave>& saves, std::string_view name,
                                const PublicKey& key, std::string_view ip) noexcept;
// The host's SAVE (owner): the save at `from` (a lost key's) moves to the key, name and IP of the
// one at `to` (the new save its pilot came in with, under another name), which is removed. Returns
// the moved save's index afterwards (each index past `to` moves down one), or -1 for a bad pair.
int hand_save(std::vector<MpSave>& saves, int from, int to);

// What a save flies (its nation's chosen plane, the fits on it), and the paint that plane wears
// (one the save owns).
[[nodiscard]] Fit save_fit(const Progress& p, Nation n) noexcept;
[[nodiscard]] Look save_look(const Progress& p, Nation n) noexcept;

// The Hangar's changes to a save, from a player's game (#338, PR 6b): `wanted` is the save as
// their Hangar left it. The host makes the same purchases again, in order, on its own copy (planes,
// then fits, each at its price from `prices` and `weapon`), and takes the choices (the plane to
// fly, the fits on each, the paint) only where the save owns them. The points are the host's own
// count, never `wanted`'s (owner, 2026-12-13); paint looks and bests can't come this way (they're
// earned). False, and `save` unchanged, for anything else: a modified game can't buy what it
// can't afford, or pick what it doesn't own.
bool hangar_change(Progress& save, const Progress& wanted, const Prices& prices,
                   const WeaponParams& weapon);

// Banks Shared (design/coop_saves.md, owner): the co-op save's VAULT is the team's points, never
// split; anyone spends it, and what they buy goes in their own file.
// - The copy a player is sent: their save with every nation's points the vault, so the Hangar
//   prices against it as it does against points.
[[nodiscard]] Progress vault_view(Progress save, int vault);
// - A Hangar showing it: a purchase on one nation's tab takes the vault down on them all (each tab
//   to the lowest). True if a tab changed.
bool even_vault(Progress& p) noexcept;
// - The host's check of a Hangar's changes (hangar_change), paid from the vault: the purchases
//   replayed on the vault's view, what they cost on every tab together taken from `vault`, and the
//   save's own points left as they were. False, and nothing changed, for anything hangar_change
//   refuses or for more than the vault holds.
bool hangar_change_from_vault(Progress& save, const Progress& wanted, const Prices& prices,
                              const WeaponParams& weapon, int& vault);

} // namespace wof
