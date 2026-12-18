#include "co/print.h"
#include "co/string.h"

int main() {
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
