#include "co/benchmark.h"
#include "co/print.h"

DEF_uint32(parts, 32, "Number of four-byte chunks per string (1..1024)");

co::string assemble(bool reserve) {
    co::string result;
    if (reserve) result.reserve(4 * FLG_parts);
    for (uint32 i = 0; i < FLG_parts; ++i) result.append("abcd", 4);
    return result;
}

static size_t scan_count(const co::string& text) {
    size_t count = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == 'b') ++count;
    }
    return count;
}

static size_t find_count(const co::string& text) {
    size_t count = 0;
    for (auto pos = text.find('b'); pos != co::string::npos; pos = text.find('b', pos + 1)) {
        ++count;
    }
    return count;
}

BM_group(string_build) {
    BM_add(append) {
        auto value = assemble(false);
        BM_use(value);
    }
    BM_add(reserve_then_append) {
        auto value = assemble(true);
        BM_use(value);
    }

    // Start a new baseline for counting on the same prebuilt input.
    const auto text = assemble(true);
    BM_sub_group_begin
    BM_add(scan_bytes) {
        auto count = scan_count(text);
        BM_use(count);
    }
    BM_add(find_each) {
        auto count = find_count(text);
        BM_use(count);
    }
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    if (FLG_parts < 1 || FLG_parts > 1024) {
        co::println("Use --parts=1..1024");
        return 2;
    }
    const auto baseline = assemble(false);
    if (baseline.size() != 4 * FLG_parts || baseline != assemble(true)) return 1;
    if (scan_count(baseline) != FLG_parts || find_count(baseline) != FLG_parts) {
        co::println("Unexpected number of matches");
        return 1;
    }
    co::println("verified matches=", FLG_parts);
    co::run_benchmarks();
}
