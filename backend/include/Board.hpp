#pragma once
#include "Ship.hpp"
namespace battleship {
struct PlacementPreview { std::vector<Position> cells; bool valid; };
struct AttackResult { bool hit; std::string sunkShip; };
class Board {
    std::array<std::array<Cell, GridSize>, GridSize> grid_{};
    std::vector<Ship> fleet_;
public:
    Cell at(Position p) const;
    const std::vector<Ship>& fleet() const { return fleet_; }
    PlacementPreview preview(Position p, int size, Orientation orientation) const;
    void placeNext(Position p, Orientation orientation);
    AttackResult attack(Position p);
    bool ready() const { return fleet_.size() == Fleet.size(); }
    bool allSunk() const;
};
}
