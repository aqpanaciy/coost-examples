#include "co/defer.h"
#include "co/fs.h"
#include "co/json.h"
#include "co/print.h"
#include "co/rand.h"
#include "co/tasked.h"
#include "co/thread.h"

#include <iterator>

struct Settings {
    int64 version = 0;
    int64 workers = 0;
};

static const char* reload(const co::string& path, co::string& previous, Settings& active) {
    fs::file input(path, 'r');
    if (!input) return "open error";
    const auto bytes = input.read(1025);
    if (bytes.empty() || bytes.size() > 1024 || input.size() != int64(bytes.size())) {
        return "invalid size";
    }
    // A small file can change without a visible change in size or timestamp.
    if (bytes == previous) return "unchanged";
    previous = bytes;

    json::any doc;
    if (!doc.parse_from(bytes)) return "invalid JSON";
    const auto& version = doc.get("version");
    const auto& workers = doc.get("workers");
    if (!version.is_int() || !workers.is_int()) return "invalid types";
    const Settings candidate{version.as_int64(), workers.as_int64()};
    if (candidate.version <= active.version || candidate.workers < 1 || candidate.workers > 8) {
        return "invalid settings";
    }
    active = candidate;
    return "applied";
}

static bool save(const co::string& path, const co::string& data) {
    fs::file output(path, 'w');
    return output && output.write(data) == data.size();
}

static bool run(const co::string& path) {
    const struct Step {
        const char* data;
        const char* expected;
        Settings active;
    } steps[] = {
        {R"({"version":1,"workers":2})", "applied", {1, 2}},
        {nullptr, "unchanged", {1, 2}},
        {R"({"version":2,"workers":4})", "applied", {2, 4}},
        {R"({"version":1,"workers":8})", "invalid settings", {2, 4}},
        {R"({"version":3,"workers":"6"})", "invalid types", {2, 4}},
        {R"({"version":3,"workers":0})", "invalid settings", {2, 4}},
        {R"({"version":3,)", "invalid JSON", {2, 4}},
        {R"({"version":3,"workers":6})", "applied", {3, 6}},
    };
    if (!save(path, steps[0].data)) return false;
    Settings active;
    co::string previous;
    size_t i = 0;
    co::sync_event finished;
    co::tasked jobs;
    jobs.run_every([&] {
        if (i == std::size(steps)) return;
        const auto& step = steps[i];
        const co::string status = reload(path, previous, active);
        co::println(status, " version=", active.version, " workers=", active.workers);
        if (status != step.expected || active.version != step.active.version ||
            active.workers != step.active.workers) {
            finished.notify_one();
            return;
        }
        // Stage the next edit between polls so no reader sees a partial write.
        ++i;
        if (i == std::size(steps) ||
            (steps[i].data && !save(path, steps[i].data))) finished.notify_one();
    }, 1);
    const bool completed = finished.wait(15000);
    jobs.stop();
    return completed && i == std::size(steps);
}

int main() {
    const auto dir = co::string("build/reload-") + co::randstr(16);
    if (!fs::mkdir(dir, true)) return 1;
    bool ok;
    {
        defer(fs::rm(dir, true));
        ok = run(dir + "/settings.json");
    }
    co::println("scheduler stopped, cleanup=", !fs::exists(dir));
    return ok && !fs::exists(dir) ? 0 : 1;
}
