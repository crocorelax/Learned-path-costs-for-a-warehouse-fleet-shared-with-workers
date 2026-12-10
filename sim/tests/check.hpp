#pragma once

// Minimal checks, no test framework. A failed check prints where it failed
// and counts one failure; main() returns 1 if any check failed, which
// ctest reports as a failed test.

#include <iostream>

namespace simtest {
inline int failures = 0;
}

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " \
                      << #cond << "\n";                                    \
            ++simtest::failures;                                           \
        }                                                                  \
    } while (0)

// Checks that `expr` throws an exception of type `type`.
#define CHECK_THROWS(type, expr)                                                  \
    do {                                                                          \
        bool thrown_ = false;                                                     \
        try {                                                                     \
            (void)(expr);                                                         \
        } catch (const type&) {                                                   \
            thrown_ = true;                                                       \
        } catch (...) {                                                           \
        }                                                                         \
        if (!thrown_) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_THROWS failed: " \
                      << #expr << " did not throw " << #type << "\n";             \
            ++simtest::failures;                                                  \
        }                                                                         \
    } while (0)
