#pragma once

#include <vector>

#include "world/map.hpp"

namespace sim {

// The 5 moves from a cell, in the order of Online GGO's planner code
// (WPPL, Planner::get_cost_move): +1 column, +1 row, -1 column, -1 row, wait.
// Rows grow downwards in map files, so +1 row is "down".
enum Move : int { kRight = 0, kDown = 1, kLeft = 2, kUp = 3, kWait = 4 };
constexpr int kMoves = 5;

// Cost of each move from each cell: the guidance graph of Online GGO.
// All costs equal to 1 gives plain PIBT. Costs must be positive.
class MoveCosts {
public:
    explicit MoveCosts(const Map& map, double value = 1.0);

    const Map& map() const { return *map_; }
    double get(int cell, int move) const { return costs_[static_cast<std::size_t>(cell * kMoves + move)]; }
    void set(int cell, int move, double cost);  // throws if cost is not positive

    // Cost of the move from `from` to `to`: a neighbouring cell, or `from` itself (wait).
    double between(int from, int to) const;

private:
    const Map* map_;
    std::vector<double> costs_;
};

// Shortest distance from every cell to `goal` under the move costs, by
// Dijkstra's algorithm run backwards from the goal. Wait costs are not used.
// Cells that cannot reach the goal get infinity.
std::vector<double> distances_to(const MoveCosts& costs, int goal);

// Distance tables for every goal, computed the first time they are needed
// and kept until reset(), which must be called after the costs change.
class DistanceCache {
public:
    explicit DistanceCache(const MoveCosts& costs);

    const std::vector<double>& to(int goal);
    void reset();

private:
    const MoveCosts* costs_;
    std::vector<std::vector<double>> tables_;  // one per cell, empty until computed
};

}  // namespace sim
