#pragma once

#include "co/co.h"
#include "co/defer.h"
#include "co/flag.h"
#include "co/print.h"

#include <chrono>
#include <cstdlib>
#include <future>

namespace loopback {

constexpr sock_t invalid = static_cast<sock_t>(-1);
constexpr int timeout_ms = 2000;
constexpr const char* ipv4 = "127.0.0.1";

inline bool configure(int argc, char** argv, const uint32& port) {
    flag::set_value("log_dir", "build/network-logs");
    // Queue server startup and client work in order on one scheduler.
    flag::set_value("co_sched_num", "1");
    flag::parse(argc, argv);
    if (port == 0 || port > 65535 || co::sched_num() != 1) {
        co::println("Use port 1..65535 and one scheduler");
        return false;
    }
    return true;
}

// Keep the caller's objects alive while a coroutine performs socket operations.
template<typename F>
bool run(F work) {
    std::promise<bool> done;
    auto result = done.get_future();
    go([done = std::move(done), work]() mutable { done.set_value(work()); });
    if (result.wait_for(std::chrono::seconds(15)) != std::future_status::ready) {
        co::println("Network example exceeded its 15-second deadline");
        std::_Exit(1);
    }
    return result.get();
}

inline bool failed(const char* operation) {
    const int error = co::error();
    co::println(operation, " failed (", error, "): ", co::strerror(error));
    return false;
}

} // namespace loopback
