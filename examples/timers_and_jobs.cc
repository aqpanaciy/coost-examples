#include "co/flag.h"
#include "co/print.h"
#include "co/tasked.h"
#include "co/thread.h"
#include "co/time.h"

#include <ctime>

DEF_bool(calendar, false, "Run both calendar jobs at the next local time slot");

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    co::timer elapsed;
    co::sync_event finished;
    int once = 0;
    int repeats = 0;
    co::tasked jobs;

    // The scheduler runs these callbacks serially. Only main calls stop().
    const int required = FLG_calendar ? 1 : 2;
    auto record = [&](const char* name, int& count) {
        ++count;
        co::println(co::now.str("%H:%M:%S"), " ", name, " #", count);
        if (once == 1 && repeats >= required) finished.notify_one();
    };
    if (FLG_calendar) {
        const auto target = std::time(nullptr) + 3;
        const std::tm local = *std::localtime(&target);
        jobs.run_at([&] { record("run_at", once); }, local.tm_hour, local.tm_min, local.tm_sec);
        jobs.run_daily([&] { record("run_daily", repeats); }, local.tm_hour, local.tm_min, local.tm_sec);
    } else {
        jobs.run_in([&] { record("run_in", once); }, 1);
        jobs.run_every([&] { record("run_every", repeats); }, 1);
    }

    const bool completed = finished.wait(8000);
    jobs.stop();
    co::println("completed=", completed, " elapsed_ms=", elapsed.ms());
    return completed && once == 1 && repeats >= required ? 0 : 1;
}
