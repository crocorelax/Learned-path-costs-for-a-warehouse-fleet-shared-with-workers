#pragma once

#include <cstdint>

namespace sim {

// What a run is for. The same seed number used for training and for
// evaluation must not give the same run, or a network could be tested on
// situations it was trained on.
enum class SeedUse : std::uint64_t {
    Training = 1,
    Validation = 2,
    Evaluation = 3,
};

// One seed per source of randomness. Each source draws only from its own
// stream, so changing one part of a run does not shift the others.
struct Seeds {
    std::uint64_t starts;         // robot start cells
    std::uint64_t tasks;          // robot goals
    std::uint64_t worker_trips;   // where and when workers go
    std::uint64_t worker_motion;  // small random choices while walking
    std::uint64_t planner;        // tie-breaking inside a planner
};

// SplitMix64 mixing step (Steele, Lea and Flood 2014): turns nearby inputs
// into unrelated 64-bit outputs. Pure integer arithmetic, so it gives the
// same result on every compiler.
constexpr std::uint64_t mix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

namespace detail {
// Stream numbers are fixed forever: a new stream gets a new number, so
// adding one never changes the seeds of the existing ones.
enum : std::uint64_t {
    kStarts = 1,
    kTasks = 2,
    kWorkerTrips = 3,
    kWorkerMotion = 4,
    kPlanner = 5,
};

constexpr std::uint64_t stream_seed(SeedUse use, std::uint64_t seed, std::uint64_t stream) {
    return mix64(mix64(mix64(static_cast<std::uint64_t>(use)) ^ seed) ^ stream);
}
}  // namespace detail

// All stream seeds of one run, from its use and its seed number.
constexpr Seeds derive_seeds(SeedUse use, std::uint64_t seed) {
    return Seeds{
        detail::stream_seed(use, seed, detail::kStarts),
        detail::stream_seed(use, seed, detail::kTasks),
        detail::stream_seed(use, seed, detail::kWorkerTrips),
        detail::stream_seed(use, seed, detail::kWorkerMotion),
        detail::stream_seed(use, seed, detail::kPlanner),
    };
}

}  // namespace sim
