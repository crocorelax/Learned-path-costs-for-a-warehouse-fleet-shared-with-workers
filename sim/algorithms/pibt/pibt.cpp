#include "algorithms/pibt/pibt.hpp"

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>

namespace sim {

namespace {
constexpr std::uint64_t kAnyBits = std::numeric_limits<std::uint64_t>::max();
}

Pibt::Pibt(const Map& map, std::uint64_t seed) : Pibt(map, seed, Options{}) {}

Pibt::Pibt(const Map& map, std::uint64_t seed, Options options)
    : map_(&map),
      options_(options),
      rng_(seed),
      neighbours_(static_cast<std::size_t>(map.size())),
      neighbour_count_(static_cast<std::size_t>(map.size()), 0),
      occupied_now_(static_cast<std::size_t>(map.size()), -1),
      occupied_next_(static_cast<std::size_t>(map.size()), -1) {
    const int w = map.width();
    for (int cell = 0; cell < map.size(); ++cell) {
        if (!map.passable(cell)) continue;
        const int r = map.row(cell);
        const int c = map.col(cell);
        auto& list = neighbours_[static_cast<std::size_t>(cell)];
        int& n = neighbour_count_[static_cast<std::size_t>(cell)];
        auto add = [&](bool inside, int other) {
            if (inside && map.passable(other)) list[static_cast<std::size_t>(n++)] = other;
        };
        add(c > 0, cell - 1);                  // left
        add(c < w - 1, cell + 1);              // right
        add(r < map.height() - 1, cell + w);   // down
        add(r > 0, cell - w);                  // up
    }
}

double Pibt::h(int robot, int cell) const {
    return (*goal_dist_[static_cast<std::size_t>(robot)])[static_cast<std::size_t>(cell)];
}

std::vector<int> Pibt::plan(const World& world, const MoveCosts& costs, DistanceCache& distances) {
    world_ = &world;
    costs_ = &costs;
    const std::vector<Robot>& robots = world.robots();
    const std::size_t n = robots.size();

    // Priority inputs, updated as in WPPL (LaCAM2Solver): a new goal resets
    // the waiting time and draws a new tie-breaker.
    if (last_goal_.size() != n) {
        last_goal_.assign(n, -1);
        elapsed_.assign(n, 0);
        tie_breaker_.assign(n, 0);
    }
    goal_dist_.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        if (robots[i].goal != last_goal_[i]) {
            last_goal_[i] = robots[i].goal;
            elapsed_[i] = 0;
            tie_breaker_[i] = rng_.below(kAnyBits);
        } else {
            ++elapsed_[i];
        }
        goal_dist_[i] = &distances.to(robots[i].goal);
    }

    // Order "early_time": longest wait first, then closest to its goal,
    // then the larger tie-breaker.
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const auto ua = static_cast<std::size_t>(a);
        const auto ub = static_cast<std::size_t>(b);
        if (elapsed_[ua] != elapsed_[ub]) return elapsed_[ua] > elapsed_[ub];
        const double ha = h(a, robots[ua].pos);
        const double hb = h(b, robots[ub].pos);
        if (ha != hb) return ha < hb;
        return tie_breaker_[ua] > tie_breaker_[ub];
    });

    next_.assign(n, -1);
    for (std::size_t i = 0; i < n; ++i) {
        occupied_now_[static_cast<std::size_t>(robots[i].pos)] = static_cast<int>(i);
    }
    for (const int i : order) {
        if (next_[static_cast<std::size_t>(i)] == -1) {
            push(i);
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        occupied_now_[static_cast<std::size_t>(robots[i].pos)] = -1;
        occupied_next_[static_cast<std::size_t>(next_[i])] = -1;
    }
    return next_;
}

