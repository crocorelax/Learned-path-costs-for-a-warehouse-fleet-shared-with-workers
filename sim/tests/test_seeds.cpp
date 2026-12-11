// Checks for the random streams: one seed number gives one seed per source
// of randomness. See docs/design/random_streams.md.

#include <set>
#include <string>

#include "tests/check.hpp"
#include "world/map.hpp"
#include "world/seeds.hpp"
#include "world/world.hpp"

using namespace sim;

namespace {

// mix64 is the SplitMix64 step: its first output from state 0 is a
// published reference value.
static_assert(mix64(0) == 0xE220A8397B1DCDAFULL, "mix64 is not SplitMix64");

void pinned_values() {
    // Computed once with GCC on Linux; any compiler must give the same.
    const Seeds s = derive_seeds(SeedUse::Evaluation, 1);
    CHECK(s.starts == 2931004567720371905ULL);
    CHECK(s.tasks == 12751488248376797752ULL);
    CHECK(s.worker_trips == 8907819545844116965ULL);
    CHECK(s.worker_motion == 3514791389338845708ULL);
    CHECK(s.planner == 1056535091973960880ULL);
}

void streams_are_separate() {
    const Seeds s = derive_seeds(SeedUse::Evaluation, 7);
    const std::set<std::uint64_t> within = {s.starts, s.tasks, s.worker_trips, s.worker_motion,
                                            s.planner};
    CHECK(within.size() == 5);

    // Seed 7 for training and seed 7 for evaluation share no stream.
    const Seeds t = derive_seeds(SeedUse::Training, 7);
    const Seeds v = derive_seeds(SeedUse::Validation, 7);
    const std::set<std::uint64_t> all = {s.starts, s.tasks, s.worker_trips, s.worker_motion,
                                         s.planner, t.starts, t.tasks, t.worker_trips,
                                         t.worker_motion, t.planner, v.starts, v.tasks,
                                         v.worker_trips, v.worker_motion, v.planner};
    CHECK(all.size() == 15);

    // 1,000 evaluation seeds give 1,000 different task streams.
    std::set<std::uint64_t> tasks;
    for (std::uint64_t n = 1; n <= 1000; ++n) {
        tasks.insert(derive_seeds(SeedUse::Evaluation, n).tasks);
    }
    CHECK(tasks.size() == 1000);
}

void worlds_from_seeds() {
    const Map m = Map::from_file(std::string(SIM_MAPS_DIR) + "/warehouse-33-57.map");
    const Seeds s = derive_seeds(SeedUse::Evaluation, 3);
    const World a(m, 600, s);
    const World b(m, 600, s);
    bool same = true;
    for (std::size_t i = 0; i < a.robots().size(); ++i) {
        same = same && a.robots()[i].pos == b.robots()[i].pos &&
               a.robots()[i].goal == b.robots()[i].goal;
    }
    CHECK(same);

    // Same seed number used for training: another layout of robots.
    const World c(m, 600, derive_seeds(SeedUse::Training, 3));
    bool all_equal = true;
    for (std::size_t i = 0; i < a.robots().size(); ++i) {
        all_equal = all_equal && a.robots()[i].pos == c.robots()[i].pos;
    }
    CHECK(!all_equal);
}

}  // namespace

void test_seeds() {
    pinned_values();
    streams_are_separate();
    worlds_from_seeds();
}
