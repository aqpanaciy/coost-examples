#include "loopback.h"
#include "co/log.h"
#include "co/rpc.h"

DEF_uint32(port, 24606, "Loopback RPC port");
DEF_string(greeting, "Hello", "Greeting prefix");

class Welcome : public co::rpc_service {
public:
    Welcome() {
        methods_["Welcome.greet"] = [](json::any& request, json::any& response) {
            const auto& name = request.get("name");
            if (!name.is_string() || name.as_string().empty()) {
                log::warn("Welcome.greet rejected an invalid name");
                response.add_member("error", "name must be a nonempty string");
                return;
            }
            log::info("Welcome.greet accepted a request");
            response.add_member("message", FLG_greeting + ", " + name.as_string());
        };
    }

    const char* name() const override { return "Welcome"; }
    const co::map<const char*, co::rpc_method_t>& methods() const override { return methods_; }

private:
    co::map<const char*, co::rpc_method_t> methods_;
};

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    defer(log::close());
    co::rpc_server server(loopback::ipv4, FLG_port);
    server.add_service(co::make_unique<Welcome>()).start();
    co::println("loopback port=", FLG_port);

    const bool ok = loopback::run([&] {
        co::rpc_client client(loopback::ipv4, FLG_port);
        json::any request = {{"api", "Welcome.greet"}, {"name", "Ada"}};
        json::any reply;
        client.call(request, reply);
        co::println("accepted=", reply);

        request["name"] = 42;
        json::any rejected;
        client.call(request, rejected);
        co::println("rejected=", rejected);
        client.close();
        server.stop();
        return reply.get("message") == FLG_greeting + ", Ada" &&
               rejected.get("error") == "name must be a nonempty string";
    });
    co::println("service stopped, verified=", ok);
    return ok ? 0 : 1;
}
