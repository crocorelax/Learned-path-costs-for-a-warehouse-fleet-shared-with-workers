#pragma once

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>

namespace sim {

// Random numbers that are identical on every compiler.
// std::mt19937_64 is fully specified by the C++ standard, but the
// std::uniform_*_distribution classes are not: MSVC and GCC give different
// numbers for the same seed. So integers are drawn here by hand.
class Rng {
public:
    explicit Rng(std::uint64_t seed) : engine_(seed) {}

    // Uniform integer in [0, n). n must be at least 1.
    std::uint64_t below(std::uint64_t n) {
        if (n == 0) {
            throw std::invalid_argument("Rng::below: n must be at least 1");
        }
        // Reject the top values that would make small results more likely.
        // Example with n = 3 on 4 possible values {0, 1, 2, 3}: 3 is rejected,
        // so 0, 1 and 2 each come out a third of the time.
        constexpr std::uint64_t max = std::numeric_limits<std::uint64_t>::max();
        const std::uint64_t excess = (max % n + 1) % n;  // 2^64 mod n
        std::uint64_t x = engine_();
        while (x > max - excess) {
            x = engine_();
        }
        return x % n;
    }

private:
    std::mt19937_64 engine_;
};

}  // namespace sim
