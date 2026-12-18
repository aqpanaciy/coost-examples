#include "co/assert.h"
#include "co/flag.h"
#include "co/log.h"
#include "co/print.h"

DEF_string(scenario, "", "Failure to demonstrate: assert or check");

int main(int argc, char** argv) {
    flag::set_value("log_dir", "build/example-crashes");
    flag::parse(argc, argv);

    if (FLG_scenario == "assert") {
        runtime_assert(false, "Intentional runtime_assert failure");
    }
    if (FLG_scenario == "check") {
        log::check(false, "Intentional log::check failure");
    }

    co::println("Usage: crash_report --scenario=assert|check");
    log::close();
    return FLG_scenario.empty() ? 0 : 2;
}
