#include "Ship.h"
#include <stdexcept>
#include <utility>

Ship::Ship(std::string name, char symbol, int length)
    : name(std::move(name)), symbol(symbol), length(length) {
    if (this->name.empty()) {
        throw std::invalid_argument("Ship name cannot be empty.");
    }
    if (symbol == '~' || symbol == 'H' || symbol == 'M' || symbol == 'X') {
        throw std::invalid_argument("Cannot use a reserved symbol.");
    }
    if (length < 2 || length > 5) {
        throw std::invalid_argument("Invalid length of ship.");
    }
}
void Ship::setPosition(Coordinate position, Orientation orientation) {
    if (isPlaced()) {
        throw std::logic_error("Ship has already been placed.");
    }
    if (orientation != Orientation::Horizontal && orientation != Orientation::Vertical) {
        throw std::invalid_argument("Invalid ship orientation.");
    }
    if (position.row < 0 || position.column < 0 || position.row >= BOARD_SIZE || position.column >= BOARD_SIZE) {
        throw std::invalid_argument("Ship cannot be placed off the board.");
    }
    if ((orientation == Orientation::Horizontal ? position.column : position.row) + length > BOARD_SIZE) {
        throw std::invalid_argument("Ship doesn't fit on playing grid.");
    }
    startPosition = position;
    shipOrientation = orientation;
}
bool Ship::containsCoordinate(Coordinate position) const {
    if (!isPlaced()) {
        return false;
    }
    if (shipOrientation == Orientation::Horizontal) {
        return position.row == startPosition.row && position.column >= startPosition.column && position.column < startPosition.column + length;
    }
    else {
        return position.column == startPosition.column && position.row >= startPosition.row && position.row < startPosition.row + length;
    }
}
void Ship::registerHit() {
    if (!isPlaced()) {
        throw std::logic_error("Cannot hit a ship that hasn't been placed.");
    }
    if (!isSunk()) {
        hitsTaken++;
    }
}