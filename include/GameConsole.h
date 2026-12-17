#pragma once

#include "Game.h"


namespace GameConsole {
    void run(Game& game);
    bool setup(Game& game);
    bool manualPlacement(Game& game, int playerIndex);
    void displayBoards(const Game& game);
    bool humanTurn(Game& game);
    bool computerTurn(Game& game);
    void displayShotResult(ShotResult result);
    void displayStatistics(const Game& game);
    void displayWinner(const Game& game);
}