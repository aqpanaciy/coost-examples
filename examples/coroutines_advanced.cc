#include "co/co.h"
#include "co/defer.h"
#include "co/flag.h"
#include "co/print.h"

#include <cerrno>
#include <chrono>
#include <future>

static bool check_io_timeout() {
    const sock_t socket = co::udp_socket();
    if (socket == static_cast<sock_t>(-1)) return false;
    defer(co::close(socket));
    if (co::bind(socket, co::sockaddr("127.0.0.1", 0)) != 0) return false;

    // recvfrom posts the read to IOCP on Windows. No sender is needed.
    char buffer[16];
    co::sockaddr peer;
    const int received = co::recvfrom(socket, buffer, sizeof(buffer), peer, 50);
    return received == -1 && co::error() == ETIMEDOUT;
}

static bool run_example() {
    auto* current = co::coroutine();
    const bool local = co::on_stack(&current);
    co::println("scheduler=", co::sched_id(), " coroutine=", co::coroutine_id(),
                " on_stack=", local);

    // With a single scheduler this helper can run only after we yield.
    go([current] { co::resume(current); });
    co::yield();
    const bool resumed = co::coroutine() == current && !co::timeout();

    co::add_timer(30);
    co::yield();
    const bool timer_expired = co::timeout();
    const bool io_expired = check_io_timeout();
    co::println("resumed=", resumed, " timer_timeout=", timer_expired,
                " io_timeout=", io_expired);
    return local && resumed && timer_expired && io_expired;
}

int main(int argc, char** argv) {
    flag::set_value("co_sched_num", "1");
    flag::parse(argc, argv);
    if (co::sched_num() != 1) {
        co::println("This example requires one scheduler");
        return 2;
    }

    std::promise<bool> completion;
    auto result = completion.get_future();
    go([promise = std::move(completion)]() mutable { promise.set_value(run_example()); });
    if (result.wait_for(std::chrono::seconds(5)) != std::future_status::ready) {
        co::println("Coroutine completion deadline exceeded");
        return 1;
    }
    return result.get() ? 0 : 1;
}
