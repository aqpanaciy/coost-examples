#include "co/benchmark.h"
#include "co/print.h"

DEF_uint32(parts, 32, "Number of four-byte chunks per string (1..1024)");

co::string assemble(bool reserve) {
    co::string result;
    if (reserve) result.reserve(4 * FLG_parts);
    for (uint32 i = 0; i < FLG_parts; ++i) result.append("abcd", 4);
    return result;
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
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    if (FLG_parts < 1 || FLG_parts > 1024) {
        co::println("Use --parts=1..1024");
        return 2;
    }
    const auto baseline = assemble(false);
    if (baseline.size() != 4 * FLG_parts || baseline != assemble(true)) return 1;
    co::run_benchmarks();
}
