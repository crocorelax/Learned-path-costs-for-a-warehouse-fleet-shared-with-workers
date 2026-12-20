# Simulator

All C++ code of the warehouse simulator, built with CMake (`CMakeLists.txt` and `CMakePresets.json` are in this folder). Each folder is one brick, added and reviewed one at a time.

- `maps/`: warehouse map files
- `world/`: grid, warehouse, robots, tasks
- `workers/`: worker movement and position prediction
- `algorithms/`: move costs and distances, PIBT, space-time A*, cost network, CMA-ES, intention filter
- `methods/`: the six methods M1 to M6, built from the algorithms
- `training/`: offline training of the cost network
- `bench/`: runner without a window, config in, CSV out
- `app/`: visual application
- `tests/`: automated checks

## Build

Run from this folder. Pick the preset for your compiler: `windows-msvc` (Visual Studio), `windows-mingw` (MinGW-w64 GCC) or `unix-release`.

    cmake --preset windows-msvc
    cmake --build --preset windows-msvc
    ctest --preset windows-msvc

Build output goes to `build/<compiler>/`, which git ignores.
