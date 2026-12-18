#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    co::mutex lock;
    co::event ready;
    co::wait_group done(5);
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        go([lock, ready, done, &count] {
            for (int j = 0; j < 100; ++j) {
                co::mutex_guard guard(lock);
                if (++count == 400) ready.notify_one();
            }
            done.done();
        });
    }

    bool signaled = false;
    bool timed_out = false;
    bool reused = false;
    go([ready, done, &signaled, &timed_out, &reused] {
        signaled = ready.wait(2000);
        // The first wait consumes the only signal on this auto-reset event.
        timed_out = !ready.wait(30);
        co::pool pool([]() -> void* { return new int(0); },
                      [](void* item) { delete static_cast<int*>(item); }, 1);
        {
            co::pool_guard<int> item(pool);
            *item = 42;
        }
        {
            co::pool_guard<int> item(pool);
            reused = *item == 42;
        }
        done.done();
    });
    done.wait();
    co::println("count=", count, " signaled=", signaled, " timed_out=", timed_out,
                " reused=", reused);
    return count == 400 && signaled && timed_out && reused ? 0 : 1;
}
