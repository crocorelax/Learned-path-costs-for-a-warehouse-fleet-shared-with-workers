# Learned-path-costs-for-a-warehouse-fleet-shared-with-workers
A small neural network, trained offline by evolution, sets the path costs of a robot fleet live from robot traffic and predicted worker positions. The fast planner PIBT follows these costs, keeps throughput high, and passes close to people less often.


Research recap and project plan: [docs/research_and_plan.md](docs/research_and_plan.md)

## Repository layout

- `docs/`: the plan, design notes and images
- `sim/`: the C++ simulator, one folder per brick
- `experiments/`: learned models, and configs, raw results and analysis for each sub-question
