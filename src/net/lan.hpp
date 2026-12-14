#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/net_msg.hpp"
#include "net/session.hpp"

namespace wof::net {

// The Join screen's LAN list (design/multiplayer.md, Connecting): a broadcast on the game's port,
// which hosts answer on that same port (Host does it), with their name, mode, players, version
// and whether there's a password. VPNs that don't pass broadcasts need the address typed instead.
struct LanGame {
    LanReply reply;
    std::string ip; // where the answer came from
};

// This PC's address on its network (the one its default route goes out of), for Host setup to
// show; "" if there's none. Call startup() first.
[[nodiscard]] std::string local_address();

class LanSearch {
  public:
    LanSearch();
    ~LanSearch();
    LanSearch(const LanSearch&) = delete;
    LanSearch& operator=(const LanSearch&) = delete;

    // A socket to ask from; false if there's no network. Call startup() first (as for a session).
    bool start();
    // Asks every host on the network, on `port`.
    void ask(std::uint16_t port = kDefaultPort);
    // Asks one host (a test's, or one over a VPN).
    void ask(const Address& at);
    // The answers since the last call.
    std::vector<LanGame> found();

  private:
    std::uintptr_t socket_ = 0; // ENet's socket, kept opaque here
    bool open_ = false;
};

} // namespace wof::net