// Planner::funcPIBT of LaCAM2 without rotations.
bool Pibt::push(int i) {
    const auto ui = static_cast<std::size_t>(i);
    const int now = world_->robots()[ui].pos;
    const int k_count = neighbour_count_[static_cast<std::size_t>(now)];

    // Candidates: the neighbours (left, right, down, up) and the current
    // cell, ranked by distance to the goal from there plus the cost of the
    // move. On a tie, WPPL keeps this order: its std::sort of 5 items is an
    // insertion sort, which is stable. Here the stability is explicit, so
    // the result does not depend on the compiler. With random_ties, a draw
    // from the planner stream breaks the tie instead.
    struct Candidate {
        int cell;
        double key;
        std::uint64_t tie;
    };
    std::array<Candidate, 5> cand{};
    int k = 0;
    for (; k < k_count; ++k) {
        const int u = neighbours_[static_cast<std::size_t>(now)][static_cast<std::size_t>(k)];
        cand[static_cast<std::size_t>(k)] = {u, h(i, u) + costs_->between(now, u), 0};
    }
    cand[static_cast<std::size_t>(k)] = {now, h(i, now) + costs_->between(now, now), 0};
    const int total = k_count + 1;
    if (options_.random_ties) {
        for (int c = 0; c < total; ++c) cand[static_cast<std::size_t>(c)].tie = rng_.below(kAnyBits);
    }
    std::stable_sort(cand.begin(), cand.begin() + total, [](const Candidate& a, const Candidate& b) {
        if (a.key != b.key) return a.key < b.key;
        return a.tie < b.tie;
    });

    int swap_robot = -1;
    if (options_.swap) {
        swap_robot = swap_partner(i, cand[0].cell);
        if (swap_robot != -1) {
            std::reverse(cand.begin(), cand.begin() + total);
        }
    }

    for (int c = 0; c < total; ++c) {
        const int u = cand[static_cast<std::size_t>(c)].cell;
        const auto uu = static_cast<std::size_t>(u);
        if (occupied_next_[uu] != -1) continue;                  // vertex conflict
        const int ak = occupied_now_[uu];
        if (ak != -1 && next_[static_cast<std::size_t>(ak)] == now) continue;  // swap conflict

        occupied_next_[uu] = i;
        next_[ui] = u;

        // Priority inheritance: the robot on u must move away first.
        if (ak != -1 && ak != i && next_[static_cast<std::size_t>(ak)] == -1 && !push(ak)) continue;

        if (options_.swap && c == 0 && swap_robot != -1 &&
            next_[static_cast<std::size_t>(swap_robot)] == -1 &&
            occupied_next_[static_cast<std::size_t>(now)] == -1) {
            next_[static_cast<std::size_t>(swap_robot)] = now;
            occupied_next_[static_cast<std::size_t>(now)] = swap_robot;
        }
        return true;
    }

    occupied_next_[static_cast<std::size_t>(now)] = i;
    next_[ui] = now;
    return false;
}

// Planner::swap_possible_and_required of LaCAM2.
int Pibt::swap_partner(int i, int first_choice) const {
    const int now = world_->robots()[static_cast<std::size_t>(i)].pos;
    if (first_choice == now) return -1;
    const int aj = occupied_now_[static_cast<std::size_t>(first_choice)];
    if (aj != -1 && next_[static_cast<std::size_t>(aj)] == -1 &&
        swap_required(i, aj, now, world_->robots()[static_cast<std::size_t>(aj)].pos) &&
        swap_possible(world_->robots()[static_cast<std::size_t>(aj)].pos, now)) {
        return aj;
    }
    const auto un = static_cast<std::size_t>(now);
    for (int k = 0; k < neighbour_count_[un]; ++k) {
        const int u = neighbours_[un][static_cast<std::size_t>(k)];
        const int ak = occupied_now_[static_cast<std::size_t>(u)];
        if (ak == -1 || first_choice == world_->robots()[static_cast<std::size_t>(ak)].pos) continue;
        if (swap_required(ak, i, now, first_choice) && swap_possible(first_choice, now)) {
            return ak;
        }
    }
    return -1;
}

// Planner::is_swap_required of LaCAM2, as in WPPL (with "n >= 1").
bool Pibt::swap_required(int pusher, int puller, int v_pusher, int v_puller) const {
    int tmp = -1;
    while (h(pusher, v_puller) < h(pusher, v_pusher)) {
        const auto up = static_cast<std::size_t>(v_puller);
        int n = neighbour_count_[up];
        for (int k = 0; k < neighbour_count_[up]; ++k) {
            const int u = neighbours_[up][static_cast<std::size_t>(k)];
            if (u == v_pusher) {
                --n;
            } else {
                tmp = u;
            }
        }
        if (n >= 1) return false;
        if (n <= 0) break;
        v_pusher = v_puller;
        v_puller = tmp;
    }
    return h(puller, v_pusher) < h(puller, v_puller) && h(pusher, v_puller) < h(pusher, v_pusher);
}

// Planner::is_swap_possible of LaCAM2.
bool Pibt::swap_possible(int v_pusher_origin, int v_puller_origin) const {
    int v_pusher = v_pusher_origin;
    int v_puller = v_puller_origin;
    int tmp = -1;
    while (v_puller != v_pusher_origin) {
        const auto up = static_cast<std::size_t>(v_puller);
        int n = neighbour_count_[up];
        for (int k = 0; k < neighbour_count_[up]; ++k) {
            const int u = neighbours_[up][static_cast<std::size_t>(k)];
            if (u == v_pusher) {
                --n;
            } else {
                tmp = u;
            }
        }
        if (n >= 2) return true;
        if (n <= 0) return false;
        v_pusher = v_puller;
        v_puller = tmp;
    }
    return false;
}

}  // namespace sim
