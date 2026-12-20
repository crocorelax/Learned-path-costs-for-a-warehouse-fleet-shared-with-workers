// Checks for move costs, distances and PIBT. See docs/design/pibt.md.

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "algorithms/costs/costs.hpp"
#include "algorithms/pibt/pibt.hpp"
#include "tests/check.hpp"
#include "world/map.hpp"
#include "world/seeds.hpp"
#include "world/world.hpp"

using namespace sim;

namespace {

// Two routes from the endpoint e to the workstation w:
//   row 0:  . . . . .      top route, 8 moves
//   row 1:  . @ @ @ .
//   row 2:  w . . . e      bottom route, 4 moves
const char* kTwoRoutes =
    "height 3\n"
    "width 5\n"
    "map\n"
    ".....\n"
    ".@@@.\n"
    "w...e\n";

void move_costs() {
    const Map m = Map::from_string(kTwoRoutes);
    MoveCosts c(m);
    const int e = m.index(2, 4);
    CHECK(c.between(e, e) == 1.0);                 // wait
    CHECK(c.between(e, m.index(2, 3)) == 1.0);     // left
    c.set(e, kLeft, 3.5);
    CHECK(c.between(e, m.index(2, 3)) == 3.5);
    CHECK(c.get(e, kLeft) == 3.5);
    CHECK_THROWS(std::invalid_argument, c.set(e, kUp, 0.0));
    CHECK_THROWS(std::invalid_argument, c.set(e, kUp, -1.0));
    CHECK_THROWS(std::invalid_argument, MoveCosts(m, 0.0));
    // The end of a row and the start of the next differ by 1 but are not neighbours.
    CHECK_THROWS(std::invalid_argument, c.between(m.index(0, 4), m.index(1, 0)));
    CHECK_THROWS(std::invalid_argument, c.between(m.index(0, 0), m.index(0, 2)));
}

void distances() {
    const Map m = Map::from_string(kTwoRoutes);
    MoveCosts c(m);
    const int w = m.index(2, 0);
    std::vector<double> d = distances_to(c, w);
    CHECK(d[static_cast<std::size_t>(w)] == 0.0);
    CHECK(d[static_cast<std::size_t>(m.index(2, 4))] == 4.0);  // bottom route
    CHECK(d[static_cast<std::size_t>(m.index(0, 4))] == 6.0);  // down, then along the bottom
    CHECK(std::isinf(d[static_cast<std::size_t>(m.index(1, 2))]));  // obstacle: never reached

    // Make every leftward move on the bottom row cost 10: the top route wins.
    for (int col = 1; col <= 4; ++col) c.set(m.index(2, col), kLeft, 10.0);
    d = distances_to(c, w);
    CHECK(d[static_cast<std::size_t>(m.index(2, 4))] == 8.0);

    // The cache gives the same tables and recomputes after reset().
    DistanceCache cache(c);
    CHECK(cache.to(w) == d);
    c.set(m.index(0, 0), kDown, 5.0);
    CHECK(cache.to(w) == d);  // still the old table
    cache.reset();
    CHECK(cache.to(w)[static_cast<std::size_t>(m.index(2, 4))] == 12.0);
}

// Runs one robot until it completes its first task; returns the steps taken.
long steps_to_first_task(World& w, Pibt& p, const MoveCosts& c, DistanceCache& cache) {
    long steps = 0;
    while (w.tasks_completed() == 0 && steps < 100) {
        w.step(p.plan(w, c, cache));
        ++steps;
    }
    return steps;
}

void single_robot() {
    const Map m = Map::from_string(kTwoRoutes);
    const int e = m.index(2, 4);
    {
        // Plain costs: the robot takes the 4-move bottom route.
        MoveCosts c(m);
        DistanceCache cache(c);
        World w(m, std::vector<int>{e}, 1);
        CHECK(w.robots()[0].goal == m.index(2, 0));
        Pibt p(m, 1);
        CHECK(p.plan(w, c, cache)[0] == m.index(2, 3));
        World w2(m, std::vector<int>{e}, 1);
        Pibt p2(m, 1);
        CHECK(steps_to_first_task(w2, p2, c, cache) == 4);
    }
    {
        // Costly bottom row: PIBT follows the costs and goes up.
        MoveCosts c(m);
        for (int col = 1; col <= 4; ++col) c.set(m.index(2, col), kLeft, 10.0);
        DistanceCache cache(c);
        World w(m, std::vector<int>{e}, 1);
        Pibt p(m, 1);
        CHECK(p.plan(w, c, cache)[0] == m.index(1, 4));
        World w2(m, std::vector<int>{e}, 1);
        Pibt p2(m, 1);
        CHECK(steps_to_first_task(w2, p2, c, cache) == 8);
    }
    {
        // Only the first move is costly (10). From (2,3) the bottom route
        // is still short (3), so the distances alone would say "left";
        // PIBT adds the cost of the move itself (3 + 10 against 7 + 1) and goes up.
        MoveCosts c(m);
        c.set(e, kLeft, 10.0);
        DistanceCache cache(c);
        World w(m, std::vector<int>{e}, 1);
        Pibt p(m, 1);
        CHECK(p.plan(w, c, cache)[0] == m.index(1, 4));
    }
}

// Runs PIBT for `steps` steps; World::step throws if a move breaks a rule.
long run(const Map& m, int robots, std::uint64_t seed, int steps, bool swap, bool random_ties = false) {
    const Seeds s = derive_seeds(SeedUse::Evaluation, seed);
    World w(m, robots, s);
    MoveCosts c(m);
    DistanceCache cache(c);
    Pibt p(m, s.planner, Pibt::Options{swap, random_ties});
    for (int t = 0; t < steps; ++t) {
        w.step(p.plan(w, c, cache));
    }
    return w.tasks_completed();
}

void warehouse_runs() {
    const Map m = Map::from_file(std::string(SIM_MAPS_DIR) + "/warehouse-33-57.map");
    // 600 robots, as in Online GGO Fig. 1: every planned step is legal
    // (otherwise World::step throws), and tasks get done.
    long done = -1;
    bool legal = true;
    try {
        done = run(m, 600, 1, 300, true);
        run(m, 600, 1, 300, false);
        run(m, 600, 1, 300, true, true);
        run(m, 50, 2, 300, true);
    } catch (const std::exception& e) {
        legal = false;
        std::cerr << "illegal step: " << e.what() << "\n";
    }
    CHECK(legal);
    CHECK(done > 0);
    // Same seed, same run, also with random ties.
    CHECK(run(m, 600, 1, 300, true) == done);
    CHECK(run(m, 600, 1, 300, true, true) == run(m, 600, 1, 300, true, true));
}

}  // namespace

void test_pibt() {
    move_costs();
    distances();
    single_robot();
    warehouse_runs();
}
