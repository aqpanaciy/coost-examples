#include "messages.h"
#include "co/print.h"

int main() {
    const auto input = json::parse(R"({"name":"Ada","number":7})");
    demo::Greeting greeting;
    greeting.from_json(input);
    if (greeting.name != "Ada" || greeting.number != 7) return 1;

    const auto output = greeting.as_json();
    co::println("round-trip=", output);
    return output.get("name") == "Ada" && output.get("number") == 7 ? 0 : 1;
}
