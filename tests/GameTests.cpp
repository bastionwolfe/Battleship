#include "Game.h"
#include <iostream>
#include <stdexcept>
#include <string>


namespace {
    int checks = 0;
    void check(bool condition, const char* message) {
        ++checks;
        if (!condition) throw std::runtime_error(message);
    }
    void setup(Game& game) {
        for (int p = 0; p < NUM_PLAYERS; ++p)
            for (int s = 0; s < NUM_SHIPS; ++s)
                check(game.placeShip(p, s, { s, 0 }, Orientation::Horizontal), "placement");
        check(game.start(), "start");
    }
    void lifecycle() {
        Game game(PlayerType::CPURandom, 42);
        check(game.getState() == GameState::Setup, "initial state");
        check(game.getRound() == 0 && game.getCurrentTurn() == 0 && !game.getWinner(), "initial counters");
        check(!game.start(), "premature start");
        check(!game.randomPlacement(-1) && !game.randomPlacement(NUM_PLAYERS), "invalid player");
        check(!game.placeShip(-1, 0, { 0,0 }, Orientation::Horizontal), "invalid placement player");
        check(game.fireAt({ 0,0 }) == ShotResult::Invalid && !game.chooseComputerTarget(), "setup targeting");
        bool threw = false;
        try { game.getPlayer(NUM_PLAYERS); }
        catch (const std::out_of_range&) { threw = true; }
        check(threw, "invalid getter");
        setup(game);
        check(game.getState() == GameState::InProgress && game.getRound() == 1, "started state");
        check(!game.start() && !game.randomPlacement(0) && !game.placeShip(0, 0, { 0,0 }, Orientation::Horizontal), "setup locked");
        check(!game.chooseComputerTarget(), "human targeting");
        check(game.fireAt({ -1,0 }) == ShotResult::Invalid, "invalid shot");
        check(game.getCurrentTurn() == 0 && game.getRound() == 1, "invalid shot preserves turn");
        check(game.fireAt({ 0,0 }) == ShotResult::Hit, "human hit");
        check(game.getCurrentTurn() == 1 && game.getRound() == 1, "CPU turn");
        auto target = game.chooseComputerTarget();
        check(target && game.getPlayer(0).getBoard().isValidShot(*target), "CPU target");
        check(game.fireAt({ 9,9 }) == ShotResult::Miss, "CPU miss");
        check(game.getCurrentTurn() == 0 && game.getRound() == 2, "round advances");
        check(game.fireAt({ 0,0 }) == ShotResult::Invalid, "duplicate shot");
        check(game.getPlayer(0).getTotalShots() == 1 && game.getPlayer(1).getTotalMisses() == 1, "statistics");
    }
    void cancellation() {
        for (bool started : {false, true}) {
            Game game(PlayerType::CPURandom, 1);
            if (started) setup(game);
            check(game.cancel(), "cancel");
            check(game.getState() == GameState::Cancelled && !game.getWinner(), "cancelled state");
            check(!game.cancel() && !game.start() && !game.randomPlacement(0), "cancelled operations");
            check(game.fireAt({ 0,0 }) == ShotResult::Invalid && !game.chooseComputerTarget(), "cancelled targeting");
        }
    }
    void victory(int expected) {
        Game game(PlayerType::CPURandom, 7);
        setup(game);
        int misses = 0;
        for (int s = 0; s < NUM_SHIPS; ++s) {
            int length = game.getPlayer(1 - expected).getBoard().getShip(s).getLength();
            for (int c = 0; c < length; ++c) {
                if (expected == 1) { check(game.fireAt({ 5 + misses / 10,misses % 10 }) == ShotResult::Miss, "loser miss"); ++misses; }
                check(game.fireAt({ s,c }) == (c == length - 1 ? ShotResult::Sunk : ShotResult::Hit), "winning shot");
                if (game.getState() == GameState::Finished) break;
                if (expected == 0) { check(game.fireAt({ 5 + misses / 10,misses % 10 }) == ShotResult::Miss, "loser miss"); ++misses; }
            }
        }
        check(game.getState() == GameState::Finished && game.getWinner() == expected, "winner");
        check(game.getCurrentTurn() == expected && game.getRound() == 17, "final turn and round");
        check(game.getPlayer(expected).getTotalHits() == 17, "winning hits");
        check(!game.cancel() && !game.start() && !game.randomPlacement(0), "finished operations");
        check(game.fireAt({ 9,9 }) == ShotResult::Invalid && !game.chooseComputerTarget(), "finished targeting");
    }
    void simulations() {
        for (auto type : { PlayerType::CPURandom,PlayerType::CPUMethodical,PlayerType::CPUTactical }) {
            for (unsigned seed = 0; seed < 100; ++seed) {
                Game game(type, seed);
                check(game.randomPlacement(0) && game.randomPlacement(1) && game.start(), "random setup");
                int shots = 0;
                while (game.getState() == GameState::InProgress && shots < 200) {
                    int turn = game.getCurrentTurn();
                    const auto& board = game.getPlayer(1 - turn).getBoard();
                    std::optional<Coordinate> target;
                    if (turn == 1) target = game.chooseComputerTarget();
                    else for (int r = 0; r < BOARD_SIZE && !target; ++r)
                        for (int c = 0; c < BOARD_SIZE && !target; ++c)
                            if (board.isValidShot({ r,c })) target = Coordinate{ r,c };
                    check(target && board.isValidShot(*target), "simulation target");
                    check(game.fireAt(*target) != ShotResult::Invalid, "simulation shot");
                    ++shots;
                }
                check(game.getState() == GameState::Finished && game.getWinner().has_value(), "simulation termination");
                check(game.getPlayer(*game.getWinner()).getTotalHits() == 17, "simulation winner hits");
                check(game.getPlayer(0).getTotalShots() + game.getPlayer(1).getTotalShots() == shots, "simulation statistics");
            }
        }
    }
}
int main() {
    try {
        lifecycle(); cancellation(); victory(0); victory(1); simulations();
        std::cout << "PASS: " << checks << " checks; 300 simulated games\n";
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "FAIL after " << checks << " checks: " << e.what() << '\n';
        return 1;
    }
}
