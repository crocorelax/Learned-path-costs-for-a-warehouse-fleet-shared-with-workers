// Checks for the world brick: map loading, random numbers, robot starts,
// task generation and the move rules. See docs/design/world.md.

#include <algorithm>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "tests/check.hpp"
#include "world/map.hpp"
#include "world/rng.hpp"
#include "world/world.hpp"

using namespace sim;

namespace {

// 3 x 4 test map:
//   row 0:  w . . e
//   row 1:  . @ . .
//   row 2:  e . . w
const char* kSmall =
    "height 3\n"
    "width 4\n"
    "map\n"
    "w..e\n"
    ".@..\n"
    "e..w\n";

void map_loading() {
    const Map m = Map::from_string(kSmall);
    CHECK(m.height() == 3);
    CHECK(m.width() == 4);
    CHECK(m.passable_cells().size() == 11);
    CHECK(m.endpoints().size() == 2);
    CHECK(m.workstations().size() == 2);
    CHECK(m.at(m.index(1, 1)) == Cell::Obstacle);
    CHECK(m.at(m.index(0, 0)) == Cell::Workstation);
    CHECK(m.adjacent(m.index(0, 0), m.index(0, 1)));
    CHECK(!m.adjacent(m.index(0, 0), m.index(1, 1)));  // diagonal
    // (0,1) has neighbours (0,0) and (0,2); (1,1) below it is an obstacle.
    CHECK(m.neighbours(m.index(0, 1)).size() == 2);

    // Windows line endings and a movingai.com "type" line are accepted.
    const Map w = Map::from_string("type octile\r\nheight 1\r\nwidth 2\r\nmap\r\nwe\r\n");
    CHECK(w.width() == 2);

    // Malformed files are refused with an error.
    CHECK_THROWS(std::runtime_error, Map::from_string("height 2\nwidth 2\nmap\n..\n.\n"));
    CHECK_THROWS(std::runtime_error, Map::from_string("height 1\nwidth 2\nmap\n.x\n"));
    CHECK_THROWS(std::runtime_error, Map::from_string("height 2\nwidth 2\nmap\n..\n"));
    CHECK_THROWS(std::runtime_error, Map::from_string("width 2\nheight 1\nmap\n..\n"));
    CHECK_THROWS(std::runtime_error, Map::from_file("no/such/file.map"));
}

void online_ggo_map() {
    // The paper (Fig. 1) gives 33 x 57 with 1,091 non-obstacle cells.
    const Map m = Map::from_file(std::string(SIM_MAPS_DIR) + "/warehouse-33-57.map");
    CHECK(m.height() == 33);
    CHECK(m.width() == 57);
    CHECK(m.passable_cells().size() == 1091);
    CHECK(m.endpoints().size() == 532);
    CHECK(m.workstations().size() == 44);
}

void random_numbers() {
    // Exact values, computed once with GCC on Linux. If another compiler
    // gives other numbers, runs would not be reproducible across machines.
    {
        Rng r(42);
        CHECK(r.below(1000) == 406);
        CHECK(r.below(1000) == 824);
        CHECK(r.below(1000) == 450);
    }
    // Same seed, same numbers.
    Rng a(42), b(42);
    for (int i = 0; i < 100; ++i) {
        CHECK(a.below(1000) == b.below(1000));
    }
    // Every value of a small range comes out.
    Rng c(7);
    std::set<std::uint64_t> seen;
    for (int i = 0; i < 1000; ++i) {
        const std::uint64_t x = c.below(5);
        CHECK(x < 5);
        seen.insert(x);
    }
    CHECK(seen.size() == 5);
    CHECK_THROWS(std::invalid_argument, Rng(1).below(0));
}

void starts_and_first_goals() {
    const Map m = Map::from_file(std::string(SIM_MAPS_DIR) + "/warehouse-33-57.map");
    const World w(m, 600, 1, 2);
    std::set<int> cells;
    for (const Robot& r : w.robots()) {
        CHECK(m.passable(r.pos));
        cells.insert(r.pos);
        // First goal: an endpoint if the robot starts on a workstation, else a workstation.
        const Cell expected = m.at(r.pos) == Cell::Workstation ? Cell::Endpoint : Cell::Workstation;
        CHECK(m.at(r.goal) == expected);
    }
    CHECK(cells.size() == 600);  // all distinct

    // Same seeds give the same starts; another start seed gives other starts.
    const World same(m, 600, 1, 2);
    const World other(m, 600, 3, 2);
    bool all_same = true, all_equal_other = true;
    for (std::size_t i = 0; i < w.robots().size(); ++i) {
        all_same = all_same && same.robots()[i].pos == w.robots()[i].pos &&
                   same.robots()[i].goal == w.robots()[i].goal;
        all_equal_other = all_equal_other && other.robots()[i].pos == w.robots()[i].pos;
    }
    CHECK(all_same);
    CHECK(!all_equal_other);

    CHECK_THROWS(std::invalid_argument, World(m, 1092, 1, 2));  // more robots than cells
}

void task_alternation() {
    const Map m = Map::from_string(kSmall);
    TaskGenerator tasks(m, 5);
    int goal = m.index(0, 0);  // start from a workstation
    for (int i = 0; i < 200; ++i) {
        const int next = tasks.next_goal(goal);
        if (m.at(goal) == Cell::Workstation) {
            CHECK(m.at(next) == Cell::Endpoint);
        } else {
            CHECK(m.at(next) == Cell::Workstation);
        }
        goal = next;
    }
    CHECK_THROWS(std::invalid_argument,
                 TaskGenerator(Map::from_string("height 1\nwidth 2\nmap\n.w\n"), 1));
}

void move_rules() {
    // 1 x 3 corridor:  w . e   (columns 0, 1, 2)
    const Map line = Map::from_string("height 1\nwidth 3\nmap\nw.e\n");
    {
        // A robot on the floor cell gets a workstation first: column 0.
        World w(line, std::vector<int>{1}, 9);
        CHECK(w.robots()[0].goal == 0);
        w.step({0});  // reaches the workstation
        CHECK(w.step_count() == 1);
        CHECK(w.seconds() == 0.5);
        CHECK(w.tasks_completed() == 1);
        CHECK(w.robots()[0].tasks_done == 1);
        CHECK(w.robots()[0].goal == 2);  // then the only endpoint

        // Illegal moves are refused and change nothing.
        CHECK_THROWS(std::invalid_argument, w.step({2}));     // jump of 2 cells
        CHECK_THROWS(std::invalid_argument, w.step({-1}));    // outside the map
        CHECK_THROWS(std::invalid_argument, w.step({0, 1}));  // wrong number of moves
        CHECK(w.robots()[0].pos == 0);
        CHECK(w.step_count() == 1);

        w.step({0});  // waiting is a move
        w.step({1});
        w.step({2});  // reaches the endpoint
        CHECK(w.tasks_completed() == 2);
        CHECK(w.robots()[0].goal == 0);
    }
    {
        // Obstacle:   w @ e
        //             . . .
        const Map m = Map::from_string("height 2\nwidth 3\nmap\nw@e\n...\n");
        World w(m, std::vector<int>{m.index(1, 1)}, 1);
        CHECK_THROWS(std::invalid_argument, w.step({m.index(0, 1)}));
    }
    {
        // Two robots on columns 0 and 1.
        World w(line, std::vector<int>{0, 1}, 1);
        CHECK_THROWS(std::invalid_argument, w.step({1, 0}));  // swap
        CHECK_THROWS(std::invalid_argument, w.step({1, 1}));  // both end in column 1
        w.step({1, 2});                                       // following: allowed
        CHECK(w.robots()[0].pos == 1);
        CHECK(w.robots()[1].pos == 2);
    }
    {
        // Rotation of 4 robots around a 2 x 2 block: no two robots share a
        // cell or swap, so it is allowed (the same rules as Online GGO).
        //   w e
        //   . .
        const Map m = Map::from_string("height 2\nwidth 2\nmap\nwe\n..\n");
        const int tl = m.index(0, 0), tr = m.index(0, 1), br = m.index(1, 1), bl = m.index(1, 0);
        World w(m, std::vector<int>{tl, tr, br, bl}, 1);
        w.step({tr, br, bl, tl});
        CHECK(w.step_count() == 1);
    }
    // Bad starts are refused.
    CHECK_THROWS(std::invalid_argument, World(line, std::vector<int>{1, 1}, 1));  // same cell
    const Map m = Map::from_string("height 1\nwidth 3\nmap\nw@e\n");
    CHECK_THROWS(std::invalid_argument, World(m, std::vector<int>{1}, 1));        // obstacle
}

}  // namespace

void test_world() {
    map_loading();
    online_ggo_map();
    random_numbers();
    starts_and_first_goals();
    task_alternation();
    move_rules();
}
