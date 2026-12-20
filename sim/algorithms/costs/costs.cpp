#include "algorithms/costs/costs.hpp"

#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>

namespace sim {

MoveCosts::MoveCosts(const Map& map, double value)
    : map_(&map), costs_(static_cast<std::size_t>(map.size() * kMoves), value) {
    if (!(value > 0.0)) {
        throw std::invalid_argument("MoveCosts: costs must be positive");
    }
}

void MoveCosts::set(int cell, int move, double cost) {
    if (!(cost > 0.0)) {
        throw std::invalid_argument("MoveCosts::set: cost must be positive, got " + std::to_string(cost));
    }
    costs_[static_cast<std::size_t>(cell * kMoves + move)] = cost;
}

double MoveCosts::between(int from, int to) const {
    const int w = map_->width();
    const int d = to - from;
    if (d == 0) return get(from, kWait);
    if (d == 1 && map_->row(to) == map_->row(from)) return get(from, kRight);
    if (d == w) return get(from, kDown);
    if (d == -1 && map_->row(to) == map_->row(from)) return get(from, kLeft);
    if (d == -w) return get(from, kUp);
    throw std::invalid_argument("MoveCosts::between: " + map_->describe(from) + " and " +
                                map_->describe(to) + " are not neighbours");
}

std::vector<double> distances_to(const MoveCosts& costs, int goal) {
    const Map& m = costs.map();
    constexpr double inf = std::numeric_limits<double>::infinity();
    std::vector<double> dist(static_cast<std::size_t>(m.size()), inf);
    if (!m.inside(goal) || !m.passable(goal)) {
        throw std::invalid_argument("distances_to: goal is not a floor cell");
    }
    using Item = std::pair<double, int>;  // (distance, cell)
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
    dist[static_cast<std::size_t>(goal)] = 0.0;
    open.push({0.0, goal});
    while (!open.empty()) {
        const auto [d, u] = open.top();
        open.pop();
        if (d > dist[static_cast<std::size_t>(u)]) continue;  // outdated entry
        // Every v next to u can step into u; the step costs what moving
        // from v towards u costs.
        for (const int v : m.neighbours(u)) {
            const double nd = d + costs.between(v, u);
            if (nd < dist[static_cast<std::size_t>(v)]) {
                dist[static_cast<std::size_t>(v)] = nd;
                open.push({nd, v});
            }
        }
    }
    return dist;
}

DistanceCache::DistanceCache(const MoveCosts& costs)
    : costs_(&costs), tables_(static_cast<std::size_t>(costs.map().size())) {}

const std::vector<double>& DistanceCache::to(int goal) {
    std::vector<double>& t = tables_[static_cast<std::size_t>(goal)];
    if (t.empty()) {
        t = distances_to(*costs_, goal);
    }
    return t;
}

void DistanceCache::reset() {
    for (std::vector<double>& t : tables_) {
        t.clear();
    }
}

}  // namespace sim
