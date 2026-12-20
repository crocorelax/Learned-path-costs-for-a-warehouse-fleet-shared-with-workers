# PIBT with move costs

Issue #9. Code in `sim/algorithms/costs/` and `sim/algorithms/pibt/`, checks in `sim/tests/test_pibt.cpp`.

## What it does

At each step, PIBT (Priority Inheritance with Backtracking, Okumura et al. 2022) chooses where every robot will stand after the step. Each robot ranks its moves by the cost of the move plus its distance to its goal from the cell it would reach, and takes the best move that is still free. When the best cell is occupied by a robot that has not moved yet, that robot is pushed first (priority inheritance); if it cannot move away, the pusher tries its next move (backtracking).

The move costs are the guidance graph of Online GGO: 5 costs per cell, one per move. All costs equal to 1 gives plain PIBT. The methods differ only in how they set these costs: a fixed penalty near workers (M1), flow costs (M2), or a network (M3, M4).

*Example:* a robot two cells left of its goal, with all costs 1, ranks "right" first (1 + 1 = 2), then "wait" (1 + 2 = 3). If the cell to its right costs 10 to enter, "right" scores 11 and the robot goes around instead.

## Source: Online GGO's own code

To reproduce Online GGO, this is a port of the PIBT their warehouse runs use, not a textbook version. Their simulator calls the LaCAM2 planner of the WPPL code ([zanghz21/OnlineGGO](https://github.com/zanghz21/OnlineGGO), commit ff6d830, `CMAES/WPPL/src/LaCAM2/planner.cpp`) with these settings (`CMAES/WPPL/configs/pibt_default_no_rot.json`, built with `NO_ROT`):

- planning window 1: one PIBT call per step;
- no rotations: 4 moves and wait;
- swap technique on;
- priority order "early_time".

## Move costs and distances

- **Costs** (`MoveCosts`): 5 per cell, in WPPL's order: +1 column, +1 row, −1 column, −1 row, wait. Every cost must be positive.
- **Distances** (`distances_to`): shortest distance from every cell to a goal under the costs, by Dijkstra's algorithm run backwards from the goal. A move from v into u costs what moving from v in that direction costs. Wait costs are not part of distances.
- **Cache** (`DistanceCache`): one table per goal, computed the first time a robot has that goal and kept until the costs change. Online methods change the costs every few seconds and then reset the cache.

## Priority order

At each step, robots are handled in this order, as in WPPL (`order_strategy` 1):
1. the robot that has waited longest since it got its current goal;
2. then the robot closest to its goal;
3. then a random tie-breaker, drawn from the planner stream when the robot gets a new goal.

## Ranking the moves

Each robot ranks its 5 candidates (left, right, down, up, wait) by distance to its goal from the candidate cell plus the cost of the move.

**Ties.** WPPL breaks no tie on purpose: it sorts the 5 candidates with `std::sort`, which on 5 items is an insertion sort and keeps the starting order. Equal moves are therefore always taken in the order left, right, down, up, wait. Here this order is kept with an explicit stable sort, so it does not depend on the compiler. The option `random_ties` breaks ties with a draw from the planner stream instead, as in the original PIBT.

This detail matters a lot (see the calibration check): at 600 robots, the fixed order gives 3.24 tasks per step and random ties give 3.79. All our PIBT methods (M1 to M4) use the same rule, the fixed order, so that comparisons between them stay fair.

## Swap technique

PIBT can deadlock when two robots face each other in a dead end. LaCAM2's swap technique detects this case and reverses the robot's ranking so that the two robots can pass each other over a few steps. The port keeps WPPL's version exactly, including one change from the original LaCAM: `is_swap_required` gives up as soon as the cell ahead has another free neighbour (`n >= 1`), so the swap only triggers in dead ends.

On the Online GGO warehouse it never triggers: runs with and without it are identical. It is kept on, as in their code.

## Calibration check

This is an informal check before the calibration of issue #16, which will go through the bench and its CSV. The setting is Online GGO Fig. 1:
- map `warehouse-33-57`;
- 600 robots;
- 5,000 steps;
- all costs 1;
- 10 evaluation seeds.

| Version | Tasks per step, mean ± SD | Gap to the paper |
|---|---|---|
| Paper, Online GGO Fig. 1 | 3.18 ± 0.04 | |
| This port, fixed tie order (default) | 3.24 ± 0.04 | +1.8 % |
| This port, random ties | 3.79 ± 0.04 | +19 % |

The fixed order passes the 5 % criterion of the analysis plan. PIBT plans one step for 600 robots in about 0.16 ms (Linux cloud machine, one thread).

## Checks

`sim/tests/test_pibt.cpp`:
- costs: reading and setting a cost; zero and negative costs refused; the end of one row and the start of the next refused as neighbours;
- distances: plain costs give the shortest route; a costly route makes the other one shorter; the cache keeps a table until reset;
- one robot with plain costs takes the 4-move route and completes its task in 4 steps; with a costly bottom row it takes the 8-move route; when only its first move is costly, it avoids it even though the distances alone would favour it;
- 600 robots for 300 steps, with and without swap and with random ties: every step is legal (World refuses any vertex or swap conflict), tasks are completed, and the same seed gives the same run.

Two deliberate bugs were planted to see the checks fail: removing the swap-conflict check in PIBT, and ranking moves by distance alone. Both were caught.
