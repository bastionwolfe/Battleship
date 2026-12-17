#pragma once
#include "Ship.h"
#include "Types.h"
#include <array>
#include <random>

class Board {
public:
    Board() = default;
    bool isValidPlacement(int shipIndex, Coordinate position,Orientation orientation) const;
    bool placeShip(int shipIndex, Coordinate position,Orientation orientation);
    bool randomPlacement(std::mt19937& generator);
    bool isValidShot(Coordinate position) const;
    ShotResult receiveShot(Coordinate position);
    bool allShipsPlaced() const;
    bool allShipsSunk() const;
    char getCell(Coordinate position) const;
    char getVisibleCell(Coordinate position) const;
    const Ship& getShip(int shipIndex) const;

private:
    std::array<std::array<Cell, BOARD_SIZE>, BOARD_SIZE> grid{};
    std::array<Ship, NUM_SHIPS> fleet = {
        Ship("Carrier", 'C', 5),
        Ship("Battleship", 'B', 4),
        Ship("Cruiser", 'R', 3),
        Ship("Submarine", 'U', 3),
        Ship("Destroyer", 'D', 2)
    };
    bool isWithinBounds(Coordinate position) const;
    void markSunkShip(int shipIndex);
};