#include "co/print.h"
#include "co/string.h"

#include <cctype>

static bool check_formatting() {
    co::string message("line\n\"quoted\"\\");
    if (message.escape() != "line\\n\\\"quoted\\\"\\\\") return false;
    if (message.unescape() != "line\n\"quoted\"\\") return false;

    // Check the spelling of a pointer without printing its address.
    char buffer[2 + 2 * sizeof(void*)];
    const int n = co::ptoh(&message, buffer, sizeof(buffer));
    if (n <= 2 || buffer[0] != '0' || buffer[1] != 'x') return false;
    for (int i = 2; i < n; ++i) {
        if (!std::isxdigit(static_cast<unsigned char>(buffer[i]))) return false;
    }
    return true;
}

static int invalid(const char* reason) {
    co::println("Invalid record: ", reason);
    return 2;
}

int main(int argc, char** argv) {
    if (argc > 2) return invalid("expected one record");
    co::string record(argc == 2 ? argv[1] : "  job[42,true,alpha,beta] \t");
    record.trim();
    if (!record.match("job[?*]")) return invalid("expected job[...]");
    record.remove_prefix("job[").remove_suffix("]");

    // Stop after two separators so the label may contain commas.
    const auto fields = co::split(record, ',', 2);
    if (fields.size() != 3 || fields[0].empty() || fields[1].empty() || fields[2].empty()) {
        return invalid("expected three nonempty fields");
    }
    int error = 0;
    const auto count = co::stoi(fields[0], &error);
    if (error) return invalid("bad count");
    const bool enabled = co::stob(fields[1], &error);
    if (error) return invalid("bad boolean");

    if (!check_formatting()) {
        co::println("Unexpected escape or pointer format");
        return 1;
    }
    co::println("count=", count, " enabled=", enabled, " label=", fields[2]);
    co::println("escape round-trip and pointer format verified");
}
