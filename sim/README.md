# Simulator

All C++ code of the warehouse simulator, built with CMake (`CMakeLists.txt` will live in this folder). Each folder is one brick, added and reviewed one at a time.

- `world/`: grid, warehouse, robots, tasks
- `workers/`: worker movement and position prediction
- `algorithms/`: PIBT, space-time A*, cost network, CMA-ES, intention filter
- `methods/`: the six methods M1 to M6, built from the algorithms
- `training/`: offline training of the cost network
- `bench/`: runner without a window, config in, CSV out
- `app/`: visual application
- `tests/`: automated checks
