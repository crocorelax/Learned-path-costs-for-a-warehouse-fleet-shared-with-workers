# Analysis plan

Issue #3. This plan fixes how each hypothesis of [research_and_plan.md](research_and_plan.md) is tested, before any result of the study exists. A change made after the first final run is logged as a deviation, with its reason, in the report.

## 1. Data

The simulator writes one CSV row per seed × method × condition (issue #14):
- **Condition columns:** method, map, robot density, worker density, walking mode, w, recompute interval, seed.
- **Model columns:** training run (empty for M1, M2, M5 and M6) and model file.
- **KPI columns:** see section 7 of the research plan. Close pass is recorded in both definitions.
- **Provenance columns:** simulator commit and machine.

Every method plays the same evaluation seeds. An evaluation seed fixes separate random streams for robot starts, tasks, worker trips and walking noise, and the planners draw only from their own stream (issue #6, [docs/design/random_streams.md](design/random_streams.md)). Two runs with the same seed therefore face the same task draws and the same worker trip schedule; only the method, w or the walking mode changes. The exact worker paths can still differ, because workers react to robots. That reaction is part of what each method causes, so it belongs in the outcome.

## 2. Definitions

- **Episode:** 5,000 steps of 0.5 s. The first 500 steps are a warm-up and are not counted. Every rate is computed over steps 501 to 5,000, which is 37.5 minutes of simulated time.
- **Close pass, primary:** a robot and a worker within one cell of each other in any of the 8 directions (Chebyshev distance 1). It is counted per robot–worker pair.
  - *Example:* two workers next to one robot for 1 s count as 2 s of close pass.
- **Close pass, sensitivity:** the same with the 4 neighbours only (Manhattan distance 1). It is reported next to the primary one. If a conclusion changes with the definition, the report says so.
- **Score at w:** throughput in tasks per minute − w × close-pass time in seconds per minute.
- **Planning time p95:** the 95th percentile of the planning time per cycle, computed per seed. Runs are compared only on the same machine, single-threaded, after warm-up.

## 3. Calibration

Before any comparison, the simulator reproduces the setting of Online GGO, Fig. 1:
- the map `sim/maps/warehouse-33-57.map`;
- 600 robots;
- 5,000 timesteps;
- PIBT without guidance;
- 10 runs.

The paper reports 3.18 ± 0.04 tasks per step. Calibration passes if our mean over the 10 runs lies within 5 % of 3.18, that is between 3.02 and 3.34 tasks per step.

This run copies the paper's setting, not ours: all 5,000 steps count, and there is no warm-up and there are no workers. If it fails, the cause is found and fixed before any comparison is run.

## 4. Two stages: trial and final

**Trial.**
- 3 independent training runs of each learned network.
- 10 evaluation seeds per condition.
- The trial checks that everything runs and measures dispersion. Its results are not part of the final analysis.

**Final.**
- 10 independent training runs of each learned network.
- The number of evaluation seeds is n, the largest of 30 and the n computed below.

**Number of seeds.** The final n depends only on the dispersion measured in the trial, never on which method won.
1. The smallest effect of interest Δ is 5 % of M1's median score at w = 0.5 in the trial.
2. Take σ, the standard deviation across seeds of the paired difference M4 − M1 in score at w = 0.5, pooled over the trial's training runs.
3. Compute the standardised effect d_z = Δ / σ.
4. n is the smallest number of seeds that gives at least 80 % power for a paired Wilcoxon test at α = 0.05 / 3 and that d_z. The power is estimated by simulation, with normal per-seed differences and 4,000 simulated studies for each candidate n.
   - *Example:* if Δ = 0.4 tasks/min and σ = 0.8, then d_z = 0.5 and about 50 seeds are needed. If σ = 0.5, then d_z = 0.8 and 30 seeds are enough.

**Learned networks.** These are M3, M4, the all-in-one network of SQ2 and its three specialists.
- Each is trained 10 times with independent training seeds.
- The primary tests use the median network: the run whose score lies at the median on the validation seeds. Validation seeds never overlap evaluation seeds.
- The spread across the 10 runs is reported for each KPI.

**Unseen conditions of SQ3.** They are fixed at the start of WP3, before any training, and committed to the repository.

## 5. Tests per hypothesis

Unless stated otherwise:
- the tests are paired Wilcoxon signed-rank tests on per-seed differences, two-sided at 0.05;
- an interval is a bootstrap 95 % percentile interval, from 10,000 resamples of seeds;
- a hypothesis that requires several conditions to hold together is supported only if each of them holds (an intersection–union test).

### H1, the gain

H1 is supported if parts (a), (b) and (c) all hold.

**(a) Score.** M4 beats M1, M2 and M3 on the score at w = 0.5. This is one family of 3 tests with Holm correction.

**(b) Close passes at equal throughput.** M4 has less close-pass time than each baseline at the same throughput. This is one family of 3 tests with Holm correction.
- **Curves for M1 and M2.** M1 is run over a grid of penalty values, and M2 over a grid of flow-cost weights. On each seed, this gives a curve of close-pass time against throughput.
  - On each seed, the baseline's close-pass time at M4's throughput is read off this curve by linear interpolation between the two nearest grid points.
  - If M4's throughput lies outside the curve, the nearest end point is used and there is no extrapolation. The number of such seeds is reported.
  - The test is on M4's close-pass time minus the interpolated one.
- **Grids.** Both grids are fixed after the trial, so that each curve covers M4's throughput on at least 90 % of the trial seeds.
- **M3.** It has no parameter to vary, so it stays a single point. The test is on M4's close-pass time minus M3's on each seed.
- **Throughput.** In every comparison, the throughput difference M4 − baseline is reported with its interval, as the price paid for safety. It is not a condition.

**(c) Free walkers.** M4's margin over M2 on the score is larger with free walkers than with habit walkers.
- On each seed, compute (M4 − M2 with free walkers) − (M4 − M2 with habit walkers), and test it one-sided.
  - *Example:* on seed 7, M4 beats M2 by 0.6 with free walkers and by 0.2 with habit walkers, so the seed contributes +0.4. Part (c) holds if these values are significantly above 0.
- This paired test applies if the two walking modes share worker trips, which is settled with the workers brick (issue #7). If they do not, the two sets of per-seed differences are compared with a one-sided Mann–Whitney test instead.

M5 and M6 are not part of the H1 tests. They are shown as references, with intervals.

### H2, the slider w

At each w where a specialist exists (0.1, 0.5 and 2), the all-in-one network is non-inferior to that specialist with a 5 % margin.

**Non-inferiority with a 5 % margin.** Take the per-seed difference in score at that w, all-in-one − specialist. The lower bound of its 95 % interval must be above −0.05 × the specialist's median score.
- *Example:* if the specialist's median score is 8.0, the margin is −0.4. An interval of [−0.25, 0.10] passes; an interval of [−0.55, 0.05] fails.
- The margin is taken as a share of a score, not as a ratio of scores, because a score can be close to zero.
- If the specialist's median score is not positive, the margin is undefined, and the report says so for that w.

The front gap between w = 0.1 and 2 is reported for every w played.

### H3, generalisation

H3 is supported if both parts hold.

**(a) Densities and walking modes.** M4 beats M1 and M2 on the score at w = 0.5 in every unseen density and walking mode condition. Each test is at 0.05. The number of conditions won is reported.
- *Example:* 6 densities × 3 walking modes × 2 baselines = 36 tests. Part (a) holds only if all 36 are significant.

**(b) Unseen maps.** M4 is non-inferior to M1 on the score at w = 0.5 on each unseen map, with the 5 % margin defined for H2.

The claim about a very different layout is tested in the same way, on networks trained on one map and on several maps.

### H4, the computing cost

H4 is supported if both parts hold.

**(a) Recompute interval.** Recomputing every 5 s is non-inferior to every 2.5 s on the score at w = 0.5, with the 5 % margin defined for H2.

**(b) Planning time.** At each robot density from 4 % up, M4's planning time p95 is below M5's.
- Each density is tested one-sided at 0.05, on runs from the same machine.
- Part (b) holds only if every density passes.

## 6. Reporting

For each comparison, report:
- the Hodges–Lehmann estimate of the paired difference, which goes with the Wilcoxon test;
- its bootstrap 95 % interval;
- the p value, Holm-adjusted where a family applies;
- the number of seeds won out of n.

Figures show the per-seed paired points, not only summaries. For H1, the curves of M1 and M2 are drawn with M3 and M4 as points. Secondary KPIs are reported with intervals and are not tested:
- safety stops per task;
- robot–worker conflicts;
- worker blocked time;
- worker trips.
