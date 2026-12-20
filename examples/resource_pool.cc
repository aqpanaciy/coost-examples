#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"

#include <array>
#include <atomic>
#include <set>

struct Resource {
    int owner;
    int serial;
};

static std::atomic<int> created{0}, destroyed{0};

static void* acquire() {
    return new Resource{co::sched_id(), ++created};
}

static void release(void* item) {
    delete static_cast<Resource*>(item);
    ++destroyed;
}

static bool borrow(const co::pool& pool) {
    const int owner = co::sched_id();
    int cached;
    {
        co::pool_guard<Resource> outer(pool);
        co::pool_guard<Resource> inner(pool);
        if (outer->owner != owner || inner->owner != owner ||
            outer->serial == inner->serial) return false;
        cached = inner->serial;
        // The inner guard returns first. The cache is then full, so the
        // outer resource is destroyed by the release callback.
    }
    co::pool_guard<Resource> again(pool);
    return again->owner == owner && again->serial == cached;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    std::array<int, 8> owners{};
    {
        // Capacity limits idle resources per scheduler. Each borrower chooses
        // to hold at most two resources and does not yield between borrows.
        co::pool pool(acquire, release, 1);
        co::wait_group done(owners.size());
        for (size_t i = 0; i < owners.size(); ++i) {
            go([&, i, done] {
                owners[i] = borrow(pool) ? co::sched_id() : -1;
                done.done();
            });
        }
        done.wait();
        const std::set<int> used(owners.begin(), owners.end());
        if (used.count(-1)) return 1;
        const int idle = created.load() - destroyed.load();
        if (idle != static_cast<int>(used.size()) || destroyed.load() != static_cast<int>(owners.size())) return 1;
        co::println("schedulers=", co::sched_num(), " reused=8 idle=", idle);
    }
    co::println("created=", created.load(), " destroyed=", destroyed.load());
    return created.load() == destroyed.load() ? 0 : 1;
}
