#pragma once
#include "Player.hpp"
#include <cstdint>
#include <optional>
namespace battleship {
enum class Phase { Placement, Battle, Finished };
class Game {
    std::array<Player, 2> players_{Player("Player 1"), Player("Player 2")};
    Phase phase_ = Phase::Placement;
    int current_ = 0;
    bool handoff_ = false;
    Orientation orientation_ = Orientation::Horizontal;
    std::optional<int> winner_;
    std::uint64_t revision_ = 0;
    std::string message_ = "Deploy your fleet.";
    void requireActive(Phase phase) const;
public:
    Phase phase() const { return phase_; }
    int current() const { return current_; }
    bool handoff() const { return handoff_; }
    Orientation orientation() const { return orientation_; }
    std::optional<int> winner() const { return winner_; }
    std::uint64_t revision() const { return revision_; }
    const std::string& message() const { return message_; }
    const Player& player(int index) const { return players_.at(index); }
    void checkRevision(std::uint64_t revision) const;
    void acknowledgeHandoff();
    void setOrientation(Orientation orientation);
    PlacementPreview preview(Position p) const;
    void place(Position p);
    AttackResult attack(Position p);
    void reset();
};
}
