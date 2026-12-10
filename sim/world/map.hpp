#pragma once

#include <string>
#include <vector>

namespace sim {

// What a grid cell holds. The letter is the one used in map files.
enum class Cell : char {
    Floor = '.',        // free floor
    Obstacle = '@',     // full shelf, wall
    Endpoint = 'e',     // access point of a shelf: a robot goal
    Workstation = 'w',  // workstation: a robot goal
};

// Warehouse grid, loaded from a text map file (see docs/design/world.md).
// Cells are numbered row by row: cell = row * width + col.
class Map {
public:
    static Map from_file(const std::string& path);
    static Map from_string(const std::string& text);  // same format, for tests

    int width() const { return width_; }
    int height() const { return height_; }
    int size() const { return width_ * height_; }

    int index(int row, int col) const { return row * width_ + col; }
    int row(int cell) const { return cell / width_; }
    int col(int cell) const { return cell % width_; }
    bool inside(int cell) const { return cell >= 0 && cell < size(); }

    Cell at(int cell) const { return cells_[static_cast<std::size_t>(cell)]; }
    bool passable(int cell) const { return at(cell) != Cell::Obstacle; }

    // True if b is one of the 4 cells next to a (up, down, left, right).
    bool adjacent(int a, int b) const;

    // Passable cells next to `cell`, at most 4.
    std::vector<int> neighbours(int cell) const;

    const std::vector<int>& passable_cells() const { return passable_; }
    const std::vector<int>& endpoints() const { return endpoints_; }
    const std::vector<int>& workstations() const { return workstations_; }

    // "(row, col)", for error messages and logs.
    std::string describe(int cell) const;

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<Cell> cells_;
    std::vector<int> passable_;
    std::vector<int> endpoints_;
    std::vector<int> workstations_;
};

}  // namespace sim
