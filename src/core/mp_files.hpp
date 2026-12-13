#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "core/mp_screens.hpp"
#include "core/net_msg.hpp"
#include "core/progress.hpp"
#include "core/slots.hpp"

namespace wof {

// Multiplayer's files (design/multiplayer.md, Players, names and saves), as text, with no I/O:
// the game directory's `multiplayer.txt`, and the saves a host keeps in `mp_saves/`.

// Who you are: your pilot name and the secret seed your key pair comes from (src/net makes the
// pair). Keep the seed secret: a host only ever sees the public key. The same file remembers Host
// setup as you last left it, the password too (owner, 2026-12-13), and the last address you typed
// on Join.
struct MpIdentity {
    std::string name;
    std::array<std::uint8_t, 32> seed{};
    LobbySettings host;
    std::string address;
};
[[nodiscard]] std::string to_identity(const MpIdentity& id);
// False, with "line N: ..." in `errors`, if the text has no usable name or seed. A bad host
// setting or address is reported and left at its default.
bool from_identity(std::string_view text, MpIdentity& id, std::string& errors);

// A player's multiplayer save on a host: whose it is (name, key, last IP) and their progress, in
// the slot format.
struct MpSave {
    std::string pilot;
    PublicKey key{};
    std::string ip;
    Progress progress;
    SlotStamp stamp;
};
[[nodiscard]] std::string to_mp_save(const MpSave& s);
bool from_mp_save(std::string_view text, MpSave& s, std::string& errors, const Prices& prices = {});
// The file a save goes in, under mp_saves/: the key's first 8 bytes in hex.
[[nodiscard]] std::string mp_save_file(const PublicKey& key);

// Which save is a joining player's (owner, 2026-12-12): the one with their key; else, for a lost
// key, the one with their name (any case) from the same IP, handed to the new key; else none.
struct SaveMatch {
    int index = -1;     // in the host's saves; -1: a new player
    bool rekey = false; // found by name and IP: the save takes the new key
};
[[nodiscard]] SaveMatch match_save(const std::vector<MpSave>& saves, std::string_view name,
                                   const PublicKey& key, std::string_view ip) noexcept;

} // namespace wof
