#include "Ship.hpp"
#include <algorithm>
#include <utility>
namespace battleship {
Ship::Ship(std::string name, std::vector<Position> cells)
    : name_(std::move(name)), cells_(std::move(cells)), hits_(cells_.size(), false) {
    if (cells_.empty()) throw RuleError("A ship needs occupied cells.");
}
bool Ship::registerHit(Position p) {
    const auto it = std::find(cells_.begin(), cells_.end(), p);
    if (it == cells_.end()) return false;
    hits_[static_cast<std::size_t>(it - cells_.begin())] = true;
    return true;
}
int Ship::hitCount() const { return static_cast<int>(std::count(hits_.begin(), hits_.end(), true)); }
bool Ship::sunk() const { return hitCount() == size(); }
}
