#include "loopback.h"
#include "co/tcp.h"

#include <memory>

DEF_uint32(port, 24609, "Loopback TCP port");

static int attempts(bool start_server) {
    co::event listening;
    auto listener = std::make_shared<sock_t>(loopback::invalid);
    defer(if (*listener != loopback::invalid) co::close(*listener));

    co::tcp_client client(loopback::ipv4, FLG_port);
    constexpr int limit = 3;
    int delay = 25;
    for (int i = 1; i <= limit; ++i) {
        if (client.connect(2500)) {
            if (!start_server || i == 1) return -1;
            const auto peer = co::accept(*listener);
            if (peer == loopback::invalid) return -1;
            defer(co::close(peer));
            if (co::send(peer, "OK", 2, loopback::timeout_ms) != 2) return -1;
            char ack[2];
            const bool ok = client.recvn(ack, 2, loopback::timeout_ms) == 2 &&
                            ack[0] == 'O' && ack[1] == 'K';
            client.close();
            return ok ? i : -1;
        }
        if (start_server && i == 1) {
            // Schedule startup only after failure. The delay is not a readiness test.
            go([listening, listener] {
                *listener = co::tcp_server_socket(loopback::ipv4, FLG_port);
                listening.notify_one();
            });
            listening.wait();
            if (*listener == loopback::invalid) return -1;
        }
        if (i < limit) {
            co::println("retry after ", delay, " ms");
            co::sleep(delay);
            delay *= 2;
        }
    }
    return start_server ? -1 : limit;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    return loopback::run([] {
        const int recovered = attempts(true);
        if (recovered != 2) return false;
        const int exhausted = attempts(false);
        co::println("connected on attempt=", recovered, " offline attempts=", exhausted);
        return exhausted == 3;
    }) ? 0 : 1;
}
