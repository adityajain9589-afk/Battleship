#pragma once
#include "Constants.hpp"

namespace battleship {
class Ship {
    std::string name_;
    std::vector<Position> cells_;
    std::vector<bool> hits_;
public:
    Ship(std::string name, std::vector<Position> cells);
    const std::string& name() const { return name_; }
    int size() const { return static_cast<int>(cells_.size()); }
    const std::vector<Position>& cells() const { return cells_; }
    bool registerHit(Position p);
    int hitCount() const;
    bool sunk() const;
};
}
