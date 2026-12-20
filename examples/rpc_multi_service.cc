#include "loopback.h"
#include "co/rpc.h"

#include <array>
#include <atomic>

DEF_uint32(port, 24608, "Loopback RPC port");

class Service : public co::rpc_service {
public:
    Service(const char* name, const char* method, std::atomic<int>& calls) : name_(name) {
        methods_[method] = [name, &calls](json::any& request, json::any& reply) {
            ++calls;
            reply.add_member("service", name);
            reply.add_member("id", request.get("id").as_int64());
        };
    }

    const char* name() const override { return name_; }
    const co::map<const char*, co::rpc_method_t>& methods() const override { return methods_; }

private:
    const char* name_;
    co::map<const char*, co::rpc_method_t> methods_;
};

static bool exchange(int id) {
    co::rpc_client client(loopback::ipv4, FLG_port);
    defer(client.close());
    json::any request = {{"api", "ping"}, {"id", id}};
    json::any ping, first, second, missing;
    // call() exposes the built-in response, whereas ping() discards it.
    client.call(request, ping);
    request["api"] = "Orders.read";
    client.call(request, first);
    request["api"] = "Inventory.lookup";
    client.call(request, second);
    request["api"] = "Orders.missing";
    client.call(request, missing);
    return ping.get("res") == "pong" && missing.get("error") == "api not found" &&
           first.get("service") == "Orders" && first.get("id") == id &&
           second.get("service") == "Inventory" && second.get("id") == id;
}

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    std::atomic<int> calls{0};
    co::rpc_server server(loopback::ipv4, FLG_port);
    server.add_service(co::make_unique<Service>("Orders", "Orders.read", calls))
          .add_service(co::make_unique<Service>("Inventory", "Inventory.lookup", calls))
          .start();
    std::array<bool, 3> results{};
    const bool ok = loopback::run([&] {
        co::wait_group done(results.size());
        for (int i = 0; i < 3; ++i) {
            go([&results, done, i] {
                results[i] = exchange(i);
                done.done();
            });
        }
        done.wait();
        server.stop();
        for (bool valid : results) if (!valid) return false;
        return calls.load() == 6;
    });
    co::println("clients=3 service calls=", calls.load(), " pong and unknown method verified=", ok);
    return ok ? 0 : 1;
}
