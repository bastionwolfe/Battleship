#include "../include/Ship.h"
#include <iostream>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <typeinfo>

namespace {

    void require(bool condition, const char* message) {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    // invalid_argument derives from logic_error, so check the exact type.
    template <typename Expected, typename Function>
    void expectException(Function action, const char* message) {
        try {
            action();
        }
        catch (const Expected& error) {
            require(typeid(error) == typeid(Expected), message);
            return;
        }
        catch (...) {
            throw std::runtime_error(message);
        }
        throw std::runtime_error(message);
    }

    void testConstruction() {
        for (int length = 2; length <= 5; ++length) {
            Ship ship("Test ship", 'T', length);
            require(ship.getName() == "Test ship", "Incorrect name");
            require(ship.getSymbol() == 'T', "Incorrect symbol");
            require(ship.getLength() == length, "Incorrect length");
            require(!ship.isPlaced(), "New ship should be unplaced");
            require(!ship.isSunk(), "New ship should not be sunk");
        }
        expectException<std::invalid_argument>([] { Ship ship("", 'T', 3); },
            "Empty name should be rejected");
        for (char symbol : {'~', 'H', 'M', 'X'}) {
            expectException<std::invalid_argument>([symbol] { Ship ship("Test", symbol, 3); },
                "Reserved symbol should be rejected");
        }
        for (int length : {-1, 0, 1, 6, std::numeric_limits<int>::max()}) {
            expectException<std::invalid_argument>([length] { Ship ship("Test", 'T', length); },
                "Invalid length should be rejected");
        }
    }

    void testUnplacedShip() {
        Ship ship("Test", 'T', 3);
        for (int row = -1; row <= BOARD_SIZE; ++row) {
            for (int column = -1; column <= BOARD_SIZE; ++column) {
                require(!ship.containsCoordinate({ row, column }),
                    "Unplaced ship must not contain coordinates");
            }
        }
        expectException<std::logic_error>([&] { ship.registerHit(); },
            "Hitting an unplaced ship should throw logic_error");
        ship.setPosition({ 0, 0 }, Orientation::Horizontal);
        ship.registerHit();
        ship.registerHit();
        require(!ship.isSunk(), "Rejected hit must not count as damage");
        ship.registerHit();
        require(ship.isSunk(), "Ship must sink after three legal hits");
    }

    void testInvalidPositions() {
        const int low = std::numeric_limits<int>::min();
        const int high = std::numeric_limits<int>::max();
        const Coordinate invalidStarts[] = {
            {-1, 0}, {0, -1}, {BOARD_SIZE, 0}, {0, BOARD_SIZE},
            {low, 0}, {0, low}, {high, 0}, {0, high}
        };
        Ship ship("Test", 'T', 3);
        for (Coordinate position : invalidStarts) {
            for (Orientation orientation : {Orientation::Horizontal, Orientation::Vertical}) {
                expectException<std::invalid_argument>([&] { ship.setPosition(position, orientation); },
                    "Out-of-bounds starting position should be rejected");
                require(!ship.isPlaced(), "Rejected position must not place ship");
            }
        }
        expectException<std::invalid_argument>([&] {
            ship.setPosition({ 0, 0 }, static_cast<Orientation>(99));
            }, "Invalid orientation should be rejected");
        require(!ship.isPlaced(), "Rejected orientation must not place ship");
        ship.setPosition({ 0, 0 }, Orientation::Vertical);
        require(ship.containsCoordinate({ 2, 0 }), "Valid placement after rejection should work");
    }

    void testAllPlacementsAndContainment() {
        // Check every in-board starting cell, both orientations, and all lengths.
        // Independent oracle: enumerate occupied cells rather than repeat Ship's range formula.
        for (int length = 2; length <= 5; ++length) {
            for (Orientation orientation : {Orientation::Horizontal, Orientation::Vertical}) {
                const bool horizontal = orientation == Orientation::Horizontal;
                for (int row = 0; row < BOARD_SIZE; ++row) {
                    for (int column = 0; column < BOARD_SIZE; ++column) {
                        Ship ship("Test", 'T', length);
                        bool fits = true;
                        for (int offset = 0; offset < length; ++offset) {
                            const int occupiedRow = row + (horizontal ? 0 : offset);
                            const int occupiedColumn = column + (horizontal ? offset : 0);
                            if (occupiedRow >= BOARD_SIZE || occupiedColumn >= BOARD_SIZE) {
                                fits = false;
                            }
                        }
                        if (!fits) {
                            expectException<std::invalid_argument>([&] {
                                ship.setPosition({ row, column }, orientation);
                                }, "Ship extending beyond board should be rejected");
                            require(!ship.isPlaced(), "Rejected placement must leave ship unplaced");
                            continue;
                        }
                        ship.setPosition({ row, column }, orientation);
                        require(ship.isPlaced(), "Valid placement should succeed");
                        for (int queryRow = -1; queryRow <= BOARD_SIZE; ++queryRow) {
                            for (int queryColumn = -1; queryColumn <= BOARD_SIZE; ++queryColumn) {
                                bool expected = false;
                                for (int offset = 0; offset < length; ++offset) {
                                    if (queryRow == row + (horizontal ? 0 : offset) &&
                                        queryColumn == column + (horizontal ? offset : 0)) {
                                        expected = true;
                                        break;
                                    }
                                }
                                require(ship.containsCoordinate({ queryRow, queryColumn }) == expected,
                                    "Containment disagrees with occupied cells");
                            }
                        }
                    }
                }
            }
        }
    }

    void testRepeatedPlacement() {
        Ship ship("Test", 'T', 3);
        ship.setPosition({ 2, 3 }, Orientation::Horizontal);
        ship.registerHit();
        expectException<std::logic_error>([&] {
            ship.setPosition({ 7, 7 }, Orientation::Vertical);
            }, "Repeated placement should throw logic_error");
        require(ship.isPlaced(), "Rejected relocation must preserve placement");
        require(ship.containsCoordinate({ 2, 3 }) && ship.containsCoordinate({ 2, 5 }),
            "Rejected relocation must preserve original coordinates");
        require(!ship.containsCoordinate({ 7, 7 }) && !ship.containsCoordinate({ 3, 3 }),
            "Rejected relocation must preserve original orientation");
        ship.registerHit();
        require(!ship.isSunk(), "Rejected relocation must preserve damage");
        ship.registerHit();
        require(ship.isSunk(), "Rejected relocation must not reset damage");
    }

    void testDamage() {
        for (int length = 2; length <= 5; ++length) {
            Ship ship("Test", 'T', length);
            ship.setPosition({ 0, 0 }, Orientation::Vertical);
            for (int hit = 1; hit <= length; ++hit) {
                ship.registerHit();
                require(ship.isSunk() == (hit == length), "Incorrect sinking threshold");
            }
            for (int hit = 0; hit < 10; ++hit) {
                ship.registerHit();
                require(ship.isSunk(), "Extra hits must leave ship sunk");
            }
            require(ship.isPlaced() && ship.containsCoordinate({ length - 1, 0 }),
                "Sinking must not erase ship placement");
        }
    }

} // namespace

int main() {
    const struct Test {
        const char* name;
        void (*run)();
    } tests[] = {
        {"Construction and invalid arguments", testConstruction},
        {"Unplaced ship behavior", testUnplacedShip},
        {"Invalid coordinates and orientation", testInvalidPositions},
        {"All placements and coordinate containment", testAllPlacementsAndContainment},
        {"Repeated placement and state preservation", testRepeatedPlacement},
        {"Damage and sinking", testDamage}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            std::cout << "[PASS] " << test.name << '\n';
        }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
        }
        catch (...) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << ": unexpected exception\n";
        }
    }
    std::cout << (failures == 0 ? "All Ship tests passed.\n" : "Ship tests failed.\n");
    return failures == 0 ? 0 : 1;
}
