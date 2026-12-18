#include "loopback.h"
#include "co/tcp.h"

#include <array>

DEF_uint32(port, 24603, "Loopback TCP port");
DEF_bool(ipv6, false, "Use the IPv6 loopback address");

static void echo(sock_t fd) {
    defer(co::close(fd));
    char buffer[16];
    while (true) {
        const int n = co::recv(fd, buffer, sizeof(buffer), loopback::timeout_ms);
        if (n <= 0 || co::send(fd, buffer, n, loopback::timeout_ms) != n) return;
    }
}

static bool connect_client(co::tcp_client& client) {
    if (client.connect(loopback::timeout_ms)) return true;
    // Retry once if the OS could not allocate a local endpoint.
    co::sleep(100);
    return client.connect(loopback::timeout_ms);
}

static bool request(const char* host, int id) {
    co::tcp_client client(host, FLG_port);
    if (!connect_client(client)) return false;
    for (int i = 0; i < 3; ++i) {
        const char message[] = {char('A' + id), char('0' + i)};
        char reply[2];
        if (client.send(message, 2, loopback::timeout_ms) != 2 ||
            client.recvn(reply, 2, loopback::timeout_ms) != 2 ||
            reply[0] != message[0] || reply[1] != message[1]) return false;
    }
    client.disconnect();
    return true;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    const char* host = FLG_ipv6 ? "::1" : loopback::ipv4;
    co::tcp_server server(host, FLG_port);
    server.on_connection(echo).start();
    std::array<bool, 3> results{};
    co::wait_group done(results.size());
    for (int i = 0; i < 3; ++i) {
        go([&, i, done] {
            results[i] = request(host, i);
            done.done();
        });
    }
    const bool ok = loopback::run([&] {
        done.wait();
        while (server.conn_num() != 0) co::sleep(1);
        // This coost revision wakes accept in stop() with an IPv4 socket.
        // Queue a matching IPv6 connection before stop yields to the scheduler.
        if (FLG_ipv6) {
            go([] {
                co::tcp_client wake("::1", FLG_port);
                connect_client(wake);
            });
        }
        server.stop();
        return results[0] && results[1] && results[2];
    });
    co::println(host, " clients=3 requests_per_client=3 verified=", ok);
    return ok ? 0 : 1;
}
