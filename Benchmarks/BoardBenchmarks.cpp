#include "Board.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
    using Clock = std::chrono::steady_clock;
    constexpr int iterations = 10000;
    std::mt19937 rng(42);
    std::vector<Board> boards(iterations);
    auto start = Clock::now();
    for (auto& board : boards)
        if (!board.randomPlacement(rng)) throw std::runtime_error("Placement failed");
    double seconds = std::chrono::duration<double>(Clock::now()-start).count();
    std::cout << "Fleet placement: " << seconds << " s, " << iterations/seconds << " fleets/s\n";
    std::vector<Coordinate> targets;
    for (int r=0; r<BOARD_SIZE; ++r)
        for (int c=0; c<BOARD_SIZE; ++c) targets.push_back({r,c});
    std::shuffle(targets.begin(), targets.end(), rng);
    std::size_t shots=0;
    start=Clock::now();
    for (auto& board : boards) {
        for (auto target : targets) {
            if (board.receiveShot(target)==ShotResult::Invalid) throw std::runtime_error("Invalid shot");
            ++shots;
            if (board.allShipsSunk()) break;
        }
        if (!board.allShipsSunk()) throw std::runtime_error("Fleet survived");
    }
    seconds=std::chrono::duration<double>(Clock::now()-start).count();
    std::cout << "Shot processing: " << shots << " shots, " << seconds << " s, " << shots/seconds << " shots/s\n";
}
