#include "co/print.h"
#include "co/string.h"

#include <cerrno>
#include <string>
#include <string_view>

template<typename Pattern>
static bool check_pattern(const co::string& text, const Pattern& empty) {
    // coost requires the starting position to be strictly below size().
    const auto first = text.empty() ? co::string::npos : 0;
    return text.find(empty) == first && text.ifind(empty) == first &&
           text.contains(empty) == !text.empty() &&
           text.find(empty, 0) == first && text.ifind(empty, 0) == first &&
           text.find(empty, text.size()) == co::string::npos &&
           text.ifind(empty, text.size()) == co::string::npos &&
           (text.empty() || (text.find(empty, 1) == 1 && text.ifind(empty, 1) == 1));
}

static bool check_search(const char* state, const co::string& text) {
    const bool literal = check_pattern(text, "");
    const bool native = check_pattern(text, co::string());
    const bool standard = check_pattern(text, std::string());
    co::println(state, " contains=", text.contains(""), " literal=", literal,
                " co=", native, " std=", standard);
    return literal && native && standard;
}

static bool empty_pattern() {
    co::string text;
    bool ok = check_search("default", text);
    text.reserve(16);
    ok &= check_search("reserved", text);
    text = "abc";
    ok &= check_search("abc", text);
    text.clear();
    ok &= check_search("cleared", text);
    return ok;
}

struct Conversion {
    const char* input;
    uint64 expected;
    int error = 0;
};

static bool check_unsigned(bool wide) {
    // K multiplies by 1024. Check the last safe value and its successor.
    const Conversion cases32[] = {
        {"4294967295", co::max_uint32}, {"4294967296", 0, ERANGE},
        {"18446744073709551615", 0, ERANGE}, {"0xffffffffffffffff", 0, ERANGE},
        {" \t+0xffffffff", co::max_uint32}, {" \t-1", co::max_uint32},
        {"-4294967296", 0, ERANGE}, {"4194303K", 4294966272u}, {"4194304k", 0, ERANGE}
    };
    const Conversion cases64[] = {
        {"18446744073709551615", co::max_uint64}, {"18446744073709551616", 0, ERANGE},
        {"18446744073709551615K", 0, ERANGE}, {"+0xffffffffffffffffk", 0, ERANGE},
        {" \t-1K", co::max_uint64 - 1023}, {"-18446744073709551615K", 0, ERANGE},
        {"18014398509481983k", 18446744073709550592ULL}, {"18014398509481984K", 0, ERANGE}
    };
    const auto run = [wide](const auto& cases) {
        bool ok = true;
        for (const auto& test : cases) {
            int error = -1;
            const uint64 value = wide ? co::stou64(test.input, &error) : co::stou32(test.input, &error);
            co::println(test.input, " -> ", value, " error=", error);
            if (value != test.expected || error != test.error) {
                co::println("expected ", test.expected, " error=", test.error);
                ok = false;
            }
        }
        return ok;
    };
    return wide ? run(cases64) : run(cases32);
}

int main(int argc, char** argv) {
    if (argc == 2) {
        const std::string_view mode = argv[1];
        if (mode == "--empty-pattern") return empty_pattern() ? 0 : 1;
        if (mode == "--stou32" || mode == "--stou64") {
            const bool ok = check_unsigned(mode == "--stou64");
            co::println(argv[1], " boundaries verified=", ok);
            return ok ? 0 : 1;
        }
    }
    if (argc != 1) {
        co::println("Usage: strings_and_numbers [--empty-pattern | --stou32 | --stou64]");
        return 2;
    }

    co::string text("alpha,Beta,alpha");
    const size_t first = text.find("alpha");
    const size_t last = text.rfind("alpha");
    const size_t folded = text.ifind("beta");
    co::println("find=", first, " rfind=", last, " ifind=", folded);

    text.replace("Beta", "gamma");
    const auto parts = co::split(text, ',');
    if (first != 0 || last != 11 || folded != 6 ||
        parts.size() != 3 || parts[0] != "alpha" || parts[1] != "gamma" || parts[2] != "alpha") {
        co::println("Unexpected string search or split result");
        return 1;
    }
    co::println("split: ", parts[0], " / ", parts[1], " / ", parts[2]);

    co::string sized("abc");
    sized.append(sized.data() + 1, sized.size() - 1);
    co::string terminated("abc");
    terminated.append(terminated.c_str() + 1);

    const char bytes[] = {'A', '\0', 'B'};
    co::string binary(bytes, sizeof(bytes));
    binary.append(binary.data() + 1, 2);
    if (sized != "abcbc" || terminated != "abcbc" ||
        binary.size() != 5 || binary[1] != '\0' || binary[2] != 'B' ||
        binary[3] != '\0' || binary[4] != 'B') {
        co::println("Unexpected self-append result");
        return 1;
    }
    co::println("self-append: ", sized, " / ", terminated, "; binary size=", binary.size());

    int number_error = 0;
    const int number = co::stoi("42", &number_error);
    int fraction_error = 0;
    const double fraction = co::stod("3.125", &fraction_error);
    int invalid_error = 0;
    co::stoi("not-a-number", &invalid_error);

    char buffer[32];
    const co::string formatted(buffer, co::dtoa(fraction, buffer));
    if (number_error != 0 || number != 42 || fraction_error != 0 ||
        invalid_error == 0 || formatted != "3.125") {
        co::println("Unexpected numeric conversion result");
        return 1;
    }
    co::println("integer=", co::to_string(number), " decimal=", formatted, " invalid input detected");
}
