#pragma once
#include <string>
#include "Types.h"

class Ship {
public:
    Ship(std::string name, char symbol, int length);
    void setPosition(Coordinate position, Orientation orientation);
    bool containsCoordinate(Coordinate position) const;
    void registerHit();
    const std::string& getName() const {
        return name;
    }
    char getSymbol() const {
        return symbol;
    }
    int getLength() const {
        return length;
    }
    bool isPlaced() const {
        return startPosition.row >= 0 && startPosition.column >= 0;
    }
    bool isSunk() const {
        return hitsTaken >= length;
    }
    Coordinate getPosition() const {
        return startPosition;
    }
    Orientation getOrientation() const {
        return shipOrientation;
    }
private:
    std::string name;
    char symbol;
    int length;
    Coordinate startPosition{ -1, -1 };
    Orientation shipOrientation = Orientation::Horizontal;
    int hitsTaken = 0;
};