cmake_minimum_required(VERSION 3.20)
project(warehouse_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  # Planning times are measured: build optimised unless asked otherwise
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Static runtime, so the executables run on a PC without extra DLLs
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8 /W4 /permissive-)
  add_compile_definitions(NOMINMAX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(MINGW)
    add_link_options(-static)
  endif()
endif()

# Simulator core: one source list per brick, added as bricks arrive
add_library(simcore STATIC
  world/map.cpp
  world/world.cpp
  algorithms/costs/costs.cpp
  algorithms/pibt/pibt.cpp)
target_include_directories(simcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Runner without a window: config in, CSV out
add_executable(bench bench/main.cpp)
target_link_libraries(bench PRIVATE simcore)

# Automated checks, run with ctest
enable_testing()
add_executable(sim_tests
  tests/main.cpp
  tests/test_world.cpp
  tests/test_seeds.cpp
  tests/test_pibt.cpp)
target_link_libraries(sim_tests PRIVATE simcore)
target_compile_definitions(sim_tests PRIVATE SIM_MAPS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/maps")
add_test(NAME sim_tests COMMAND sim_tests)
