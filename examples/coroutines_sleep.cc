#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"
#include "co/time.h"

#include <string>

static bool trace(bool cooperative) {
    // All accesses to the trace occur on the same scheduler thread.
    std::string events;
    co::wait_group done(2);
    co::timer elapsed;
    go([&events, cooperative, done] {
        events = "start";
        go([&events, done] {
            events += " peer";
            done.done();
        });
        if (cooperative) {
            co::sleep(80);
        } else {
            time::sleep(80);
        }
        events += " end";
        done.done();
    });
    done.wait();
    co::println(cooperative ? "co::sleep " : "time::sleep ", events.c_str(),
                " elapsed_ms=", elapsed.ms());
    return events == (cooperative ? "start peer end" : "start end peer");
}

int main(int argc, char** argv) {
    flag::set_value("co_sched_num", "1");
    flag::parse(argc, argv);
    if (co::sched_num() != 1) {
        co::println("This example requires one scheduler");
        return 2;
    }
    return trace(true) && trace(false) ? 0 : 1;
}
