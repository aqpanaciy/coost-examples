#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"

#include <atomic>
#include <memory>
#include <utility>

struct Operation {
    co::event ready;
    std::atomic<int> result{0};
};

static bool run(bool late) {
    co::wait_group done(2);
    co::event release;
    auto op = std::make_shared<Operation>();
    bool ready = false;
    int observed = 0;
    int completed = 0;

    go([op, release, done, &completed] {
        release.wait();
        op->result.store(42);
        op->ready.notify_one();
        completed = op->result.load();
        done.done();
    });
    go([op = std::move(op), release, done, late, &ready, &observed]() mutable {
        if (!late) release.notify_one();
        ready = op->ready.wait(late ? 30 : 3000);
        observed = op->result.load();
        // A timeout ends this wait without cancelling the worker. In the late
        // case only the worker owns the result by the time we let it finish.
        op.reset();
        if (late) release.notify_one();
        done.done();
    });
    done.wait();
    co::println(late ? "late" : "early", " ready=", ready, " observed=", observed,
                " worker_result=", completed);
    return ready == !late && observed == (late ? 0 : 42) && completed == 42;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    co::println("schedulers=", co::sched_num());
    return run(false) && run(true) ? 0 : 1;
}
