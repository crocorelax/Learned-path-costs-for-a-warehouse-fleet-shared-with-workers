# World: grid, map, robots and tasks

Issue #5. Code in `sim/world/`, checks in `sim/tests/test_world.cpp`.

## What it does

The world holds the state of the warehouse floor: the map, where each robot stands, the goal of its current task, and the clock. It does not plan. At each step a planner proposes where every robot will stand after the step; the world checks the joint move against the rules below and applies it.

Workers are not part of this brick. They come with issue #7 and will share the same cells (one cell holds one robot or one worker). KPIs come with issue #13; the world only counts completed tasks.

## Map

Text file, in the style of movingai.com maps:

```
height 33
width 57
map
@@......@@@....@@@....@@@....
@@.....w@@@w..w@@@w..w@@@w..w
...
```

| Letter | Cell |
|---|---|
| `.` | free floor |
| `@` | obstacle: full shelf or wall |
| `e` | endpoint: access point of a shelf, a robot goal |
| `w` | workstation: a robot goal |

- The letters are the ones used by Online GGO, so their maps copy over unchanged.
- An optional first line `type ...` is accepted, as in movingai.com files. Windows line endings are accepted.
- Any other letter, a row of the wrong length or a missing row stops the loading with an error that gives the line number.
- Cells are numbered row by row: cell = row × width + col. Moves are 4-connected: up, down, left, right.

**First map: `sim/maps/warehouse-33-57.map`.** It is the warehouse of Online GGO Fig. 1, copied from their repository ([zanghz21/OnlineGGO](https://github.com/zanghz21/OnlineGGO), commit ff6d830, file `CMAES/maps/competition/online_map/warehouse_small_narrow.json`, MIT license, notice in `sim/maps/LICENSE-OnlineGGO.txt`). The grid rows are copied as they are. A check confirms the paper's numbers: 33 × 57 cells, 1,091 of them not obstacles. It has 532 endpoints and 44 workstations.

## Time and moves

- One step lasts 0.5 s. All robots move at the same time.
- In one step a robot waits or moves to one of its 4 neighbouring cells.
- The world refuses a joint move, changes nothing and reports which robots broke which rule, if:
  - a robot jumps more than one cell, leaves the map or enters an obstacle;
  - two robots end in the same cell (vertex conflict);
  - two robots exchange their cells (swap conflict).
- Following is allowed: a robot may enter the cell that another robot leaves in the same step. A rotation of robots around a block is allowed too. These are the collision rules of Online GGO (Definition 1: vertex and swap conflicts only).
- A refused move is a planner bug, not a situation to handle, so it is reported as an error.

## Tasks

The tasks are lifelong: a robot gets a new goal as soon as it reaches the current one.

- Goals alternate, as in Online GGO (§4.1, and `KivaSystem::update_tasks` in their code): after a workstation the robot goes to an endpoint, after anything else to a workstation.
- Each goal is drawn uniformly among all cells of that kind. Several robots may have the same goal.
- A task is completed when the robot stands on its goal at the end of a step. Its next goal is given in the same step.
- First goal: an endpoint if the robot starts on a workstation, otherwise a workstation. This is the same rule as for later goals.
- *Example:* a robot starts on free floor, gets a workstation, reaches it after 12 steps (one task done), and at once gets a random endpoint.

## Starts

The robots start on distinct passable cells, chosen uniformly at random. The Online GGO paper does not say how its starts are chosen; this is to be checked in their code before the calibration run (issue #16). For tests and replays, the start cells can also be given directly.

## Randomness

- Starts and goals use two separate seeds, so the task stream can stay the same while the starts change, and the other way round. Issue #6 will derive these seeds from one evaluation seed.
- Numbers come from `std::mt19937_64`, which the C++ standard fully specifies, through our own uniform draw (`sim/world/rng.hpp`). The standard `std::uniform_int_distribution` is not used, because MSVC and GCC give different numbers for the same seed. With our draw, a run gives the same result on every compiler. A check pins the first values for seed 42 (406, 824, 450).

## Checks

`sim/tests/test_world.cpp`:

- the small test map and the Online GGO map load with the expected sizes and cell counts; malformed files are refused;
- the random draw gives the pinned values, the same numbers for the same seed, and covers its whole range;
- 600 robots start on 600 distinct passable cells; the same seeds give the same starts, another start seed gives other starts;
- goals alternate between workstations and endpoints;
- reaching a goal counts one task and gives the next goal;
- jumps, leaving the map, entering an obstacle, vertex and swap conflicts are refused and change nothing; waiting, following and rotation are accepted.

Two deliberate bugs were planted to see the checks fail: removing the swap check, and always sending robots to workstations. Both were caught.
