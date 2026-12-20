#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "algorithms/costs/costs.hpp"
#include "world/map.hpp"
#include "world/rng.hpp"
#include "world/world.hpp"

namespace sim {

// PIBT, Priority Inheritance with Backtracking (Okumura et al. 2022), one
// step at a time, as Online GGO runs it: the PIBT of LaCAM2 in the WPPL code
// (Planner::funcPIBT), with its priority order and its swap technique.
// See docs/design/pibt.md.
class Pibt {
public:
    struct Options {
        bool swap = true;  // swap technique of LaCAM2
        // Two moves with the same cost: false keeps the fixed order left,
        // right, down, up, wait, as WPPL does (calibrated on Online GGO);
        // true breaks the tie with a draw from the planner stream, as in
        // the original PIBT.
        bool random_ties = false;
    };

    // `seed` is the planner stream of the run (Seeds::planner).
    Pibt(const Map& map, std::uint64_t seed);
    Pibt(const Map& map, std::uint64_t seed, Options options);

    // Next cell of every robot for one step, ranking each robot's moves by
    // move cost plus distance to its goal under `costs`. `distances` must
    // be a cache built on the same costs.
    std::vector<int> plan(const World& world, const MoveCosts& costs, DistanceCache& distances);

private:
    bool push(int i);
    int swap_partner(int i, int first_choice) const;
    bool swap_required(int pusher, int puller, int v_pusher, int v_puller) const;
    bool swap_possible(int v_pusher_origin, int v_puller_origin) const;
    double h(int robot, int cell) const;

    const Map* map_;
    Options options_;
    Rng rng_;

    // Neighbours of each cell in LaCAM2's order: left, right, down, up.
    std::vector<std::array<int, 4>> neighbours_;
    std::vector<int> neighbour_count_;

    // Per robot, kept between steps: priority order inputs.
    std::vector<int> last_goal_;
    std::vector<long> elapsed_;               // steps since the current goal was given
    std::vector<std::uint64_t> tie_breaker_;  // drawn when a goal is given

    // Per step.
    const World* world_ = nullptr;
    const MoveCosts* costs_ = nullptr;
    std::vector<const std::vector<double>*> goal_dist_;  // distance table of each robot's goal
    std::vector<int> next_;           // chosen cell, -1 if not decided yet
    std::vector<int> occupied_now_;   // robot standing on each cell, -1 if none
    std::vector<int> occupied_next_;  // robot that will stand on each cell, -1 if none
};

}  // namespace sim
