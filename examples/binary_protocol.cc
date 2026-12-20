#include "loopback.h"
#include "co/byte_order.h"

#include <cstring>

DEF_uint32(port, 24610, "Loopback TCP port");

enum class Result { ok, bad_version, bad_type, too_large, truncated, io_error };

static Result receive(sock_t peer) {
    uint16 version, type;
    uint32 length;
    if (co::recvn(peer, &version, 2, loopback::timeout_ms) != 2 ||
        co::recvn(peer, &type, 2, loopback::timeout_ms) != 2 ||
        co::recvn(peer, &length, 4, loopback::timeout_ms) != 4) return Result::io_error;
    if (co::ntoh16(version) != 1) return Result::bad_version;
    if (co::ntoh16(type) != 2) return Result::bad_type;
    const auto size = co::ntoh32(length);
    if (size > 1024) return Result::too_large;

    // Allocate only after validating the header. Limit each read to two bytes.
    co::string body;
    body.resize(size);
    uint32 offset = 0;
    int reads = 0;
    while (offset < size) {
        const int n = co::recv(peer, body.data() + offset, size - offset >= 2 ? 2 : 1,
                               loopback::timeout_ms);
        if (n < 0) return Result::io_error;
        if (n == 0) return Result::truncated;
        offset += n;
        ++reads;
    }
    return reads >= 3 && body == co::string("ab\0cd", 5) ? Result::ok : Result::io_error;
}

static bool check(sock_t listener, uint16 version, uint16 type, uint32 length,
                  int bytes, Result expected) {
    const auto client = co::tcp_socket();
    if (client == loopback::invalid) return false;
    bool closed = false;
    defer(if (!closed) co::close(client));
    if (co::connect(client, co::sockaddr(loopback::ipv4, FLG_port), loopback::timeout_ms) != 0) {
        return loopback::failed("connect");
    }
    const auto peer = co::accept(listener);
    if (peer == loopback::invalid) return loopback::failed("accept");
    defer(co::close(peer));

    // Serialize fields individually so the wire format has no struct padding.
    version = co::hton16(version);
    type = co::hton16(type);
    length = co::hton32(length);
    char frame[13];
    std::memcpy(frame, &version, 2);
    std::memcpy(frame + 2, &type, 2);
    std::memcpy(frame + 4, &length, 4);
    std::memcpy(frame + 8, "ab\0cd", 5);
    if (expected == Result::ok && std::memcmp(frame, "\x00\x01\x00\x02\x00\x00\x00\x05", 8) != 0) {
        return false;
    }
    if (co::send(client, frame, 8 + bytes, loopback::timeout_ms) != 8 + bytes) return false;
    closed = co::close(client) == 0;
    if (!closed) return loopback::failed("close");
    const auto actual = receive(peer);
    if (actual == expected) return true;
    co::println("Unexpected frame result: expected ", static_cast<int>(expected),
                " got ", static_cast<int>(actual));
    return false;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    const bool ok = loopback::run([] {
        const auto listener = co::tcp_server_socket(loopback::ipv4, FLG_port);
        if (listener == loopback::invalid) return loopback::failed("listen");
        defer(co::close(listener));
        return check(listener, 1, 2, 5, 5, Result::ok) &&
               check(listener, 9, 2, 5, 0, Result::bad_version) &&
               check(listener, 1, 9, 5, 0, Result::bad_type) &&
               check(listener, 1, 2, 5, 2, Result::truncated) &&
               check(listener, 1, 2, 1025, 0, Result::too_large);
    });
    co::println("partial reads, version, type, EOF and size limit verified=", ok);
    return ok ? 0 : 1;
}
