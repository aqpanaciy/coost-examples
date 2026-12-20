#include "co/co.h"
#include "co/unitest.h"

#include <array>
#include <numeric>

DEF_bool(demo_failure, false, "Report one intentional failure after the workers finish");

DEF_test(async_results) {
    std::array<int, 4> squares{};
    co::wait_group done(squares.size());
    for (size_t i = 0; i < squares.size(); ++i) {
        go([&squares, done, i] {
            co::sleep(1);
            const int value = static_cast<int>(i + 1);
            squares[i] = value * value;
            done.done();
        });
    }
    done.wait();

    // Only the test runner updates the current case and records expectations.
    DEF_case(squares_in_input_order);
    const std::array<int, 4> expected{1, 4, 9, 16};
    for (size_t i = 0; i < squares.size(); ++i) {
        EXPECT_EQ(squares[i], expected[i]);
    }

    DEF_case(total);
    const int sum = std::accumulate(squares.begin(), squares.end(), 0);
    EXPECT_EQ(sum, 30);
    if (FLG_demo_failure) {
        DEF_case(wrong_total);
        EXPECT_EQ(sum, 31);
    }
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    return co::run_unitests();
}
