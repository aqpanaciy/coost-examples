#include "loopback.h"
#include "messages.h"

DEF_uint32(port, 24605, "Loopback RPC port");

struct GreeterService : demo::Greeter {
    void greet(json::any& request, json::any& response) override {
        demo::Greeting greeting;
        greeting.from_json(request.get("data"));
        co::string message;
        message << "Hello, " << greeting.name << " #" << greeting.number;
        response.add_member("message", message);
    }
};

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    co::rpc_server server(loopback::ipv4, FLG_port);
    server.add_service(co::make_unique<GreeterService>()).start();
    const bool ok = loopback::run([&] {
        co::rpc_client client(loopback::ipv4, FLG_port);
        demo::Greeting greeting{"Ada", 7};
        json::any request, reply;
        request.add_member("api", "Greeter.greet").add_member("data", greeting.as_json());
        client.call(request, reply);
        client.close();
        server.stop();
        co::println("generated service reply=", reply);
        return reply.get("message") == "Hello, Ada #7";
    });
    return ok ? 0 : 1;
}
