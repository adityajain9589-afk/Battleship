#include "Game.hpp"
namespace battleship {
void Game::requireActive(Phase phase) const {
    if (handoff_) throw RuleError("Pass the device and acknowledge the handoff first.");
    if (phase_ != phase) throw RuleError("Action is not available in this game phase.");
}
void Game::checkRevision(std::uint64_t revision) const {
    if (revision != revision_) throw RuleError("The game changed. Refresh the current state before trying again.");
}
void Game::acknowledgeHandoff() {
    if (!handoff_) throw RuleError("No handoff is pending.");
    handoff_ = false; ++revision_;
    message_ = phase_ == Phase::Placement ? "Deploy your fleet." : "Choose a target in enemy waters.";
}
void Game::setOrientation(Orientation orientation) {
    requireActive(Phase::Placement); orientation_ = orientation; ++revision_;
}
PlacementPreview Game::preview(Position p) const {
    requireActive(Phase::Placement);
    const auto& board = players_[current_].board();
    if (board.ready()) throw RuleError("Fleet is complete.");
    return board.preview(p, Fleet[board.fleet().size()].size, orientation_);
}
void Game::place(Position p) {
    requireActive(Phase::Placement);
    players_[current_].board().placeNext(p, orientation_);
    ++revision_;
    if (players_[current_].board().ready()) {
        if (current_ == 0) current_ = 1;
        else { current_ = 0; phase_ = Phase::Battle; }
        handoff_ = true; orientation_ = Orientation::Horizontal;
        message_ = "Fleet secured. Pass the device.";
    }
}
AttackResult Game::attack(Position p) {
    requireActive(Phase::Battle);
    const auto result = players_[1-current_].board().attack(p);
    ++revision_;
    message_ = result.hit ? (result.sunkShip.empty() ? "Hit! Fire again." : result.sunkShip + " sunk! Fire again.") : "Miss. Pass the device.";
    if (players_[1-current_].board().allSunk()) {
        winner_ = current_; phase_ = Phase::Finished; message_ = "All enemy ships destroyed.";
    } else if (!result.hit) { current_ = 1-current_; handoff_ = true; }
    return result;
}
void Game::reset() {
    const auto next = revision_ + 1;
    *this = Game{};
    revision_ = next;
    handoff_ = true;
    message_ = "New operation. Pass the device to Player 1.";
}
}
