#include "utility_io.h"
#include "co/defer.h"
#include "co/flag.h"
#include "co/log.h"

DEF_string(input, "examples/data/job.json", "Text file to inspect", i);
DEF_string(label, "sample", "Label for the report");

int main(int argc, char** argv) {
    flag::set_program_version("cli_skeleton 1.0");
    flag::set_value("log_dir", "build/cli-logs");
    const auto args = flag::parse(argc, argv);
    defer(log::close());

    if (args.size() > 1 || (!args.empty() && !args[0].ends_with(".conf")) || FLG_label.empty()) {
        co::println("Usage: cli_skeleton [settings.conf] --input=FILE --label=NAME");
        return 2;
    }
    co::string text;
    const int status = utility::read_text(FLG_input, text);
    if (status != 0) {
        log::error("Cannot inspect ", FLG_input);
        return status;
    }
    co::string report;
    report << "label=" << FLG_label << " input=" << FLG_input << " lines=" << co::split(text, '\n').size();
    log::info("Inspected file: ", report);
    co::println(report);
}
