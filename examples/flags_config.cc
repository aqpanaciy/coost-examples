#include "co/flag.h"
#include "co/print.h"

#include <string_view>
#include <thread>

DEF_string(label, "default", "Label shown in the output", l);
DEF_uint32(count, 3, "Number to display", n);
DEF_bool(workers, false, "Print messages from two worker threads");

int main(int argc, char** argv) {
    flag::set_program_version("flags_config 1.0");
    flag::alias("version", "v");
    const bool lifecycle = argc > 1 && std::string_view(argv[1]) == "lifecycle";
    flag::hide("workers");
    if (lifecycle) {
        // Treat the subcommand as argv[0] for the parser.
        --argc;
        ++argv;
        static co::string trace;
        flag::run_before_parse([] {
            trace << "before=" << FLG_count;
            flag::set_config_path("examples/data/flags.conf");
        });
        flag::run_after_parse([] {
            trace << " after=" << FLG_count;
            co::println(trace);
        });
    } else {
        flag::unhide("workers");
    }
    const auto args = flag::parse(argc, argv);

    if (lifecycle && FLG_count == 0) {
        co::println("count must be positive");
        return 2;
    }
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
