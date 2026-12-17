#include "Board.h"
#include <vector>
#include <random>
#include <stdexcept>
#include <utility>
#include <cstddef>

bool Board::isValidPlacement(int shipIndex, Coordinate position,
    Orientation orientation) const {
    if (shipIndex < 0 || shipIndex >= NUM_SHIPS) {
        return false;
    }
    if (orientation != Orientation::Horizontal && orientation != Orientation::Vertical) {
        return false;
    }
    if (fleet[shipIndex].isPlaced()) {
        return false;
    }
    if (!isWithinBounds(position)) {
        return false;
    }
    int length = fleet[shipIndex].getLength();
    if ((orientation == Orientation::Horizontal ? position.column : position.row) + length > BOARD_SIZE) {
        return false;
    }
    for (int i = 0; i < length; i++) {
        int targetRow = position.row;
        int targetColumn = position.column;
        if (orientation == Orientation::Horizontal) {
            targetColumn += i;
        }
        else {
            targetRow += i;
        }
        if (grid[targetRow][targetColumn].state != CellState::Empty) {
            return false;
        }
    }
    return true;
}
bool Board::placeShip(int shipIndex, Coordinate position,
    Orientation orientation) {
    if (!isValidPlacement(shipIndex, position, orientation)) {
        return false;
    }
    Ship& ship = fleet[shipIndex];
    int length = ship.getLength();
    ship.setPosition(position, orientation);

    for (int i = 0; i < length; i++) {
        int targetRow = position.row;
        int targetColumn = position.column;
        if (orientation == Orientation::Horizontal) {
            targetColumn += i;
        }
        else {
            targetRow += i;
        }
        grid[targetRow][targetColumn] = {
            CellState::Occupied,
            shipIndex
        };
    }
    return true;
}
bool Board::randomPlacement(std::mt19937& generator) {
    struct Placement {
        Coordinate position;
        Orientation orientation;
    };
    Board candidate = *this;
    for (int i = 0; i < NUM_SHIPS; i++) {
        if (candidate.fleet[i].isPlaced()) {
            continue;
        }
        std::vector<Placement> validPlacements;
        for (int row = 0; row < BOARD_SIZE; row++) {
            for (int column = 0; column < BOARD_SIZE; column++) {
                Coordinate position{ row, column };
                for (Orientation orientation : {Orientation::Horizontal, Orientation::Vertical}) {
                    if (candidate.isValidPlacement(i, position, orientation)) {
                        validPlacements.push_back({position, orientation});
                    }
                }
            }
        }
        if (validPlacements.empty()) {
            return false;
        }
        std::uniform_int_distribution<std::size_t> distribution(0, validPlacements.size() - 1);
        const Placement& selected = validPlacements[distribution(generator)];
        if (!candidate.placeShip(i, selected.position, selected.orientation)) {
            return false;
        }
    }
    *this = std::move(candidate);
    return true;
}
bool Board::isValidShot(Coordinate position) const {
    if (!allShipsPlaced() || allShipsSunk()) {
        return false;
    }
    if (!isWithinBounds(position)) {
        return false;
    }
    CellState state = grid[position.row][position.column].state;
    return state == CellState::Empty ||state == CellState::Occupied;
}
ShotResult Board::receiveShot(Coordinate position) {
    if (!isValidShot(position)) {
        return ShotResult::Invalid;
    }
    Cell& cell = grid[position.row][position.column];
    if (cell.state == CellState::Empty) {
        cell.state = CellState::Miss;
        return ShotResult::Miss;
    }
    if (cell.shipIndex < 0 || cell.shipIndex >= NUM_SHIPS) {
        throw std::logic_error("Occupied cell contains an invalid ship index.");
    }
    Ship& ship = fleet[cell.shipIndex];
    ship.registerHit();
    cell.state = CellState::Hit;
    if (ship.isSunk()) {
        markSunkShip(cell.shipIndex);
        return ShotResult::Sunk;
    }
    return ShotResult::Hit;
}
bool Board::allShipsPlaced() const {
    for (const auto& ship : fleet) {
        if (!ship.isPlaced()) {
            return false;
        }
    }
    return true;
}
bool Board::allShipsSunk() const {
    for (const auto& ship : fleet) {
        if (!ship.isSunk()) {
            return false;
        }
    }
    return true;
}
char Board::getCell(Coordinate position) const {
    if (!isWithinBounds(position)) {
        throw std::out_of_range("Coordinate is outside the board.");
    }
    const Cell& cell = grid[position.row][position.column];
    switch (cell.state) {
    case CellState::Empty:
        return '~';
    case CellState::Occupied:
        return getShip(cell.shipIndex).getSymbol();
    case CellState::Miss:
        return 'M';

    case CellState::Hit:
        return 'H';

    case CellState::Sunk:
        return 'X';
    }
    throw std::logic_error("Invalid cell state.");
}

char Board::getVisibleCell(Coordinate position) const {
    if (!isWithinBounds(position)) {
        return '\0';
    }
    const Cell& cell = grid[position.row][position.column];
    if (cell.state == CellState::Occupied) {
        return '~';
    }
    return getCell(position);
}

const Ship& Board::getShip(int shipIndex) const {
    if (shipIndex < 0 || shipIndex >= NUM_SHIPS) {
        throw std::out_of_range("Invalid ship index.");
    }
    return fleet[shipIndex];
}

bool Board::isWithinBounds(Coordinate position) const {
    return position.row >= 0 &&
        position.row < BOARD_SIZE &&
        position.column >= 0 &&
        position.column < BOARD_SIZE;
}

void Board::markSunkShip(int shipIndex) {
    const Ship& ship = fleet[shipIndex];
    Coordinate position = ship.getPosition();
    Orientation orientation = ship.getOrientation();
    int length = ship.getLength();
    for (int i = 0; i < length; i++) {
        int targetRow = position.row;
        int targetColumn = position.column;
        if (orientation == Orientation::Horizontal) {
            targetColumn += i;
        }
        else {
            targetRow += i;
        }
        grid[targetRow][targetColumn].state = CellState::Sunk;
    }
}