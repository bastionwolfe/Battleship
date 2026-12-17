#include "Game.h"
#include <stdexcept>


Game::Game(PlayerType opponentType, std::mt19937::result_type seed)
    : players{Player(PlayerType::Human), Player(opponentType)}, generator(seed) {
}
bool Game::isValidPlayerIndex(int playerIndex) const {
    return playerIndex >= 0 && playerIndex < NUM_PLAYERS;
}
const Player& Game::getPlayer(int playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        throw std::out_of_range("Invalid player index.");
    }
    return players[playerIndex];
}
bool Game::placeShip(int playerIndex, int shipIndex, Coordinate position, Orientation orientation) {
    if (state != GameState::Setup) {
        return false;
    }
    if (!isValidPlayerIndex(playerIndex)) {
        return false;
    }
    return players[playerIndex].getBoard().placeShip(shipIndex, position, orientation);
}
bool Game::randomPlacement(int playerIndex) {
    if (state != GameState::Setup) {
        return false;
    }
    if (!isValidPlayerIndex(playerIndex)) {
        return false;
    }
    return players[playerIndex].getBoard().randomPlacement(generator);
}
bool Game::start() {
    if (state != GameState::Setup) {
        return false;
    }
    for (const auto& player : players) {
        if (!player.getBoard().allShipsPlaced()) {
            return false;
        }
    }
    currentTurn = 0;
    round = 1;
    winner = std::nullopt;
    state = GameState::InProgress;
    return true;
}
int Game::getDefenderIndex() const {
    return (currentTurn + 1) % NUM_PLAYERS;
}
ShotResult Game::fireAt(Coordinate position) {
    if (state != GameState::InProgress) {
        return ShotResult::Invalid;
    }
    Player& attacker = players[currentTurn];
    Player& defender = players[getDefenderIndex()];
    ShotResult result = attacker.fireAt(defender, position);
    if (result == ShotResult::Invalid) {
        return result;
    }
    if (defender.getBoard().allShipsSunk()) {
        finishGame();
    }
    else {
        advanceTurn();
    }
    return result;
}
std::optional<Coordinate> Game::chooseComputerTarget() {
    if (state != GameState::InProgress) {
        return std::nullopt;
    }
    const Player& attacker = players[currentTurn];
    const Player& defender = players[getDefenderIndex()];
    if (attacker.getType() == PlayerType::Human) {
        return std::nullopt;
    }
    return attacker.chooseTarget(defender.getBoard(), generator);
}
void Game::advanceTurn() {
    currentTurn = (currentTurn + 1) % NUM_PLAYERS;
    if (currentTurn == 0) {
        round++;
    }
}
void Game::finishGame() {
    winner = currentTurn;
    state = GameState::Finished;
}
bool Game::cancel() {
    if (state == GameState::Finished || state == GameState::Cancelled) {
        return false;
    }
    state = GameState::Cancelled;
    return true;
}