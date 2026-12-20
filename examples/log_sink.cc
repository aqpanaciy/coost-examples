#include "co/flag.h"
#include "co/fs.h"
#include "co/log.h"
#include "co/print.h"
#include "co/rand.h"

#include <string>
#include <string_view>

static std::string captured;

static void collect(const void* data, size_t size) {
    // The buffer belongs to the logger and can contain several records.
    captured.append(static_cast<const char*>(data), size);
}

int main(int argc, char** argv) {
    const bool local = argc == 2 && std::string_view(argv[1]) == "--local";
    if (argc > 1 && !local) {
        co::println("Usage: log_sink [--local]");
        return 2;
    }
    const auto dir = co::string("build/sink-") + co::randstr(16);
    if (!fs::mkdir(dir, true) || !flag::set_value("log_dir", dir.c_str())) return 1;
    log::set_write_cb(collect, local);
    flag::parse(1, argv);
    log::info("[sink-start]");
    log::warn("[sink-middle]");
    log::info("[sink-end]");
    log::close();

    // Read the copy only after the logging thread has stopped.
    size_t pos = 0;
    for (const char* marker : {"[sink-start]", "[sink-middle]", "[sink-end]"}) {
        const auto found = captured.find(marker, pos);
        if (found == std::string::npos || found != captured.rfind(marker)) {
            co::println("Missing or repeated marker: ", marker);
            return 1;
        }
        pos = found + 1;
    }

    const auto path = dir + "/log_sink.log";
    if (local) {
        fs::file file(path, 'r');
        if (!file || file.read(captured.size() + 1) != captured) return 1;
    } else if (!fs::dir(dir).all().empty()) {
        return 1;
    }
    co::println("markers=3 local=", local, " directory=", dir);
}
