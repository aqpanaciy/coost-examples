#include "loopback.h"
#include "utility_io.h"
#include "co/log.h"
#include "co/rpc.h"

#include <utility>

DEF_uint32(port, 24614, "Loopback RPC port");
DEF_uint32(limit, 10, "Largest accepted sample (1..999)");
DEF_uint32(interval_ms, 50, "Snapshot interval (10..500 ms)");
DEF_bool(active, false, "Stop with one request in progress");

static const co::string output = "build/metrics.json";

// loopback::configure uses one scheduler. Counters and settings are updated
// without yielding, so a snapshot always describes a complete event.
class Metrics : public co::rpc_service {
public:
    bool accepting = true;
    bool pause_next = false;
    co::event entered, resume, published, stop, stopped;

    Metrics() {
        methods_["Metrics.configure"] = [this](json::any& req, json::any& reply) {
            if (!accepting) return refuse(reply);
            const auto& value = req.get("limit");
            if (!value.is_int() || value.as_int64() < 1 || value.as_int64() > 1000) {
                log::warn("Invalid limit, keeping ", limit);
                reply.add_member("error", "invalid limit");
            } else {
                limit = value.as_int64();
            }
            reply.add_member("limit", limit);
        };
        methods_["Metrics.submit"] = [this](json::any& req, json::any& reply) {
            if (!accepting) return refuse(reply);
            // The test can suspend one admitted request at a known point.
            if (std::exchange(pause_next, false)) {
                entered.notify_one();
                if (!resume.wait(loopback::timeout_ms)) {
                    reply.add_member("error", "drain timeout");
                    return;
                }
            }
            const auto& value = req.get("value");
            if (!value.is_int() || value.as_int64() < 0 || value.as_int64() > limit) {
                ++rejected;
                reply.add_member("error", "invalid sample");
            } else {
                ++accepted;
                sum += value.as_int64();
                reply.add_member("status", "accepted");
            }
        };
    }

    const char* name() const override { return "Metrics"; }
    const co::map<const char*, co::rpc_method_t>& methods() const override { return methods_; }

    void publish() {
        while (!stop.wait(FLG_interval_ms)) {
            if (!save(false)) {
                failed = true;
                break;
            }
            published.notify_one();
        }
        stopped.notify_one();
    }

    bool save(bool final) const {
        json::any doc = {{"accepted", accepted}, {"rejected", rejected}, {"sum", sum},
                         {"limit", limit}, {"final", final}};
        const auto text = doc.str();
        if (!utility::write_file(output, text)) return false;
        log::info("Metrics snapshot ", text);
        return true;
    }

    bool check(int count, int64 total, bool final) const {
        co::string text;
        json::any doc;
        return !failed && utility::read_text(output, text) == 0 && doc.parse_from(text) &&
               doc.get("accepted") == count && doc.get("rejected") == 2 &&
               doc.get("sum") == total && doc.get("limit") == int64(FLG_limit + 1) &&
               doc.get("final").is_bool() && doc.get("final").as_bool() == final;
    }

private:
    static void refuse(json::any& reply) { reply.add_member("error", "stopping"); }
    co::map<const char*, co::rpc_method_t> methods_;
    int64 limit = FLG_limit;
    int accepted = 0, rejected = 0;
    int64 sum = 0;
    bool failed = false;
};

template<typename T>
static bool submit(co::rpc_client& client, T value, const char* expected) {
    json::any req = {{"api", "Metrics.submit"}, {"value", value}}, reply;
    client.call(req, reply);
    return reply.get(co::string(expected) == "accepted" ? "status" : "error") == expected;
}

static bool exercise(co::rpc_client& control, Metrics& metrics) {
    const int limit = int(FLG_limit) + 1;
    json::any update = {{"api", "Metrics.configure"}, {"limit", limit}}, applied, invalid;
    control.call(update, applied);
    update["limit"] = 0;
    control.call(update, invalid);
    bool ok = applied.get("limit") == limit && invalid.get("error") == "invalid limit" &&
              invalid.get("limit") == limit;
    co::println("invalid update preserved limit=", ok);

    bool results[2]{};
    co::wait_group done(2);
    for (int i = 0; i < 2; ++i) {
        go([&, i, done] {
            co::rpc_client client(loopback::ipv4, FLG_port);
            results[i] = submit(client, i ? limit : 1, "accepted") &&
                         (i ? submit(client, limit + 1, "invalid sample") :
                              submit(client, "bad", "invalid sample"));
            client.close();
            done.done();
        });
    }
    done.wait();
    // Discard any notification from before both clients finished.
    metrics.published.reset();
    const bool ready = metrics.published.wait(loopback::timeout_ms) &&
                       metrics.check(2, limit + 1, false);
    co::println("periodic snapshot verified=", ready);
    return ok && results[0] && results[1] && ready;
}

// Never return while a coroutine still references the caller's stack.
static void await_exit(const co::event& done, const char* task) {
    if (!done.wait(loopback::timeout_ms)) {
        co::println("Shutdown timeout: ", task);
        std::_Exit(1);
    }
}

static bool graceful_shutdown(co::rpc_server& server, Metrics& metrics, co::rpc_client& control) {
    co::event finished;
    bool delivered = false;
    if (FLG_active) {
        metrics.pause_next = true;
        go([&] {
            co::rpc_client client(loopback::ipv4, FLG_port);
            delivered = submit(client, 1, "accepted");
            client.close();
            finished.notify_one();
        });
    }
    const bool entered = FLG_active && metrics.entered.wait(loopback::timeout_ms);
    metrics.accepting = false;
    server.stop();
    // An existing connection can still issue RPCs after the listener stops.
    const bool refused = submit(control, 1, "stopping");
    control.close();
    if (FLG_active) {
        metrics.resume.notify_one();
        await_exit(finished, "active client");
    }
    metrics.stop.notify_one();
    await_exit(metrics.stopped, "publisher");
    const bool saved = metrics.save(true) &&
                       metrics.check(2 + FLG_active, FLG_limit + 2 + FLG_active, true);
    co::println("entered=", entered, " refused=", refused, " delivered=", delivered,
                " final snapshot verified=", saved);
    return entered == FLG_active && delivered == FLG_active && refused && saved;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    if (FLG_limit < 1 || FLG_limit > 999 || FLG_interval_ms < 10 || FLG_interval_ms > 500) {
        co::println("Use limit 1..999 and interval_ms 10..500");
        return 2;
    }
    if (!fs::exists("build") && !fs::mkdir("build")) return 1;
    defer(log::close());
    co::rpc_server server(loopback::ipv4, FLG_port);
    auto service = co::make_unique<Metrics>();
    auto& metrics = *service;
    server.add_service(std::move(service)).start();
    const bool ok = loopback::run([&] {
        go([&] { metrics.publish(); });
        co::rpc_client control(loopback::ipv4, FLG_port);
        const bool valid = exercise(control, metrics);
        return graceful_shutdown(server, metrics, control) && valid;
    });
    co::println("metrics service verified=", ok);
    return ok ? 0 : 1;
}
