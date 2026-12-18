#include "co/def.h"
#include "co/print.h"
#include "co/rand.h"

#include <string_view>

int main() {
    for (int i = 0; i < 1000; ++i) {
        const uint32 value = co::rand();
        if (value == 0 || value >= co::max_int32) return 1;
        // The generator has 2,147,483,646 possible values, divisible by six.
        const uint32 die = 1 + (value - 1) % 6;
        if (die < 1 || die > 6) return 1;
    }

    // randchars writes exactly the requested characters without a terminator.
    char buffer[18] = {};
    co::randchars(buffer, 17);
    constexpr std::string_view alphabet =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
    if (buffer[17] != 0 ||
        std::string_view(buffer, 17).find_first_not_of(alphabet) != std::string_view::npos) return 1;

    const auto hex = co::randstr("0-9a-f", 32);
    if (hex.size() != 32 || std::string_view(hex.data(), hex.size()).find_first_not_of(
            "0123456789abcdef") != std::string_view::npos) return 1;
    co::println("1000 rolls in [1,6], buffer=", buffer, " hex=", hex);
    return 0;
}
