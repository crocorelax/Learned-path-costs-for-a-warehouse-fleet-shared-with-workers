#include "world/map.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace sim {

namespace {

[[noreturn]] void fail(int line, const std::string& what) {
    throw std::runtime_error("map line " + std::to_string(line) + ": " + what);
}

// Removes a trailing '\r', so files saved with Windows line endings load too.
void chomp(std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
}

int read_header_number(const std::string& line, const std::string& key, int line_no) {
    std::istringstream in(line);
    std::string word;
    int value = 0;
    if (!(in >> word) || word != key || !(in >> value) || value <= 0) {
        fail(line_no, "expected '" + key + " <positive number>', got '" + line + "'");
    }
    return value;
}

}  // namespace

Map Map::from_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open map file: " + path);
    }
    std::ostringstream text;
    text << file.rdbuf();
    return from_string(text.str());
}

Map Map::from_string(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    int line_no = 0;

    auto next_line = [&]() -> bool {
        while (std::getline(in, line)) {
            ++line_no;
            chomp(line);
            if (!line.empty()) {
                return true;
            }
        }
        return false;
    };

    Map m;
    if (!next_line()) {
        fail(line_no, "empty map");
    }
    // Optional "type ..." line, as in movingai.com files.
    if (line.rfind("type", 0) == 0) {
        if (!next_line()) {
            fail(line_no, "missing 'height'");
        }
    }
    m.height_ = read_header_number(line, "height", line_no);
    if (!next_line()) {
        fail(line_no, "missing 'width'");
    }
    m.width_ = read_header_number(line, "width", line_no);
    if (!next_line() || line != "map") {
        fail(line_no, "expected 'map'");
    }

    m.cells_.reserve(static_cast<std::size_t>(m.size()));
    for (int r = 0; r < m.height_; ++r) {
        if (!std::getline(in, line)) {
            fail(line_no, "expected " + std::to_string(m.height_) + " grid rows, found " +
                              std::to_string(r));
        }
        ++line_no;
        chomp(line);
        if (static_cast<int>(line.size()) != m.width_) {
            fail(line_no, "row has " + std::to_string(line.size()) + " cells, expected " +
                              std::to_string(m.width_));
        }
        for (int c = 0; c < m.width_; ++c) {
            const char ch = line[static_cast<std::size_t>(c)];
            switch (ch) {
                case '.':
                case '@':
                case 'e':
                case 'w':
                    m.cells_.push_back(static_cast<Cell>(ch));
                    break;
                default:
                    fail(line_no, std::string("unknown cell '") + ch + "' at column " +
                                      std::to_string(c));
            }
        }
    }
    while (std::getline(in, line)) {
        ++line_no;
        chomp(line);
        if (!line.empty()) {
            fail(line_no, "extra text after the grid");
        }
    }

    for (int cell = 0; cell < m.size(); ++cell) {
        switch (m.at(cell)) {
            case Cell::Obstacle:
                continue;
            case Cell::Endpoint:
                m.endpoints_.push_back(cell);
                break;
            case Cell::Workstation:
                m.workstations_.push_back(cell);
                break;
            case Cell::Floor:
                break;
        }
        m.passable_.push_back(cell);
    }
    return m;
}

bool Map::adjacent(int a, int b) const {
    const int dr = row(a) - row(b);
    const int dc = col(a) - col(b);
    return (dr == 0 && (dc == 1 || dc == -1)) || (dc == 0 && (dr == 1 || dr == -1));
}

std::vector<int> Map::neighbours(int cell) const {
    std::vector<int> out;
    const int r = row(cell);
    const int c = col(cell);
    if (r > 0 && passable(cell - width_)) out.push_back(cell - width_);
    if (r < height_ - 1 && passable(cell + width_)) out.push_back(cell + width_);
    if (c > 0 && passable(cell - 1)) out.push_back(cell - 1);
    if (c < width_ - 1 && passable(cell + 1)) out.push_back(cell + 1);
    return out;
}

std::string Map::describe(int cell) const {
    return "(" + std::to_string(row(cell)) + ", " + std::to_string(col(cell)) + ")";
}

}  // namespace sim
