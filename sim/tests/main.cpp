// Automated checks. Each simulator brick adds its checks here.
// No test framework yet: a failed CHECK prints where it failed and the
// program returns 1, which ctest reports as a failure.
#include <iostream>

static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " \
                      << #cond << "\n";                                    \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

int main() {
    CHECK(1 + 1 == 2);  // the build and test chain works

    if (failures == 0) {
        std::cout << "all checks passed\n";
    }
    return failures == 0 ? 0 : 1;
}
