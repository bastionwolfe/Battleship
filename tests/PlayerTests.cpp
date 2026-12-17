#include "Player.h"
#include <iostream>
#include <stdexcept>
#include <random>
#include <array>

namespace {
    int checks = 0;
    void check(bool condition, const char* message) {
        ++checks;
        if (!condition) throw std::runtime_error(message);
    }
    void fill(Board& board) {
        for (int i = 0; i < NUM_SHIPS; ++i)
            check(board.placeShip(i, { i, 0 }, Orientation::Horizontal), "Fixture placement failed");
    }
    void targetIs(std::optional<Coordinate> target, int row, int column) {
        check(target && target->row == row && target->column == column, "Unexpected target");
    }
    constexpr std::array<PlayerType, 3> cpuTypes = {
        PlayerType::CPURandom, PlayerType::CPUMethodical, PlayerType::CPUTactical
    };
    void testConstruction() {
        const Player human;
        check(human.getType() == PlayerType::Human, "Default type");
        check(human.getTypeName() == "Human", "Human name");
        check(human.getTotalShots() == 0 && human.getTotalHits() == 0 && human.getTotalMisses() == 0, "Initial statistics");
        check(!human.getBoard().allShipsPlaced(), "Initial board");
        const char* names[] = { "Random CPU", "Methodical CPU", "Tactical CPU" };
        for (std::size_t i = 0; i < cpuTypes.size(); ++i) {
            const Player cpu(cpuTypes[i]);
            check(cpu.getType() == cpuTypes[i] && cpu.getTypeName() == names[i], "CPU type/name");
        }
        bool rejected = false;
        try { Player invalid(static_cast<PlayerType>(99)); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "Invalid type accepted");
    }
    void testShots() {
        Player attacker, defender;
        check(attacker.fireAt(defender, { 0,0 }) == ShotResult::Invalid, "Setup shot");
        fill(attacker.getBoard()); fill(defender.getBoard());
        check(attacker.fireAt(attacker, { 0,0 }) == ShotResult::Invalid, "Self shot");
        check(attacker.getBoard().getCell({ 0,0 }) == 'C', "Self shot mutated board");
        check(attacker.fireAt(defender, { -1,0 }) == ShotResult::Invalid, "Out of bounds");
        check(attacker.fireAt(defender, { 9,9 }) == ShotResult::Miss, "Miss");
        check(attacker.fireAt(defender, { 9,9 }) == ShotResult::Invalid, "Repeated miss");
        check(attacker.fireAt(defender, { 4,0 }) == ShotResult::Hit, "Hit");
        check(attacker.fireAt(defender, { 4,0 }) == ShotResult::Invalid, "Repeated hit");
        check(attacker.fireAt(defender, { 4,1 }) == ShotResult::Sunk, "Sunk");
        check(attacker.fireAt(defender, { 4,1 }) == ShotResult::Invalid, "Repeated sunk shot");
        check(attacker.getTotalHits() == 2 && attacker.getTotalMisses() == 1 && attacker.getTotalShots() == 3, "Shot statistics");
        check(defender.getTotalShots() == 0, "Defender statistics changed");
    }
    void testTargetGuards() {
        std::mt19937 rng(42);
        Board empty, defeated; fill(defeated);
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c)
                if (defeated.isValidShot({ r,c })) defeated.receiveShot({ r,c });
        check(defeated.allShipsSunk(), "Defeated fixture");
        Board ready; fill(ready);
        check(!Player().chooseTarget(ready, rng), "Human chose target");
        for (auto type : cpuTypes) {
            Player cpu(type); fill(cpu.getBoard());
            check(!cpu.chooseTarget(cpu.getBoard(), rng), "Self target");
            check(!cpu.chooseTarget(empty, rng), "Setup target");
            check(!cpu.chooseTarget(defeated, rng), "Defeated target");
        }
    }
    void testRandom() {
        Board board; fill(board); board.receiveShot({ 0,0 });
        const Player cpu(PlayerType::CPURandom);
        std::mt19937 a(123), b(123);
        for (int i = 0; i < 200; ++i) {
            auto x = cpu.chooseTarget(board, a), y = cpu.chooseTarget(board, b);
            check(x && board.isValidShot(*x), "Random target invalid");
            targetIs(y, x->row, x->column);
        }
    }
    void testMethodical() {
        Board board; fill(board);
        const Player cpu(PlayerType::CPUMethodical); std::mt19937 rng(42);
        targetIs(cpu.chooseTarget(board, rng), 0, 0);
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c)
                if ((r + c) % 2 == 0) {
                    targetIs(cpu.chooseTarget(board, rng), r, c);
                    board.receiveShot({ r,c });
                }
        auto target = cpu.chooseTarget(board, rng);
        check(target && board.isValidShot(*target) && (target->row + target->column) % 2 == 1, "Checkerboard fallback");
    }
    void testTactical() {
        Board board; fill(board); std::mt19937 rng(42);
        const Player cpu(PlayerType::CPUTactical);
        targetIs(cpu.chooseTarget(board, rng), 0, 0);
        board.receiveShot({ 0,0 });
        targetIs(cpu.chooseTarget(board, rng), 1, 0);
        board.receiveShot({ 0,1 });
        targetIs(cpu.chooseTarget(board, rng), 0, 2);
        board.receiveShot({ 0,2 }); board.receiveShot({ 0,3 }); board.receiveShot({ 0,4 });
        targetIs(cpu.chooseTarget(board, rng), 0, 6);
        Board vertical;
        for (int i = 0; i < NUM_SHIPS; ++i)
            check(vertical.placeShip(i, { 0,i }, Orientation::Vertical), "Vertical fixture");
        vertical.receiveShot({ 0,0 }); vertical.receiveShot({ 1,0 });
        targetIs(cpu.chooseTarget(vertical, rng), 2, 0);
    }
    void testCompleteGames() {
        for (auto type : cpuTypes) for (unsigned seed = 0; seed < 100; ++seed) {
            std::mt19937 rng(seed); Player cpu(type), defender;
            check(defender.getBoard().randomPlacement(rng), "Random fleet placement");
            int hits = 0, misses = 0;
            while (!defender.getBoard().allShipsSunk()) {
                check(hits + misses < BOARD_SIZE * BOARD_SIZE, "Shot limit exceeded");
                auto target = cpu.chooseTarget(defender.getBoard(), rng);
                check(target && defender.getBoard().isValidShot(*target), "Invalid simulation target");
                auto result = cpu.fireAt(defender, *target);
                check(result != ShotResult::Invalid, "Invalid simulation shot");
                if (result == ShotResult::Miss) ++misses; else ++hits;
                check(cpu.getTotalHits() == hits && cpu.getTotalMisses() == misses && cpu.getTotalShots() == hits + misses, "Simulation statistics");
            }
            check(hits == 17, "Fleet hit count");
            check(!cpu.chooseTarget(defender.getBoard(), rng), "Target after victory");
            check(cpu.fireAt(defender, { 9,9 }) == ShotResult::Invalid, "Shot after victory");
            check(cpu.getTotalShots() == hits + misses, "Post-victory statistics");
        }
    }
}
int main() {
    struct Test { const char* name; void (*run)(); };
    const Test tests[] = { {"Construction",testConstruction},{"Shots and statistics",testShots},{"Target guards",testTargetGuards},{"Random CPU",testRandom},{"Methodical CPU",testMethodical},{"Tactical CPU",testTactical},{"Complete CPU attack simulations",testCompleteGames} };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.run(); std::cout << "PASS: " << test.name << '\n'; }
        catch (const std::exception& e) { ++failures; std::cerr << "FAIL: " << test.name << ": " << e.what() << '\n'; }
    }
    std::cout << checks << " checks; " << failures << " failed groups\n";
    return failures ? 1 : 0;
}
