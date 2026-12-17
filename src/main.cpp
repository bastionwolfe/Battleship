#include "Game.h"
#include "GameConsole.h"
#include <iostream>
#include <random>
#include <exception>


int main() {
    try {
        std::random_device randomDevice;
        std::mt19937 generator(randomDevice());
        std::uniform_int_distribution<int> difficulty(1, 3);
        PlayerType opponentType = static_cast<PlayerType>(difficulty(generator));
        Game game(opponentType, generator());
        GameConsole::run(game);
        return 0;
    }
    catch (const std::exception& exception) {
        std::cerr << "Fatal error: " << exception.what() << '\n';
        return 1;
    }
}