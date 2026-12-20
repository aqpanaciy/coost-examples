#include "loopback.h"

#include <cerrno>

DEF_uint32(port, 24602, "Loopback UDP port");
DEF_bool(ipv6, false, "Use the IPv6 loopback address");

static bool exchange() {
    const char* host = FLG_ipv6 ? "::1" : loopback::ipv4;
    const co::sockaddr address(host, FLG_port);
    if (!address.valid()) return false;
    co::println("UDP loopback=", host);
    const sock_t server = co::udp_socket(address.af());
    if (server == loopback::invalid) return loopback::failed("server socket");
    defer(co::close(server));
    if (co::bind(server, address) != 0) return loopback::failed("bind");
    const sock_t client = co::udp_socket(address.af());
    if (client == loopback::invalid) return loopback::failed("client socket");
    defer(co::close(client));

    const co::string packets[] = {"one", co::string("two\0bytes", 9)};
    for (const auto& packet : packets) {
        const int size = static_cast<int>(packet.size());
        if (co::sendto(client, packet.data(), size, address, loopback::timeout_ms) != size) {
            return loopback::failed("sendto");
        }
    }

    char buffer[32];
    for (const auto& packet : packets) {
        co::sockaddr sender;
        const int n = co::recvfrom(server, buffer, sizeof(buffer), sender, loopback::timeout_ms);
        if (n < 0) return loopback::failed("server recvfrom");
        if (!sender.valid() || sender.af() != address.af() || co::string(buffer, n) != packet) return false;
        co::println("datagram from ", sender, " bytes=", n);
        if (co::sendto(server, buffer, n, sender, loopback::timeout_ms) != n) {
            return loopback::failed("echo");
        }
        co::sockaddr peer;
        const int echoed = co::recvfrom(client, buffer, sizeof(buffer), peer, loopback::timeout_ms);
        if (echoed < 0) return loopback::failed("client recvfrom");
        if (!peer.valid() || peer.af() != address.af() || echoed != n || co::string(buffer, echoed) != packet) return false;
    }
    co::sockaddr peer;
    const bool timed_out = co::recvfrom(client, buffer, sizeof(buffer), peer, 50) == -1 &&
                           co::error() == ETIMEDOUT;
    co::println("two echoes verified, idle timeout=", timed_out);
    return timed_out;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    return loopback::run(exchange) ? 0 : 1;
}
