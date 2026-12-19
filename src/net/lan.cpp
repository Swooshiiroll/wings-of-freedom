#include "net/lan.hpp"

#include <array>

#include <enet/enet.h>

namespace wof::net {
namespace {

ENetSocket as_socket(std::uintptr_t s) noexcept {
    return static_cast<ENetSocket>(s);
}

void send_query(ENetSocket socket, const ENetAddress& to) {
    const std::vector<std::uint8_t> query = encode_lan_query();
    ENetBuffer buf;
    buf.data = const_cast<std::uint8_t*>(query.data());
    buf.dataLength = query.size();
    enet_socket_send(socket, &to, &buf, 1);
}

} // namespace

LanSearch::LanSearch() = default;

LanSearch::~LanSearch() {
    if (open_) {
        enet_socket_destroy(as_socket(socket_));
    }
}

bool LanSearch::start() {
    if (open_) {
        return true;
    }
    const ENetSocket socket = enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
    if (socket == ENET_SOCKET_NULL) {
        return false;
    }
    enet_socket_set_option(socket, ENET_SOCKOPT_NONBLOCK, 1);
    enet_socket_set_option(socket, ENET_SOCKOPT_BROADCAST, 1);
    ENetAddress any;
    any.host = ENET_HOST_ANY;
    any.port = 0;
    if (enet_socket_bind(socket, &any) < 0) {
        enet_socket_destroy(socket);
        return false;
    }
    socket_ = static_cast<std::uintptr_t>(socket);
    open_ = true;
    return true;
}

void LanSearch::ask(std::uint16_t port) {
    if (!open_) {
        return;
    }
    ENetAddress everyone;
    everyone.host = ENET_HOST_BROADCAST;
    everyone.port = port;
    send_query(as_socket(socket_), everyone);
}

void LanSearch::ask(const Address& at) {
    ENetAddress to;
    // An IPv4 address only: never a DNS wait on the main thread (a host name goes through lookup()
    // first, on a worker).
    if (!open_ || enet_address_set_host_ip(&to, at.host.c_str()) != 0) {
        return;
    }
    to.port = at.port;
    send_query(as_socket(socket_), to);
}

std::string local_address() {
    // A datagram socket "connected" toward a private address picks the interface the default
    // route goes out of; connecting one sends nothing.
    const ENetSocket socket = enet_socket_create(ENET_SOCKET_TYPE_DATAGRAM);
    if (socket == ENET_SOCKET_NULL) {
        return {};
    }
    ENetAddress toward;
    std::string out;
    if (enet_address_set_host_ip(&toward, "10.255.255.254") == 0) {
        toward.port = kDefaultPort;
        ENetAddress mine;
        char ip[64] = {};
        if (enet_socket_connect(socket, &toward) == 0 &&
            enet_socket_get_address(socket, &mine) == 0 && mine.host != ENET_HOST_ANY &&
            enet_address_get_host_ip(&mine, ip, sizeof ip) == 0) {
            out = ip;
        }
    }
    enet_socket_destroy(socket);
    return out;
}

std::string lookup(const std::string& host) {
    ENetAddress a;
    char ip[64] = {};
    if (host.empty() || enet_address_set_host(&a, host.c_str()) != 0 ||
        enet_address_get_host_ip(&a, ip, sizeof ip) != 0) {
        return {};
    }
    return ip;
}

std::vector<LanGame> LanSearch::found() {
    std::vector<LanGame> games;
    if (!open_) {
        return games;
    }
    std::array<std::uint8_t, 1500> in{};
    for (;;) {
        ENetAddress from;
        ENetBuffer buf;
        buf.data = in.data();
        buf.dataLength = in.size();
        const int got = enet_socket_receive(as_socket(socket_), &from, &buf, 1);
        if (got <= 0) {
            break;
        }
        LanGame g;
        if (decode(std::span<const std::uint8_t>(in.data(), static_cast<std::size_t>(got)),
                   g.reply)) {
            char ip[64] = {};
            if (enet_address_get_host_ip(&from, ip, sizeof ip) == 0) {
                g.ip = ip;
            }
            g.port = from.port;
            games.push_back(std::move(g));
        }
    }
    return games;
}

} // namespace wof::net
