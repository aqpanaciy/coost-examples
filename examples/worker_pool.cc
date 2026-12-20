#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"

#include <array>
#include <deque>
#include <vector>

constexpr int jobs = 1000;
constexpr int workers = 4;
constexpr size_t capacity = 8;

struct Queue {
    co::mutex lock;
    std::deque<int> items;
    // Manual-reset events describe conditions. Recheck under the lock after waking.
    co::event readable{true}, writable{true, true};
    co::event producer_waiting;
    int submitted = 0;
    int pending_at_close = -1;

    void close_locked() {
        pending_at_close = static_cast<int>(items.size());
        readable.notify_all();
    }

    void push(int id, bool close_on_last) {
        for (;;) {
            {
                co::mutex_guard guard(lock);
                if (items.size() < capacity) {
                    items.push_back(id);
                    if (items.size() == capacity) writable.reset();
                    readable.notify_all();
                    ++submitted;
                    if (close_on_last && submitted == jobs) close_locked();
                    return;
                }
                producer_waiting.notify_one();
            }
            writable.wait();
        }
    }

    bool pop(int& id) {
        for (;;) {
            {
                co::mutex_guard guard(lock);
                if (!items.empty()) {
                    id = items.front();
                    items.pop_front();
                    if (items.empty() && pending_at_close < 0) readable.reset();
                    writable.notify_all();
                    return true;
                }
                if (pending_at_close >= 0) return false;
            }
            readable.wait();
        }
    }
};

static bool run(bool close_on_last) {
    Queue queue;
    co::wait_group producers(2), consumers(workers), first_job(workers), processed(jobs);
    std::array<std::vector<int>, workers> results;
    for (int p = 0; p < 2; ++p) {
        go([&, p, producers] {
            for (int id = p; id < jobs; id += 2) queue.push(id, close_on_last);
            producers.done();
        });
    }

    // Withhold consumers until a producer has encountered a full queue.
    queue.producer_waiting.wait();
    for (int w = 0; w < workers; ++w) {
        go([&, w, consumers] {
            int id;
            while (queue.pop(id)) {
                results[w].push_back(id);
                processed.done();
                // Give all four consumers work even on a single scheduler.
                if (results[w].size() == 1) {
                    first_job.done();
                    first_job.wait();
                }
            }
            consumers.done();
        });
    }

    producers.wait();
    if (!close_on_last) {
        processed.wait();
        co::mutex_guard guard(queue.lock);
        queue.close_locked();
    }
    consumers.wait();

    std::array<int, jobs> seen{};
    for (const auto& result : results) {
        if (result.empty()) return false;
        for (int id : result) {
            if (id < 0 || id >= jobs || ++seen[id] != 1) return false;
        }
    }
    for (int count : seen) if (count != 1) return false;
    const int pending = queue.pending_at_close;
    if (!queue.items.empty() || (close_on_last ? pending <= 0 : pending != 0)) return false;
    co::println("close=", close_on_last ? "nonempty" : "empty",
                " full=true consumers=4 unique=1000 remaining=0");
    return true;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    co::println("schedulers=", co::sched_num());
    return run(false) && run(true) ? 0 : 1;
}
