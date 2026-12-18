#include "co/flag.h"
#include "co/print.h"

#include <thread>

DEF_string(label, "default", "Label shown in the output", l);
DEF_uint32(count, 3, "Number to display", n);
DEF_bool(workers, false, "Print messages from two worker threads");

int main(int argc, char** argv) {
    flag::set_program_version("flags_config 1.0");
    flag::alias("version", "v");
    const auto args = flag::parse(argc, argv);

    co::println("label=", FLG_label, " count=", FLG_count, " workers=", FLG_workers);
    for (size_t i = 0; i < args.size(); ++i) {
        co::println("arg[", i, "]=", args[i]);
    }

    if (FLG_workers) {
        const auto print = [](int id) { co::println("worker ", id, " ready"); };
        std::thread first(print, 1);
        std::thread second(print, 2);
        first.join();
        second.join();
    }
}
