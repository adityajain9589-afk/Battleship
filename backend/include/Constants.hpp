#pragma once
#include <array>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace battleship {
inline constexpr int GridSize = 10;
struct Position { int row; int col; bool operator==(const Position&) const = default; };
enum class Cell { Water, Ship, Hit, Miss };
enum class Orientation { Horizontal, Vertical };
struct ShipSpec { std::string_view name; int size; };
inline constexpr std::array<ShipSpec, 5> Fleet{{
    {"Carrier", 5}, {"Battleship", 4}, {"Cruiser", 3}, {"Submarine", 3}, {"Destroyer", 2}
}};
class RuleError : public std::runtime_error {
public:
    explicit RuleError(const std::string& message) : std::runtime_error(message) {}
};
inline bool inBounds(Position p) { return p.row >= 0 && p.row < GridSize && p.col >= 0 && p.col < GridSize; }
}
