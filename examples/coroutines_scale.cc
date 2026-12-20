#include "co/atomic.h"
#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"
#include "co/time.h"

#include <memory>

DEF_uint32(count, 256, "Number of coroutines (1..20000)");

struct Batch {
    uint32 started = 0;
    uint32 completed = 0;
    co::event all_started;
    co::event release{true};
    co::event all_done;
};

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    const uint32 count = FLG_count;
    if (count < 1 || count > 20000) {
        co::println("Use --count=1..20000");
        return 2;
    }

    // Workers retain their state even if the main thread reaches its deadline.
    auto batch = std::make_shared<Batch>();
    co::timer elapsed;
    for (uint32 i = 0; i < count; ++i) {
        go([batch, count] {
            if (co::atomic_inc(&batch->started) == count) batch->all_started.notify_one();
            batch->release.wait();
            if (co::atomic_inc(&batch->completed) == count) batch->all_done.notify_one();
        });
    }

    // Both waits share one budget. Always release workers, even on timeout.
    auto wait = [&](const co::event& event) {
        const int64 remaining = 15000 - elapsed.ms();
        return remaining > 0 && event.wait(static_cast<uint32>(remaining));
    };
    const bool ready = wait(batch->all_started);
    batch->release.notify_all();
    const bool finished = wait(batch->all_done);
    const auto started = co::atomic_load(&batch->started);
    const auto completed = co::atomic_load(&batch->completed);
    co::println("coroutines=", count, " started=", started, " completed=", completed,
                " schedulers=", co::sched_num(), " elapsed_ms=", elapsed.ms());
    if (!ready || !finished) {
        co::println("Coroutine deadline exceeded while waiting for ", ready ? "completion" : "startup");
        return 1;
    }
    return started == count && completed == count ? 0 : 1;
}
