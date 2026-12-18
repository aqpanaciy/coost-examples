#include "co/flag.h"
#include "co/fs.h"
#include "co/log.h"

DEF_string(input, "", "Optional input file to open");

int main(int argc, char** argv) {
    flag::set_value("log_dir", "build/example-logs");
    flag::set_value("also_log2console", "true");
    flag::parse(argc, argv);

    log::debug("Debug message");
    log::info("Logging example started");
    log::warn("Sample warning");

    if (!FLG_input.empty()) {
        const fs::file input(FLG_input, 'r');
        if (!input) {
            const int error = co::error();
            log::error("Cannot open ", FLG_input, " (", error, "): ", co::strerror(error));
            log::close();
            return 2;
        }
        log::info("Opened ", FLG_input);
    }

    log::close();
}
