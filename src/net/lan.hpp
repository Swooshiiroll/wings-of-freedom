#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/net_msg.hpp"
#include "net/session.hpp"

namespace wof::net {

// A host's status (design/multiplayer.md, Connecting): asked on the game's port, which hosts answer
// on that same port (Host does it), with their name, mode, players, version and whether there's a
// password. Join asks each saved server by its address (#388); the LAN list's broadcast, ask(port),
// is hidden for now and kept for when it comes back.
struct LanGame {
    LanReply reply;
    std::string ip;         // where the answer came from
    std::uint16_t port = 0; // and from which port (a forwarded one can differ from reply.port)
};

// This PC's address on its network (the one its default route goes out of), for Host setup to
// show; "" if there's none. Call startup() first.
[[nodiscard]] std::string local_address();

// A host name's IPv4 address, as text ("203.0.113.7"; an address given as one comes back as it
// is), or "" if it can't be found. It waits on DNS, so the game calls it off the main thread (the
// one call here that waits). Call startup() first.
[[nodiscard]] std::string lookup(const std::string& host);

class LanSearch {
  public:
    LanSearch();
    ~LanSearch();
    LanSearch(const LanSearch&) = delete;
    LanSearch& operator=(const LanSearch&) = delete;

    // A socket to ask from; false if there's no network. Call startup() first (as for a session).
    bool start();
    // Asks every host on the network, on `port` (the LAN list's; hidden for now, #388).
    void ask(std::uint16_t port = kDefaultPort);
    // Asks one host: a saved server, by its IPv4 address (look a host name up first, as this
    // would wait on DNS for one).
    void ask(const Address& at);
    // The answers since the last call.
    std::vector<LanGame> found();

  private:
    std::uintptr_t socket_ = 0; // ENet's socket, kept opaque here
    bool open_ = false;
};

} // namespace wof::net
