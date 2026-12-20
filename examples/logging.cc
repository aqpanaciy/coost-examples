#include "co/flag.h"
#include "co/fs.h"
#include "co/log.h"
#include "co/print.h"
#include "co/rand.h"
#include "co/thread.h"

#include <string_view>

static co::sync_event& written() {
    static co::sync_event event;
    return event;
}

static bool check_archives(const co::string& dir, int last) {
    const auto prefix = dir + "/logging";
    fs::file index(prefix + ".log.list", 'r');
    if (!index || fs::exists(prefix + ".log")) return false;
    const auto paths = co::split(index.read(4096), '\n');
    const auto names = fs::dir(dir).all();
    const size_t count = last == 1 ? 1 : 2;
    const int first = last - static_cast<int>(count) + 1;
    // Every record exceeds the threshold, so only archives and the list remain.
    if (paths.size() != count || names.size() != count + 1) return false;
    for (size_t i = 0; i < count; ++i) {
        const auto& path = paths[i];
        if (!path.starts_with(prefix + "_") || !path.ends_with(".log")) return false;
        bool listed = false;
        for (const auto& name : names) {
            if (dir + "/" + name == path) listed = true;
        }
        fs::file archive(path, 'r');
        if (!listed || !archive) return false;
        const auto data = archive.read(4096);
        const auto marker = co::string("[batch-") + co::to_string(first + static_cast<int>(i)) + "]";
        if (data.find('\n') != data.size() - 1 || !data.ends_with(marker + co::string(512, 'x') + "\n")) return false;
    }
    return true;
}

static int rotate_logs(char** argv) {
    const auto dir = co::string("build/rotation-") + co::randstr(16);
    if (!fs::mkdir(dir, true) || !flag::set_value("log_dir", dir.c_str()) ||
        !flag::set_value("max_log_file_size", "256") ||
        !flag::set_value("max_log_file_num", "2") ||
        !flag::set_value("log_flush_ms", "64")) return 1;

    // On this revision the callback runs after the local write and rotation.
    log::set_write_cb([](const void*, size_t) { written().notify_one(); }, true);
    flag::parse(1, argv);
    bool ok = true;
    for (int i = 1; i <= 4; ++i) {
        log::info("[batch-", i, "]", co::string(512, 'x'));
        if (!written().wait(3000) || (i == 1 && !check_archives(dir, 1))) {
            ok = false;
            break;
        }
    }
    log::close();
    if (!ok || !check_archives(dir, 4)) {
        co::println("Rotation check failed in ", dir);
        return 1;
    }
    co::println("rotation verified: archives=2 batches=3,4 directory=", dir);
    return 0;
}

DEF_string(input, "", "Optional input file to open");

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--log_rotation") return rotate_logs(argv);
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
