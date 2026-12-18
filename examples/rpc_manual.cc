#include "loopback.h"
#include "co/rpc.h"

DEF_uint32(port, 24604, "Loopback RPC port");

class Echo : public co::rpc_service {
public:
    Echo() {
        methods_["Echo.repeat"] = [](json::any& request, json::any& response) {
            response.add_member("reply", request.get("text").as_string());
        };
    }

    const char* name() const override { return "Echo"; }
    const co::map<const char*, co::rpc_method_t>& methods() const override { return methods_; }

private:
    co::map<const char*, co::rpc_method_t> methods_;
};

int main(int argc, char** argv) {
    if (!loopback::configure(argc, argv, FLG_port)) return 2;
    co::rpc_server server(loopback::ipv4, FLG_port);
    server.add_service(co::make_unique<Echo>()).start();
    const bool ok = loopback::run([&] {
        co::rpc_client client(loopback::ipv4, FLG_port);
        json::any request = {{"api", "Echo.repeat"}, {"text", "hello"}};
        json::any reply;
        client.call(request, reply);
        co::println("reply=", reply);

        request["api"] = "Echo.missing";
        json::any missing;
        client.call(request, missing);
        co::println("unknown method=", missing);
        client.close();
        server.stop();

        // A failed connect returns before call() assigns the response.
        json::any offline("unchanged");
        client.call(request, offline);
        co::println("after shutdown=", offline);
        return reply.get("reply") == "hello" && missing.get("error") == "api not found" &&
               offline == "unchanged";
    });
    return ok ? 0 : 1;
}
