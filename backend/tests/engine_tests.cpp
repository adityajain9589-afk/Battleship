#include "Game.hpp"
#include <iostream>
#include <stdexcept>
using namespace battleship;
int checks = 0;
void check(bool condition, const char* label) {
    ++checks;
    if (!condition) throw std::runtime_error(label);
}
template<class F> void rejects(F operation, const char* label) {
    bool rejected = false;
    try { operation(); } catch (const RuleError&) { rejected = true; }
    check(rejected, label);
}
void deploy(Game& game) { for (int row = 0; row < 5; ++row) game.place({row, 0}); }
int main() {
    try {
        Ship ship("Destroyer", {{0,0}, {0,1}});
        check(!ship.sunk(), "new ship not sunk");
        ship.registerHit({0,0}); ship.registerHit({0,0});
        check(ship.hitCount() == 1, "hits are unique");
        ship.registerHit({0,1}); check(ship.sunk(), "ship sinks");
        Board board;
        check(!board.allSunk(), "empty board is not defeated");
        rejects([&] { board.placeNext({0,6}, Orientation::Horizontal); }, "horizontal out of bounds");
        rejects([&] { board.placeNext({6,0}, Orientation::Vertical); }, "vertical out of bounds");
        rejects([&] { board.placeNext({-1,0}, Orientation::Horizontal); }, "negative position");
        board.placeNext({0,0}, Orientation::Vertical);
        rejects([&] { board.placeNext({2,0}, Orientation::Horizontal); }, "overlap");
        check(board.fleet().size() == 1, "failed placement is atomic");
        check(board.attack({4,0}).hit, "vertical hit");
        rejects([&] { board.attack({4,0}); }, "repeat hit");
        check(!board.attack({9,9}).hit, "miss");
        rejects([&] { board.attack({9,9}); }, "repeat miss");
        rejects([&] { board.attack({10,0}); }, "invalid attack coordinates");
        Game game;
        rejects([&] { game.attack({0,0}); }, "cannot attack during setup");
        rejects([&] { game.acknowledgeHandoff(); }, "no spurious handoff");
        game.setOrientation(Orientation::Vertical);
        check(game.preview({8,0}).valid == false, "server preview checks bounds");
        game.setOrientation(Orientation::Horizontal);
        deploy(game);
        check(game.handoff() && game.current() == 1, "handoff to player two setup");
        rejects([&] { game.place({0,0}); }, "cannot place before handoff");
        rejects([&] { game.preview({0,0}); }, "cannot preview before handoff");
        game.acknowledgeHandoff(); deploy(game);
        check(game.handoff() && game.current() == 0 && game.phase() == Phase::Battle, "handoff to player one battle");
        rejects([&] { game.attack({0,0}); }, "battle handoff enforced");
        game.acknowledgeHandoff();
        rejects([&] { game.place({9,0}); }, "no placement during battle");
        check(game.attack({0,0}).hit && game.current() == 0 && !game.handoff(), "hit keeps turn");
        const auto revision = game.revision();
        rejects([&] { game.attack({0,0}); }, "game rejects repeat");
        check(game.revision() == revision, "invalid move does not change revision");
        rejects([&] { game.checkRevision(revision-1); }, "stale request rejected");
        game.attack({9,9});
        check(game.current() == 1 && game.handoff(), "miss switches with curtain");
        game.acknowledgeHandoff(); game.attack({9,9}); game.acknowledgeHandoff();
        for (int row = 0; row < 5; ++row) for (int col = 0; col < Fleet[row].size; ++col)
            if (row != 0 || col != 0) game.attack({row,col});
        check(game.winner() == 0 && game.phase() == Phase::Finished, "victory after 17 hits");
        rejects([&] { game.attack({9,8}); }, "cannot attack after victory");
        game.reset();
        check(game.handoff() && !game.winner() && game.current() == 0, "reset starts protected setup");
        game.acknowledgeHandoff();
        check(game.player(0).fleet().empty() && game.player(1).fleet().empty(), "reset clears both fleets");
        std::cout << checks << " engine checks passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
