#pragma once
#include "Player.h"
#include "Types.h"
#include <array>
#include <random>
#include <optional>


class Game {
public:
    explicit Game(PlayerType opponentType, std::mt19937::result_type seed = std::random_device{}());
    GameState getState() const {
        return state;
    }
    int getCurrentTurn() const {
        return currentTurn;
    }
    int getRound() const {
        return round;
    }
    std::optional<int> getWinner() const {
        return winner;
    }
    const Player& getPlayer(int playerIndex) const;
    bool placeShip(int playerIndex, int shipIndex, Coordinate position, Orientation orientation);
    bool randomPlacement(int playerIndex);
    bool start();
    ShotResult fireAt(Coordinate position);
    std::optional<Coordinate> chooseComputerTarget();
    bool cancel();

private:
    std::array<Player, NUM_PLAYERS> players;
    std::mt19937 generator;
    GameState state = GameState::Setup;
    int currentTurn = 0;
    int round = 0;
    std::optional<int> winner = std::nullopt;
    bool isValidPlayerIndex(int playerIndex) const;
    int getDefenderIndex() const;
    void advanceTurn();
    void finishGame();
};