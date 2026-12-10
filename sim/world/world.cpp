#include "world/world.hpp"

#include <stdexcept>
#include <string>

namespace sim {

TaskGenerator::TaskGenerator(const Map& map, std::uint64_t seed) : map_(&map), rng_(seed) {
    if (map.endpoints().empty() || map.workstations().empty()) {
        throw std::invalid_argument("TaskGenerator: the map needs endpoints (e) and workstations (w)");
    }
}

int TaskGenerator::next_goal(int previous) {
    const std::vector<int>& pool =
        map_->at(previous) == Cell::Workstation ? map_->endpoints() : map_->workstations();
    return pool[static_cast<std::size_t>(rng_.below(pool.size()))];
}

std::vector<int> World::random_starts(const Map& map, int n, std::uint64_t seed) {
    std::vector<int> cells = map.passable_cells();
    if (n < 0 || n > static_cast<int>(cells.size())) {
        throw std::invalid_argument("World: " + std::to_string(n) + " robots for " +
                                    std::to_string(cells.size()) + " passable cells");
    }
    // Partial Fisher-Yates shuffle: the first n cells are a uniform random
    // choice of distinct cells.
    Rng rng(seed);
    for (std::size_t i = 0; i < static_cast<std::size_t>(n); ++i) {
        const std::size_t j = i + static_cast<std::size_t>(rng.below(cells.size() - i));
        std::swap(cells[i], cells[j]);
    }
    cells.resize(static_cast<std::size_t>(n));
    return cells;
}

World::World(const Map& map, int num_robots, std::uint64_t start_seed, std::uint64_t task_seed)
    : World(map, random_starts(map, num_robots, start_seed), task_seed) {}

World::World(const Map& map, const std::vector<int>& starts, std::uint64_t task_seed)
    : map_(&map),
      tasks_(map, task_seed),
      robot_at_now_(static_cast<std::size_t>(map.size()), -1),
      robot_at_next_(static_cast<std::size_t>(map.size()), -1) {
    robots_.resize(starts.size());
    for (std::size_t i = 0; i < starts.size(); ++i) {
        const int cell = starts[i];
        if (!map.inside(cell) || !map.passable(cell)) {
            throw std::invalid_argument("World: robot " + std::to_string(i) +
                                        " starts outside the floor");
        }
        int& owner = robot_at_now_[static_cast<std::size_t>(cell)];
        if (owner != -1) {
            throw std::invalid_argument("World: robots " + std::to_string(owner) + " and " +
                                        std::to_string(i) + " start in " + map.describe(cell));
        }
        owner = static_cast<int>(i);
        robots_[i].pos = cell;
        robots_[i].goal = tasks_.next_goal(cell);
    }
    for (const int cell : starts) {
        robot_at_now_[static_cast<std::size_t>(cell)] = -1;
    }
}

void World::check_move(const std::vector<int>& next) {
    const Map& m = *map_;
    if (next.size() != robots_.size()) {
        throw std::invalid_argument("World::step: " + std::to_string(next.size()) + " moves for " +
                                    std::to_string(robots_.size()) + " robots");
    }
    auto robot_name = [](std::size_t i) { return "robot " + std::to_string(i); };

    std::string error;
    for (std::size_t i = 0; i < robots_.size() && error.empty(); ++i) {
        const int from = robots_[i].pos;
        const int to = next[i];
        if (!m.inside(to)) {
            error = robot_name(i) + " moves outside the map";
        } else if (!m.passable(to)) {
            error = robot_name(i) + " moves into an obstacle at " + m.describe(to);
        } else if (to != from && !m.adjacent(from, to)) {
            error = robot_name(i) + " jumps from " + m.describe(from) + " to " + m.describe(to);
        }
    }
    // Vertex conflict: two robots in the same cell after the step.
    for (std::size_t i = 0; i < robots_.size() && error.empty(); ++i) {
        robot_at_now_[static_cast<std::size_t>(robots_[i].pos)] = static_cast<int>(i);
        int& owner = robot_at_next_[static_cast<std::size_t>(next[i])];
        if (owner != -1) {
            error = robot_name(static_cast<std::size_t>(owner)) + " and " + robot_name(i) +
                    " both end in " + m.describe(next[i]);
        }
        owner = static_cast<int>(i);
    }
    // Swap conflict: two robots exchange cells through the same edge.
    for (std::size_t i = 0; i < robots_.size() && error.empty(); ++i) {
        const int from = robots_[i].pos;
        const int to = next[i];
        if (to == from) continue;
        const int j = robot_at_now_[static_cast<std::size_t>(to)];
        if (j != -1 && next[static_cast<std::size_t>(j)] == from) {
            error = robot_name(i) + " and " + robot_name(static_cast<std::size_t>(j)) + " swap " +
                    m.describe(from) + " and " + m.describe(to);
        }
    }
    // Reset the scratch buffers before reporting anything.
    for (std::size_t i = 0; i < robots_.size(); ++i) {
        robot_at_now_[static_cast<std::size_t>(robots_[i].pos)] = -1;
        if (m.inside(next[i])) robot_at_next_[static_cast<std::size_t>(next[i])] = -1;
    }
    if (!error.empty()) {
        throw std::invalid_argument("World::step at step " + std::to_string(step_count_) + ": " + error);
    }
}

void World::step(const std::vector<int>& next) {
    check_move(next);
    ++step_count_;
    for (std::size_t i = 0; i < robots_.size(); ++i) {
        Robot& r = robots_[i];
        r.pos = next[i];
        if (r.pos == r.goal) {
            ++r.tasks_done;
            ++tasks_completed_;
            r.goal = tasks_.next_goal(r.pos);
        }
    }
}

}  // namespace sim
