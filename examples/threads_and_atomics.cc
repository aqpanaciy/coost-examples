#include "co/atomic.h"
#include "co/print.h"
#include "co/thread.h"

#include <array>

int main() {
    co::sync_event start(true, false);
    if (start.wait(20)) return 1;

    int processed = 0;
    int first_worker = -1;
    int winners = 0;
    std::array<std::thread, 4> workers;
    for (int i = 0; i < 4; ++i) {
        workers[i] = std::thread([&, i] {
            if (!start.wait(2000)) return;
            // atomic_cas returns the value observed before the exchange.
            if (co::atomic_cas(&first_worker, -1, i) == -1) co::atomic_inc(&winners);
            for (int j = 0; j < 1000; ++j) co::atomic_inc(&processed);
            co::println("worker=", i, " thread=", co::thread_id());
        });
    }
    start.notify_all();
    for (auto& worker : workers) worker.join();

    const int total = co::atomic_load(&processed);
    co::println("processed=", total, " first_worker=", first_worker, " winners=", winners);
    return total == 4000 && winners == 1 ? 0 : 1;
}
