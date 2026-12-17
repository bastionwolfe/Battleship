#include "Game.h"
#include <chrono>
#include <iostream>
#include <stdexcept>

int main() {
    using Clock=std::chrono::steady_clock;
    constexpr int iterations=2000;
    const PlayerType types[]={PlayerType::CPURandom,PlayerType::CPUMethodical,PlayerType::CPUTactical};
    const char* names[]={"Random","Methodical","Tactical"};
    for (int i=0;i<3;++i) {
        std::size_t shots=0;
        int cpuWins=0;
        Player humanProxy(PlayerType::CPURandom);
        auto start=Clock::now();
        for (int seed=0;seed<iterations;++seed) {
            Game game(types[i],seed);
            std::mt19937 rng(seed+10000);
            if (!game.randomPlacement(0)||!game.randomPlacement(1)||!game.start())
                throw std::runtime_error("Setup failed");
            int turns=0;
            while (game.getState()==GameState::InProgress) {
                auto target=game.getCurrentTurn()==0
                    ? humanProxy.chooseTarget(game.getPlayer(1).getBoard(),rng)
                    : game.chooseComputerTarget();
                if (!target||game.fireAt(*target)==ShotResult::Invalid||++turns>2*BOARD_SIZE*BOARD_SIZE)
                    throw std::runtime_error("Invalid game progression");
            }
            if (game.getState()!=GameState::Finished||!game.getWinner()) throw std::runtime_error("No winner");
            cpuWins+=(*game.getWinner()==1);
            shots+=turns;
        }
        double seconds=std::chrono::duration<double>(Clock::now()-start).count();
        std::cout << names[i] << ": " << seconds << " s, " << iterations/seconds
                  << " games/s, " << double(shots)/iterations << " shots/game, CPU wins "
                  << cpuWins << '/' << iterations << '\n';
    }
}
