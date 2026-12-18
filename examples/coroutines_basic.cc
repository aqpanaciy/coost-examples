#include "co/co.h"
#include "co/flag.h"
#include "co/print.h"

#include <array>

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    std::array<int, 3> squares{};
    co::wait_group done(squares.size());

    // Each coroutine owns one output slot, regardless of completion order.
    auto calculate = [done, &squares](int value) {
        co::sleep(10 * value);
        squares[value - 1] = value * value;
        co::println("value=", value, " coroutine=", co::coroutine_id(),
                    " scheduler=", co::sched_id());
        done.done();
    };
    go(calculate, 1);
    go(calculate, 2);
    go(co::once_closure(calculate, 3));
    done.wait();

    int total = 0;
    co::closure accumulate([&] {
        for (int square : squares) total += square;
    });
    accumulate();
    accumulate();
    co::println("Sum of squares over two passes: ", total);
    return squares == std::array<int, 3>{1, 4, 9} && total == 28 ? 0 : 1;
}
