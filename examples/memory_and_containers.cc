#include "co/align.h"
#include "co/clist.h"
#include "co/defer.h"
#include "co/mem.h"
#include "co/print.h"
#include "co/stl.h"

#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

bool check_buffer() {
    constexpr size_t initial = co::align_up<64>(77);
    size_t size = initial;
    auto* data = static_cast<char*>(co::alloc(size, 64));
    if (!data) return false;
    defer(co::free(data, size));
    if (size != 128 || co::align_down<64>(data) != data ||
        co::align_up<64>(data + 1) != data + 64) return false;
    std::memset(data, 'A', size);

    auto* grown = static_cast<char*>(co::realloc(data, size, 512));
    if (!grown) return false;
    data = grown;
    size = 512;  // co::free needs the current allocation size.
    for (size_t i = 0; i < initial; ++i) {
        if (data[i] != 'A') return false;
    }
    return true;
}

struct Tracked {
    explicit Tracked(int& count) : destroyed(count) {}
    ~Tracked() { ++destroyed; }
    int& destroyed;
};

struct Lifetime {
    ~Lifetime() { std::puts("static object destroyed"); }
};

bool check_owners() {
    int destroyed = 0;
    auto* raw = co::_new<Tracked>(destroyed);
    co::_delete(raw);
    if (destroyed != 1) return false;
    {
        auto sole = co::make_unique<Tracked>(destroyed);
        auto owner = co::make_shared<Tracked>(destroyed);
        auto copy = owner;
        if (owner.use_count() != 2) return false;
        owner.reset();
        if (copy.use_count() != 1 || destroyed != 1) return false;
    }
    return destroyed == 3;
}

bool check_containers() {
    co::deque<int> values{2, 1, 2};
    co::map<int, int> counts;
    for (int value : values) ++counts[value];
    if (counts.at(2) != 2 || counts.at(1) != 1) return false;

    // Nodes belong to the caller and must outlive the list.
    co::clink first{}, middle{}, last{};
    co::clist queue;
    queue.push_back(&first);
    queue.push_back(&middle);
    queue.push_back(&last);
    queue.erase(&middle);
    return queue.pop_front() == &first && queue.pop_back() == &last && queue.empty();
}

static bool check_stl() {
    const co::list<int> input{3, 1, 3, 2};
    const co::set<int> keys(input.begin(), input.end());
    co::hash_map<int, int> counts;
    for (int key : input) ++counts[key];
    if (input.size() != 4 || input.front() != 3 || input.back() != 2 ||
        keys.size() != 3 || counts.size() != 3) return false;

    // Walk the sorted keys, independent of the hash map's iteration order.
    int expected = 1;
    for (int key : keys) {
        const auto it = counts.find(key);
        if (key != expected || it == counts.end() || it->second != (key == 3 ? 2 : 1)) return false;
        ++expected;
    }

    int destroyed = 0;
    {
        std::vector<Tracked, co::stl_allocator<Tracked>> items;
        // Reserve first so relocation cannot add extra destructor calls.
        items.reserve(keys.size());
        for (size_t i = 0; i < keys.size(); ++i) items.emplace_back(destroyed);
        if (items.size() != 3 || destroyed != 0) return false;
        items.pop_back();
        if (destroyed != 1) return false;
    }
    return destroyed == 3;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--stl") {
        if (!check_stl()) {
            std::puts("Container or lifetime check failed");
            return 1;
        }
        std::puts("list=4 keys=3 counts=1,1,2 destroyed=3");
        return 0;
    }
    if (argc != 1) {
        std::puts("Usage: memory_and_containers [--stl]");
        return 2;
    }
    co::make_static<Lifetime>();
    if (!check_buffer() || !check_owners() || !check_containers()) return 1;
    std::puts("buffer and containers verified, 3 objects destroyed before main returns");
    return 0;
}
