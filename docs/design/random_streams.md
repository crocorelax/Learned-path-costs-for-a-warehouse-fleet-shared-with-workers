# Random streams: one seed, one stream per source

Issue #6. Code in `sim/world/seeds.hpp`, checks in `sim/tests/test_seeds.cpp`.

## Why

Methods are compared seed by seed: M4 and M1 play the same seeds, and the test looks at the difference on each seed. That difference is fair only if both methods face the same situation: the same robot starts, the same task draws, the same worker trips.

With a single random generator for everything, that breaks as soon as one method draws one more number than the other. Every later draw then shifts, and from that point the two runs get other tasks and other worker trips. The difference per seed would mix the effect of the method with luck.

*Example:* seed 7, methods M1 and M4. With one shared generator, M4's planner breaks a tie at step 1 and uses one number. The next robot goal is then the 602nd number in M4's run but the 601st in M1's run, and the two task lists differ from there on. With one stream per source, the planner draws from its own stream, and the 601st task draw is the same number in both runs.

What a stream fixes is the sequence of random numbers, not who receives them. The n-th task draw goes to whichever robot finishes a task n-th, and its kind (workstation or endpoint) depends on where that robot stands. The same holds for workers: their trip schedule is the same, but their exact path can differ, because they react to robots.

## The streams

| Stream | Used for |
|---|---|
| `starts` | robot start cells |
| `tasks` | robot goals |
| `worker_trips` | where and when workers go (issue #7) |
| `worker_motion` | small random choices while walking (issue #7) |
| `planner` | tie-breaking inside a planner (issues #9, #10) |

Each source draws only from its own stream. `World(map, robots, seeds)` takes the `starts` and `tasks` seeds.

## Training, validation and evaluation seeds

`derive_seeds(use, n)` gives the five stream seeds of run number `n` for one use: training, validation or evaluation. The use is mixed in, so seed 7 for training and seed 7 for evaluation give unrelated streams. This enforces two rules of the plan:
- training seeds never overlap evaluation seeds (issue #19);
- the validation seeds that pick the median network are separate from the evaluation seeds (analysis plan draft, §2.5).

## How the seeds are made

Each stream seed is `mix(mix(mix(use) ^ n) ^ stream)`, where `mix` is the SplitMix64 mixing step (Steele, Lea and Flood 2014). It turns nearby numbers like 7 and 8 into unrelated 64-bit seeds, and it is plain integer arithmetic, so every compiler gives the same values.

Each stream has a fixed number. A new stream gets a new number, so adding one later never changes the seeds of the existing streams, and old results stay reproducible.

## Checks

`sim/tests/test_seeds.cpp`:
- `mix` gives the published first output of SplitMix64 (checked when compiling);
- the five seeds of evaluation run 1 match values pinned on Linux, so a compiler that differs is caught;
- the five streams of a run are all different, and training, validation and evaluation runs with the same number share no seed;
- 1,000 evaluation runs give 1,000 different task streams;
- the same seeds build the same world, and the same number used for training builds another one.

A deliberate bug was planted to see the checks fail: the task stream reusing the start stream. It was caught.

## Walking modes (question Q1 of the analysis plan draft)

Two runs with the same seed but different walking modes share their worker trips only if the modes change how workers walk, not where they go. This is settled with the workers brick (issue #7).
