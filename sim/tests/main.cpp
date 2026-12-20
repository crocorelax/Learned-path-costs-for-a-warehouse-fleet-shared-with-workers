// Automated checks. Each simulator brick adds a test_<brick>() function.
// A failed check prints where it failed, and the program returns 1, which
// ctest reports as a failure.
#include <iostream>

#include "tests/check.hpp"

void test_world();
void test_seeds();
void test_pibt();

int main() {
    test_world();
    test_seeds();
    test_pibt();

    if (simtest::failures == 0) {
        std::cout << "all checks passed\n";
        return 0;
    }
    std::cerr << simtest::failures << " check(s) failed\n";
    return 1;
}
