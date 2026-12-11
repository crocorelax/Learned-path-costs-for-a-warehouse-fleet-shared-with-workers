#pragma once

#include <cstdint>
#include <vector>

#include "world/map.hpp"
#include "world/rng.hpp"
#include "world/seeds.hpp"

namespace sim {

// Duration of one simulation step.
constexpr double kStepSeconds = 0.5;

struct Robot {
    int pos = -1;   // cell where the robot stands
    int goal = -1;  // cell of its current task
    long tasks_done = 0;
};

// Gives each robot its next goal. As in Online GGO, goals alternate:
// after a workstation the robot goes to an endpoint, otherwise to a
// workstation. Each is drawn uniformly from all cells of that kind.
class TaskGenerator {
public:
    TaskGenerator(const Map& map, std::uint64_t seed);

    // Next goal for a robot that has just reached (or starts on) `previous`.
    int next_goal(int previous);

private:
    const Map* map_;
    Rng rng_;
};

// State of the warehouse floor: robots, their tasks and the clock.
// The world does not plan. A planner proposes where each robot stands
// after the step, and the world checks the joint move and applies it.
class World {
public:
    // Robots start on distinct passable cells drawn with `start_seed`.
    // Goals are drawn with `task_seed`, so the two can be varied separately.
    World(const Map& map, int num_robots, std::uint64_t start_seed, std::uint64_t task_seed);

    // Same, with the start and task seeds of one run (see seeds.hpp).
    World(const Map& map, int num_robots, const Seeds& seeds)
        : World(map, num_robots, seeds.starts, seeds.tasks) {}

    // Robots start on the given cells (for tests and replays). The cells
    // must be passable and distinct.
    World(const Map& map, const std::vector<int>& starts, std::uint64_t task_seed);

    // A uniform random choice of `n` distinct passable cells.
    static std::vector<int> random_starts(const Map& map, int n, std::uint64_t seed);

    const Map& map() const { return *map_; }
    const std::vector<Robot>& robots() const { return robots_; }
    long step_count() const { return step_count_; }
    long tasks_completed() const { return tasks_completed_; }
    double seconds() const { return static_cast<double>(step_count_) * kStepSeconds; }

    // Advances the clock by one step. next[i] is the cell of robot i after
    // the step: its current cell (wait) or one of the 4 cells next to it.
    // Throws std::invalid_argument, and changes nothing, if a robot jumps,
    // enters an obstacle, two robots end in the same cell, or two robots
    // swap cells. Following (A moves into the cell B is leaving) is allowed.
    // A robot standing on its goal after the step completes its task and
    // gets its next goal at once.
    void step(const std::vector<int>& next);

private:
    void check_move(const std::vector<int>& next);

    const Map* map_;
    TaskGenerator tasks_;
    std::vector<Robot> robots_;
    long step_count_ = 0;
    long tasks_completed_ = 0;

    // Scratch buffers for check_move, one entry per cell, -1 when empty.
    std::vector<int> robot_at_now_;
    std::vector<int> robot_at_next_;
};

}  // namespace sim
