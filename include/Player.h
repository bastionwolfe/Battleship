#pragma once
#include "Board.h"
#include "Types.h"
#include <string>
#include <optional>
#include <random>


class Player {
public:
    explicit Player(PlayerType type = PlayerType::Human);
    PlayerType getType() const {
        return type;
    }
    std::string getTypeName() const;
    int getTotalHits() const {
        return totalHits;
    }
    int getTotalMisses() const {
        return totalMisses;
    }
    int getTotalShots() const {
        return totalHits + totalMisses;
    }
    const Board& getBoard() const {
        return board;
    }
    Board& getBoard() {
        return board;
    }
    ShotResult fireAt(Player& opponent, Coordinate position);
    std::optional<Coordinate> chooseTarget(const Board& enemyBoard, std::mt19937& generator) const;
private:
    PlayerType type;
    Board board;
    int totalHits = 0;
    int totalMisses = 0;
    std::optional<Coordinate> randomTarget(const Board& enemyBoard, std::mt19937& generator) const;
    std::optional<Coordinate> methodicalTarget(const Board& enemyBoard, std::mt19937& generator) const;
    std::optional<Coordinate> tacticalTarget(const Board& enemyBoard, std::mt19937& generator) const;
};