#include "loopback.h"
#include "co/byte_order.h"

#include <cerrno>

DEF_uint32(port, 24601, "Loopback TCP port");

static bool exchange() {
    const co::sockaddr address(loopback::ipv4, FLG_port);
    const sock_t listener = co::tcp_socket();
    if (listener == loopback::invalid) return loopback::failed("socket");
    defer(co::close(listener));
    co::set_reuseaddr(listener);
    if (co::bind(listener, address) != 0) return loopback::failed("bind");
    if (co::listen(listener) != 0) return loopback::failed("listen");

    // The listener's backlog holds the connection until accept runs.
    sock_t client = co::tcp_socket();
    if (client == loopback::invalid) return loopback::failed("socket");
    defer(if (client != loopback::invalid) co::close(client));
    if (co::connect(client, address, loopback::timeout_ms) != 0) return loopback::failed("connect");
    const sock_t server = co::accept(listener);
    if (server == loopback::invalid) return loopback::failed("accept");
    defer(co::close(server));

    const co::string payload("framed message");
    const int length = static_cast<int>(payload.size());
    const uint32 header = co::hton32(length);
    if (co::send(client, &header, sizeof(header), loopback::timeout_ms) != sizeof(header) ||
        co::send(client, payload.data(), length, loopback::timeout_ms) != length) {
        return loopback::failed("send");
    }

    uint32 wire_size = 0;
    if (co::recvn(server, &wire_size, sizeof(wire_size), loopback::timeout_ms) != sizeof(wire_size)) {
        return loopback::failed("receive header");
    }
    const uint32 size = co::ntoh32(wire_size);
    if (size == 0 || size > 1024) return false;
    co::string message;
    int reads = 0;
    while (message.size() < size) {
        // Force partial reads even if the whole frame has already arrived.
        char chunk[3];
        const int remaining = static_cast<int>(size - message.size());
        const int n = co::recv(server, chunk, remaining < 3 ? remaining : 3, loopback::timeout_ms);
        if (n <= 0) return loopback::failed("receive payload");
        message.append(chunk, n);
        ++reads;
    }
    if (message != payload || reads < 2) return false;
    co::println("received=", message, " bytes=", size, " reads=", reads);

    char byte;
    const bool timed_out = co::recv(client, &byte, 1, 50) == -1 && co::error() == ETIMEDOUT;
    const int closed = co::close(client);
    client = loopback::invalid;
    const bool eof = co::recv(server, &byte, 1, loopback::timeout_ms) == 0;
    co::println("idle timeout=", timed_out, " peer EOF=", eof);
    return timed_out && closed == 0 && eof;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    return loopback::run(exchange) ? 0 : 1;
}
