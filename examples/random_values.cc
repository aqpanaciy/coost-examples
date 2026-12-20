#include "co/def.h"
#include "co/print.h"
#include "co/rand.h"

#include <string_view>

static int replay_sequences() {
    // Each generator updates the caller's state. Keep two independent copies.
    uint32 a = 1, b = 1;
    uint64 x = 0, y = 0;
    bool high_bit[2] = {};
    for (int i = 0; i < 1000; ++i) {
        const uint32 previous32 = a;
        const uint64 previous64 = x;
        const uint32 value = co::rand(a);
        const uint64 wide = co::rand64(x);
        if (value != co::rand(b) || a != b || a == previous32 ||
            value == 0 || value >= co::max_int32 || a == 0 || a >= co::max_int32) {
            co::println("rand mismatch at step ", i);
            return 1;
        }
        // The small positive range of rand does not apply to rand64.
        if (wide != co::rand64(y) || x != y || x == previous64) {
            co::println("rand64 mismatch at step ", i);
            return 1;
        }
        high_bit[wide >> 63] = true;
    }
    // Both halves of the uint64 range occur in this fixed sample.
    if (!high_bit[0] || !high_bit[1]) {
        co::println("rand64 did not exercise both high-bit values");
        return 1;
    }
    co::println("rand and rand64 replayed 1000 steps, state advanced");
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--seeded") return replay_sequences();
    if (argc != 1) {
        co::println("Usage: random_values [--seeded]");
        return 2;
    }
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
