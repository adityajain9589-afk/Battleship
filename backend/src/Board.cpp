#include "Board.hpp"
#include <algorithm>
namespace battleship {
Cell Board::at(Position p) const {
    if (!inBounds(p)) throw RuleError("Coordinates must be between 0 and 9.");
    return grid_[p.row][p.col];
}
PlacementPreview Board::preview(Position p, int size, Orientation orientation) const {
    PlacementPreview result{{}, true};
    if (!inBounds(p) || size < 1 || size > GridSize) return {{}, false};
    for (int i = 0; i < size; ++i) {
        Position cell{p.row + (orientation == Orientation::Vertical ? i : 0),
                      p.col + (orientation == Orientation::Horizontal ? i : 0)};
        result.cells.push_back(cell);
        if (!inBounds(cell) || at(cell) != Cell::Water) result.valid = false;
    }
    return result;
}
void Board::placeNext(Position p, Orientation orientation) {
    if (ready()) throw RuleError("All five ships are already placed.");
    const auto spec = Fleet[fleet_.size()];
    auto placement = preview(p, spec.size, orientation);
    if (!placement.valid) throw RuleError("Ship overlaps another ship or leaves the board.");
    fleet_.emplace_back(std::string(spec.name), placement.cells);
    for (auto cell : placement.cells) grid_[cell.row][cell.col] = Cell::Ship;
}
AttackResult Board::attack(Position p) {
    const auto cell = at(p);
    if (cell == Cell::Hit || cell == Cell::Miss) throw RuleError("Already fired at this coordinate.");
    if (cell == Cell::Water) { grid_[p.row][p.col] = Cell::Miss; return {false, {}}; }
    grid_[p.row][p.col] = Cell::Hit;
    for (auto& ship : fleet_) {
        if (ship.registerHit(p)) return {true, ship.sunk() ? ship.name() : ""};
    }
    throw std::logic_error("Occupied cell has no ship.");
}
bool Board::allSunk() const {
    return ready() && std::all_of(fleet_.begin(), fleet_.end(), [](const Ship& ship) { return ship.sunk(); });
}
}
