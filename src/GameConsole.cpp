#include "GameConsole.h"
#include "BoardConsole.h"
#include <iostream>
#include <string>
#include <sstream>


namespace GameConsole {
    void run(Game& game) {
        if (game.getState() != GameState::Setup) {
            return;
        }
        if (!setup(game)) {
            game.cancel();
            std::cout << "\nGame cancelled.\n";
            return;
        }
        while (game.getState() == GameState::InProgress) {
            displayBoards(game);
            std::cout << "\n=== ROUND " << game.getRound() << " ===\n";
            const Player& attacker = game.getPlayer(game.getCurrentTurn());
            bool turnCompleted = false;
            if (attacker.getType() == PlayerType::Human) {
                std::cout << "\n=== PLAYER " << game.getCurrentTurn() + 1 << " TURN ===\n";
                turnCompleted = humanTurn(game);
            }
            else {
                std::cout << "\n=== COMPUTER TURN ===\n";
                turnCompleted = computerTurn(game);
            }
            if (!turnCompleted) {
                game.cancel();
                break;
            }
        }
        if (game.getState() == GameState::Finished) {
            displayBoards(game);
            displayWinner(game);
            displayStatistics(game);
        }
        else if (game.getState() == GameState::Cancelled) {
            std::cout << "\nGame cancelled.\n";
        }
    }
    bool setup(Game& game) {
        if (game.getState() != GameState::Setup) {
            return false;
        }
        std::cout << "\nYour opponent: " << game.getPlayer(1).getTypeName() << '\n';
        std::cout << "\n=== SETUP PHASE ===\n";
        for (int i = 0; i < NUM_PLAYERS; i++) {
            const Player& player = game.getPlayer(i);
            if (player.getType() == PlayerType::Human) {
                std::cout << "\nPlayer " << i + 1 << " fleet placement:\n";
                if (!manualPlacement(game, i)) {
                    return false;
                }
            }
            else {
                if (!game.randomPlacement(i)) {
                    std::cout << "\nComputer fleet placement failed.\n";
                    return false;
                }
                std::cout << "\nComputer fleet placed randomly.\n";
            }
        }
        return game.start();
    }
    bool manualPlacement(Game& game, int playerIndex) {
        if (game.getState() != GameState::Setup) {
            return false;
        }
        if (playerIndex < 0 || playerIndex >= NUM_PLAYERS) {
            return false;
        }
        const Board& board = game.getPlayer(playerIndex).getBoard();
        BoardConsole::printBoard(board);
        for (int i = 0; i < NUM_SHIPS; i++) {
            const Ship& ship = board.getShip(i);
            if (ship.isPlaced()) {
                continue;
            }
            while (true) {
                std::cout << "\nPlace your " << ship.getName() << " (Size: " << ship.getLength() << ")\n";
                std::cout << "Enter row, column, and orientation (H/V): ";
                std::string input;
                if (!std::getline(std::cin >> std::ws, input)) {
                    return false;
                }
                std::istringstream stream(input);
                Coordinate position{};
                char orientationInput = '\0';
                char extra = '\0';
                if (!(stream >> position.row >> position.column >> orientationInput) || stream >> extra) {
                    std::cout << "Invalid input. Try again.\n";
                    continue;
                }
                Orientation orientation;
                if (orientationInput == 'H' || orientationInput == 'h') {
                    orientation = Orientation::Horizontal;
                }
                else if (orientationInput == 'V' || orientationInput == 'v') {
                    orientation = Orientation::Vertical;
                }
                else {
                    std::cout << "Invalid orientation. Try again.\n";
                    continue;
                }
                if (!game.placeShip(playerIndex, i, position, orientation)) {
                    std::cout << "Invalid placement. Try again.\n";
                    continue;
                }
                BoardConsole::printBoard(board);
                break;
            }
        }
        return true;
    }
    void displayBoards(const Game& game) {
        int viewerIndex = 0;
        if (game.getPlayer(1).getType() == PlayerType::Human) {
            viewerIndex = game.getCurrentTurn();
        }
        int enemyIndex = (viewerIndex + 1) % NUM_PLAYERS;
        std::cout << "\nEnemy Waters:\n";
        BoardConsole::printBoard(game.getPlayer(enemyIndex).getBoard(), true);
        std::cout << "\nYour Waters:\n";
        BoardConsole::printBoard(game.getPlayer(viewerIndex).getBoard(), false);
    }
    bool humanTurn(Game& game) {
        if (game.getState() != GameState::InProgress) {
            return false;
        }
        if (game.getPlayer(game.getCurrentTurn()).getType() != PlayerType::Human) {
            return false;
        }
        while (true) {
            std::cout << "\nEnter target row and column (0-" << BOARD_SIZE - 1 << "): ";
            std::string input;
            if (!std::getline(std::cin >> std::ws, input)) {
                return false;
            }
            std::istringstream stream(input);
            Coordinate position{};
            char extra = '\0';
            if (!(stream >> position.row >> position.column) || stream >> extra) {
                std::cout << "Invalid input. Try again.\n";
                continue;
            }
            ShotResult result = game.fireAt(position);
            displayShotResult(result);
            if (result != ShotResult::Invalid) {
                return true;
            }
        }
    }
    bool computerTurn(Game& game) {
        std::optional<Coordinate> target = game.chooseComputerTarget();
        if (!target.has_value()) {
            std::cout << "\nComputer could not select a valid target.\n";
            return false;
        }
        std::cout << "\nComputer fires at (" << target->row << ", " << target->column << ")...\n";
        ShotResult result = game.fireAt(*target);
        displayShotResult(result);
        return result != ShotResult::Invalid;
    }
    void displayShotResult(ShotResult result) {
        switch (result) {
        case ShotResult::Invalid:
            std::cout << "Invalid shot. Try again.\n";
            break;
        case ShotResult::Miss:
            std::cout << "MISS!\n";
            break;
        case ShotResult::Hit:
            std::cout << "HIT!\n";
            break;
        case ShotResult::Sunk:
            std::cout << "SUNK!\n";
            break;
        }
    }
    void displayStatistics(const Game& game) {
        std::cout << "\n=== FINAL STATISTICS ===\n";
        std::cout << "Rounds: " << game.getRound() << '\n';
        for (int i = 0; i < NUM_PLAYERS; i++) {
            const Player& player = game.getPlayer(i);
            std::cout << "\nPlayer " << i + 1 << " (" << player.getTypeName() << ")\n";
            std::cout << "Total Shots: " << player.getTotalShots() << '\n';
            std::cout << "Hits: " << player.getTotalHits() << '\n';
            std::cout << "Misses: " << player.getTotalMisses() << '\n';
        }
    }
    void displayWinner(const Game& game) {
        std::optional<int> winner = game.getWinner();
        if (!winner.has_value()) {
            return;
        }
        std::cout << "\n=== GAME OVER ===\n";
        if (game.getPlayer(1).getType() != PlayerType::Human) {
            if (*winner == 0) {
                std::cout << "You won!\n";
            }
            else {
                std::cout << "Computer won!\n";
            }
        }
        else {
            std::cout << "Player " << *winner + 1 << " won!\n";
        }
    }
}