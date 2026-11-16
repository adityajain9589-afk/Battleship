#pragma once
#include "Board.hpp"
#include <utility>
namespace battleship {
class Player {
    std::string name_;
    Board board_;
public:
    explicit Player(std::string name) : name_(std::move(name)) {}
    const std::string& name() const { return name_; }
    const Board& board() const { return board_; }
    Board& board() { return board_; }
    const std::vector<Ship>& fleet() const { return board_.fleet(); }
};
}
