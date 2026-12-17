#include "Board.h"
#include <iostream>
#include <stdexcept>
#include <random>
#include <string>
#include <exception>

namespace {
    int checks = 0;
    void check(bool condition, const char* message) {
        ++checks;
        if (!condition) throw std::runtime_error(message);
    }
    template<class F>
    void expectOutOfRange(F action) {
        try { action(); }
        catch (const std::out_of_range&) { check(true, "Expected exception"); return; }
        check(false, "Expected std::out_of_range");
    }
    void fillBoard(Board& board) {
        for (int i = 0; i < NUM_SHIPS; ++i)
            check(board.placeShip(i, { i, 0 }, Orientation::Horizontal), "Fixture placement failed");
    }
    void testInitialization() {
        Board board;
        check(!board.allShipsPlaced(), "New board is already placed");
        check(!board.allShipsSunk(), "New board is already sunk");
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) {
                check(board.getCell({ r,c }) == '~', "New cell is not empty");
                check(board.getVisibleCell({ r,c }) == '~', "New visible cell is not empty");
                check(!board.isValidShot({ r,c }), "Shot allowed during setup");
            }
        for (int i = 0; i < NUM_SHIPS; ++i)
            check(!board.getShip(i).isPlaced(), "Ship already placed");
        check(board.receiveShot({ 0,0 }) == ShotResult::Invalid, "Setup shot accepted");
        check(board.getCell({ 0,0 }) == '~', "Invalid shot mutated board");
    }
    void testBounds() {
        Board board;
        for (Coordinate p : {Coordinate{ -1,0 }, Coordinate{ 0,-1 }, Coordinate{ BOARD_SIZE,0 }, Coordinate{ 0,BOARD_SIZE }}) {
            expectOutOfRange([&] { board.getCell(p); });
            check(board.getVisibleCell(p) == '\0', "Invalid visible coordinate accepted");
            check(!board.placeShip(0, p, Orientation::Horizontal), "Out-of-bounds placement accepted");
        }
        for (int i : {-1, NUM_SHIPS}) {
            expectOutOfRange([&] { board.getShip(i); });
            check(!board.placeShip(i, { 0,0 }, Orientation::Horizontal), "Invalid ship index accepted");
        }
        check(!board.placeShip(0, { 0,0 }, static_cast<Orientation>(99)), "Invalid orientation accepted");
    }
    void testPlacement() {
        Board board;
        check(!board.placeShip(0, { 0,BOARD_SIZE - 4 }, Orientation::Horizontal), "Horizontal overflow accepted");
        check(!board.placeShip(0, { BOARD_SIZE - 4,0 }, Orientation::Vertical), "Vertical overflow accepted");
        check(board.placeShip(0, { 0,BOARD_SIZE - 5 }, Orientation::Horizontal), "Exact horizontal edge rejected");
        check(board.placeShip(1, { BOARD_SIZE - 4,0 }, Orientation::Vertical), "Exact vertical edge rejected");
        check(!board.placeShip(2, { 0,BOARD_SIZE - 5 }, Orientation::Vertical), "Overlap accepted");
        check(!board.getShip(2).isPlaced(), "Rejected placement changed ship");
        check(!board.placeShip(0, { 1,0 }, Orientation::Horizontal), "Ship relocated");
        for (int c = BOARD_SIZE - 5; c < BOARD_SIZE; ++c) {
            check(board.getCell({ 0,c }) == 'C', "Horizontal cell incorrect");
            check(board.getVisibleCell({ 0,c }) == '~', "Hidden ship exposed");
        }
        for (int r = BOARD_SIZE - 4; r < BOARD_SIZE; ++r)
            check(board.getCell({ r,0 }) == 'B', "Vertical cell incorrect");
        check(board.getCell({ 1,0 }) == '~', "Rejected placement changed grid");
        check(board.receiveShot({ 0,BOARD_SIZE - 5 }) == ShotResult::Invalid, "Partial setup shot accepted");
    }
    void testShotsAndLifecycle() {
        Board board;
        fillBoard(board);
        check(board.allShipsPlaced(), "Full fleet not recognized");
        check(!board.placeShip(0, { 9,0 }, Orientation::Horizontal), "Active placement accepted");
        check(board.receiveShot({ -1,0 }) == ShotResult::Invalid, "Negative shot accepted");
        check(board.receiveShot({ 0,BOARD_SIZE }) == ShotResult::Invalid, "Overflow shot accepted");
        check(board.isValidShot({ 9,9 }), "Valid water shot rejected");
        check(board.receiveShot({ 9,9 }) == ShotResult::Miss, "Water shot not a miss");
        check(board.getCell({ 9,9 }) == 'M' && board.getVisibleCell({ 9,9 }) == 'M', "Miss not recorded");
        check(!board.isValidShot({ 9,9 }), "Repeated miss valid");
        check(board.receiveShot({ 9,9 }) == ShotResult::Invalid, "Repeated miss accepted");
        for (int i = 0; i < NUM_SHIPS; ++i) {
            int length = board.getShip(i).getLength();
            for (int c = 0; c < length; ++c) {
                const bool last = c == length - 1;
                check(board.receiveShot({ i,c }) == (last ? ShotResult::Sunk : ShotResult::Hit), "Wrong shot result");
                check(board.getVisibleCell({ i,c }) == (last ? 'X' : 'H'), "Wrong visible hit state");
                check(board.receiveShot({ i,c }) == ShotResult::Invalid, "Repeated hit accepted");
                check(board.getShip(i).isSunk() == last, "Incorrect ship sunk state");
            }
            for (int c = 0; c < length; ++c)
                check(board.getCell({ i,c }) == 'X' && board.getVisibleCell({ i,c }) == 'X', "Sunk cell not marked");
            check(board.allShipsSunk() == (i == NUM_SHIPS - 1), "Incorrect fleet sunk state");
        }
        check(!board.isValidShot({ 9,8 }), "Finished board allows shots");
        check(board.receiveShot({ 9,8 }) == ShotResult::Invalid, "Finished shot accepted");
        check(board.getCell({ 9,8 }) == '~', "Finished shot mutated board");
    }
    void verifyLayout(const Board& board) {
        check(board.allShipsPlaced(), "Random fleet incomplete");
        int occupied = 0, expected = 0;
        for (int i = 0; i < NUM_SHIPS; ++i) {
            const Ship& ship = board.getShip(i);
            expected += ship.getLength();
            int count = 0;
            for (int r = 0; r < BOARD_SIZE; ++r)
                for (int c = 0; c < BOARD_SIZE; ++c) {
                    bool belongs = ship.containsCoordinate({ r,c });
                    bool matches = board.getCell({ r,c }) == ship.getSymbol();
                    check(belongs == matches, "Ship geometry and grid disagree");
                    if (matches) ++count;
                }
            check(count == ship.getLength(), "Wrong ship cell count");
        }
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (board.getCell({ r,c }) != '~') ++occupied;
                check(board.getVisibleCell({ r,c }) == '~', "Random ship exposed");
            }
        check(occupied == expected, "Fleet cell count incorrect");
    }
    void testVerticalSinking() {
        Board board;
        check(board.placeShip(0, { 5,9 }, Orientation::Vertical), "Vertical fixture failed");
        for (int i = 1; i < NUM_SHIPS; ++i)
            check(board.placeShip(i, { i,0 }, Orientation::Horizontal), "Fixture failed");
        for (int r = 9; r >= 5; --r)
            check(board.receiveShot({ r,9 }) == (r == 5 ? ShotResult::Sunk : ShotResult::Hit), "Vertical shot result incorrect");
        for (int r = 5; r <= 9; ++r)
            check(board.getCell({ r,9 }) == 'X', "Vertical sunk marking incorrect");
        check(board.getCell({ 4,9 }) == '~', "Sinking changed adjacent water");
        check(!board.allShipsSunk(), "One sunk ship ended game");
    }
    void testRandomPlacement() {
        for (unsigned seed = 0; seed < 200; ++seed) {
            Board board;
            std::mt19937 generator(seed);
            check(board.randomPlacement(generator), "Random placement failed for tested seed");
            verifyLayout(board);
        }
        Board a, b;
        std::mt19937 ga(42), gb(42);
        check(a.randomPlacement(ga) && b.randomPlacement(gb), "Seeded placement failed");
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c)
                check(a.getCell({ r,c }) == b.getCell({ r,c }), "Same seed produced different layouts");
        Board partial;
        check(partial.placeShip(0, { 0,0 }, Orientation::Horizontal), "Partial fixture failed");
        check(partial.randomPlacement(ga), "Partial random placement failed");
        verifyLayout(partial);
        for (int c = 0; c < 5; ++c)
            check(partial.getCell({ 0,c }) == 'C', "Existing ship moved");
        check(partial.randomPlacement(ga), "Repeated random placement failed");
        verifyLayout(partial);
    }
}
int main() {
    struct Test { const char* name; void (*run)(); };
    const Test tests[] = {
        {"Initialization", testInitialization}, {"Bounds", testBounds},
        {"Placement", testPlacement}, {"Shots and lifecycle", testShotsAndLifecycle},
        {"Vertical sinking", testVerticalSinking}, {"Random placement", testRandomPlacement}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.run(); std::cout << "[PASS] " << test.name << '\n'; }
        catch (const std::exception& e) {
            ++failures; std::cerr << "[FAIL] " << test.name << ": " << e.what() << '\n';
        }
    }
    std::cout << checks << " checks executed; " << failures << " test groups failed.\n";
    return failures == 0 ? 0 : 1;
}
