#include "Player.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
    using Clock=std::chrono::steady_clock;
    constexpr int iterations=2000;
    std::mt19937 placementRng(42);
    std::vector<Board> fleets(iterations);
    for (auto& board : fleets)
        if (!board.randomPlacement(placementRng)) throw std::runtime_error("Placement failed");
    const PlayerType types[]={PlayerType::CPURandom,PlayerType::CPUMethodical,PlayerType::CPUTactical};
    const char* names[]={"Random","Methodical","Tactical"};
    for (int i=0;i<3;++i) {
        std::mt19937 rng(43);
        auto boards=fleets;
        Player cpu(types[i]);
        std::size_t shots=0;
        auto start=Clock::now();
        for (auto& board : boards) {
            while (!board.allShipsSunk()) {
                auto target=cpu.chooseTarget(board,rng);
                if (!target || board.receiveShot(*target)==ShotResult::Invalid)
                    throw std::runtime_error("Invalid CPU target");
                ++shots;
            }
        }
        double seconds=std::chrono::duration<double>(Clock::now()-start).count();
        std::cout << names[i] << ": " << seconds << " s, " << shots/seconds
                  << " shots/s, " << double(shots)/iterations << " shots/fleet\n";
    }
}
