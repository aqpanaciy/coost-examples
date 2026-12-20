#include "loopback.h"
#include "co/log.h"
#include "co/rpc.h"

#include <mutex>
#include <string>
#include <utility>

DEF_uint32(port, 24611, "Loopback RPC port");

class Delayed : public co::rpc_service {
public:
    co::event release;
    co::event finished;
    bool entered = false;

    Delayed() {
        methods_["Delayed.read"] = [this](json::any&, json::any& reply) {
            entered = true;
            release.wait();
            reply.add_member("res", "late");
            finished.notify_one();
        };
    }

    const char* name() const override { return "Delayed"; }
    const co::map<const char*, co::rpc_method_t>& methods() const override { return methods_; }

private:
    co::map<const char*, co::rpc_method_t> methods_;
};

static std::string diagnostics;
static std::mutex lock;

static std::string snapshot() {
    std::lock_guard<std::mutex> guard(lock);
    return diagnostics;
}

// rpc_server has no public connection count. On this revision a failed
// connection can spend 1 s in reset_tcp_socket after its handler returns.
// Wait for a probe to be the only connection before stopping the listener.
static void wait_for_drain() {
    // Consume the reconnect's close record before looking for probe records.
    while (snapshot().find("rpc client close the connection") == std::string::npos) co::sleep(10);
    for (;;) {
        const auto offset = snapshot().size();
        co::rpc_client probe(loopback::ipv4, FLG_port);
        json::any ping = {{"api", "ping"}}, pong;
        probe.call(ping, pong);
        probe.close();
        if (pong.get("res") != "pong") {
            co::println("Drain probe failed");
            std::_Exit(1);
        }
        for (;;) {
            const auto logs = snapshot();
            const auto accept = logs.find("accept connection:", offset);
            if (accept != std::string::npos &&
                logs.find("rpc client close the connection", accept) != std::string::npos) {
                if (logs.find("conn num: 1\n", accept) != std::string::npos) return;
                break;
            }
            co::sleep(10);
        }
        co::sleep(100);
    }
}

int main(int argc, char** argv) {
    flag::set_value("rpc_recv_timeout", "250");
    flag::set_value("log_flush_ms", "10");
    log::set_write_cb([](const void* data, size_t n) {
        std::lock_guard<std::mutex> guard(lock);
        diagnostics.append(static_cast<const char*>(data), n);
    }, true);
    if (!loopback::configure(argc, argv, FLG_port)) {
        log::close();
        return 2;
    }

    co::rpc_server server(loopback::ipv4, FLG_port);
    auto service = co::make_unique<Delayed>();
    auto& delayed = *service;
    server.add_service(std::move(service)).start();
    const bool ok = loopback::run([&] {
        co::rpc_client client(loopback::ipv4, FLG_port);
        json::any slow = {{"api", "Delayed.read"}};
        json::any reply("unchanged");
        client.call(slow, reply);
        const bool expired = co::timeout();
        const bool pending = delayed.entered && reply == "unchanged";
        co::println("timeout=", expired, " entered=", delayed.entered, " reply=", reply);

        // A pong while the first handler is blocked requires another connection.
        json::any ping = {{"api", "ping"}};
        json::any next, last;
        client.call(ping, next);
        delayed.release.notify_one();
        const bool finished = delayed.finished.wait(loopback::timeout_ms);
        client.call(ping, last);
        co::println("reconnected=", next, " late_finished=", finished, " final=", last);
        client.close();
        wait_for_drain();
        server.stop();
        return pending && expired && finished && reply == "unchanged" &&
               next.get("res") == "pong" && last.get("res") == "pong";
    });
    log::close();
    const bool logged = diagnostics.find("rpc recv error: Timed out") != std::string::npos;
    co::println("receive error logged=", logged);
    return ok && logged ? 0 : 1;
}
