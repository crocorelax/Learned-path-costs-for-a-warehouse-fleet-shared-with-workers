# Learned-path-costs-for-a-warehouse-fleet-shared-with-workers
A small neural network, trained offline by evolution, sets the path costs of a robot fleet live from robot traffic and predicted worker positions. The fast planner PIBT follows these costs, keeps throughput high, and passes close to people less often.


Research recap and project plan: [docs/research_and_plan.md](docs/research_and_plan.md)

## Repository layout

- `docs/`: the plan, design notes and images
- `sim/`: the C++ simulator, one folder per brick
- `experiments/`: learned models, and configs, raw results and analysis for each sub-question

## Working conventions

- **Branches:** one branch per issue, named after it (for example `6-random-streams`), merged into `main` through a pull request after review.
- **Commits:** short messages in English that say what changes, for example `Add PIBT with move costs`.
- **Issues:** every task is an issue in its work package milestone. Its pull request closes it with `Closes #n`, so an issue is closed through a reviewed pull request.
- **Simulator bricks:** each brick comes with a design note in `docs/design/` and its checks in `sim/tests/`. Its issue is closed only when code, note and checks are merged.
- **Build:** see [sim/README.md](sim/README.md).
