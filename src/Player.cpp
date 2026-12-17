#include "Player.h"
#include <stdexcept>
#include <vector>
#include <cstddef>
#include <array>


Player::Player(PlayerType type)
    : type(type) {
    switch (type) {
    case PlayerType::Human:
    case PlayerType::CPURandom:
    case PlayerType::CPUMethodical:
    case PlayerType::CPUTactical:
        break;
    default:
        throw std::invalid_argument("Invalid player type.");
    }
}
std::string Player::getTypeName() const {
    switch (type) {
    case PlayerType::Human:
        return "Human";
    case PlayerType::CPURandom:
        return "Random CPU";
    case PlayerType::CPUMethodical:
        return "Methodical CPU";
    case PlayerType::CPUTactical:
        return "Tactical CPU";
    default:
        throw std::logic_error("Invalid player type.");
    }
}
ShotResult Player::fireAt(Player& opponent, Coordinate position) {
    if (this == &opponent) {
        return ShotResult::Invalid;
    }
    ShotResult result = opponent.board.receiveShot(position);
    switch (result) {
    case ShotResult::Hit:
    case ShotResult::Sunk:
        totalHits++;
        break;
    case ShotResult::Miss:
        totalMisses++;
        break;
    case ShotResult::Invalid:
        break;
    }
    return result;
}
std::optional<Coordinate> Player::randomTarget(const Board& enemyBoard, std::mt19937& generator) const {
    std::vector<Coordinate> validTargets;
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            Coordinate position{ row, column };
            if (enemyBoard.isValidShot(position)) {
                validTargets.push_back(position);
            }
        }
    }
    if (validTargets.empty()) {
        return std::nullopt;
    }
    std::uniform_int_distribution<std::size_t> distribution(0, validTargets.size() - 1);
    return validTargets[distribution(generator)];
}
std::optional<Coordinate> Player::methodicalTarget(const Board& enemyBoard, std::mt19937& generator) const {
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            Coordinate position{ row, column };
            if ((row + column) % 2 == 0 &&
                enemyBoard.isValidShot(position)) {
                return position;
            }
        }
    }
    return randomTarget(enemyBoard, generator);
}
std::optional<Coordinate> Player::tacticalTarget(
    const Board& enemyBoard,
    std::mt19937& generator) const {
    constexpr std::array<Coordinate, 4> directions = { {
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1}
    } };
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            Coordinate position{ row, column };
            if (enemyBoard.getVisibleCell(position) != 'H') {
                continue;
            }
            for (const auto& direction : directions) {
                Coordinate target{row + direction.row, column + direction.column};

                Coordinate previous{row - direction.row, column - direction.column};
                if (enemyBoard.getVisibleCell(previous) == 'H' && enemyBoard.isValidShot(target)) {
                    return target;
                }
            }
        }
    }
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            Coordinate position{ row, column };
            if (enemyBoard.getVisibleCell(position) != 'H') {
                continue;
            }
            for (const auto& direction : directions) {
                Coordinate target{
                    row + direction.row,
                    column + direction.column
                };
                if (enemyBoard.isValidShot(target)) {
                    return target;
                }
            }
        }
    }
    return methodicalTarget(enemyBoard, generator);
}
std::optional<Coordinate> Player::chooseTarget( const Board& enemyBoard, std::mt19937& generator) const {
    if (&enemyBoard == &board) {
        return std::nullopt;
    }
    if (!enemyBoard.allShipsPlaced() || enemyBoard.allShipsSunk()) {
        return std::nullopt;
    }
    switch (type) {
    case PlayerType::Human:
        return std::nullopt;
    case PlayerType::CPURandom:
        return randomTarget(enemyBoard, generator);
    case PlayerType::CPUMethodical:
        return methodicalTarget(enemyBoard, generator);
    case PlayerType::CPUTactical:
        return tacticalTarget(enemyBoard, generator);
    default:
        throw std::logic_error("Invalid player type.");
    }
}