#include "loopback.h"
#include "co/tcp.h"

#include <array>
#include <memory>

DEF_uint32(port, 24607, "Loopback TCP port");

static bool cycle(int clients, bool check_refusal) {
    co::event finish(true);
    co::tcp_server server(loopback::ipv4, FLG_port);
    server.on_connection([finish](sock_t fd) {
        defer(co::close(fd));
        if (co::send(fd, "A", 1, loopback::timeout_ms) == 1) finish.wait();
    }).start();

    // Queue a barrier behind start() on the single scheduler.
    co::event started;
    go([started] { started.notify_one(); });
    started.wait();
    std::array<std::unique_ptr<co::tcp_client>, 3> peers;
    int accepted = 0;
    for (int i = 0; i < clients; ++i) {
        peers[i] = std::make_unique<co::tcp_client>(loopback::ipv4, FLG_port);
        char ack;
        if (!peers[i]->connect(loopback::timeout_ms) ||
            peers[i]->recv(&ack, 1, loopback::timeout_ms) != 1 || ack != 'A') break;
        ++accepted;
    }

    // Stopping the listener leaves accepted connections under our control.
    server.stop();
    bool ok = accepted == clients && server.conn_num() == static_cast<uint32>(clients);
    if (check_refusal) {
        co::tcp_client extra(loopback::ipv4, FLG_port);
        const bool refused = !extra.connect(3000);
        co::println("accepted=", accepted, " new connection rejected=", refused);
        ok = ok && refused && server.conn_num() == 3;
    }

    finish.notify_all();
    int eof = 0;
    for (int i = 0; i < accepted; ++i) {
        char byte;
        if (peers[i]->recv(&byte, 1, loopback::timeout_ms) == 0) ++eof;
        peers[i]->close();
    }
    while (server.conn_num() != 0) co::sleep(1);
    co::println("EOF=", eof, " active=", server.conn_num());
    return ok && eof == clients;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    const bool ok = loopback::run([] { return cycle(3, true) && cycle(1, false); });
    co::println("same port restart=", ok);
    return ok ? 0 : 1;
}
