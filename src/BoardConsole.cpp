#include "BoardConsole.h"
#include <iostream>
#include <limits>

namespace BoardConsole {
    void printBoard(const Board& board, bool hideShips) {
        std::cout << "  ";
        for (int column = 0; column < BOARD_SIZE; column++) {
            std::cout << column << " ";
        }
        std::cout << '\n';
        for (int row = 0; row < BOARD_SIZE; row++) {
            std::cout << row << " ";
            for (int column = 0; column < BOARD_SIZE; column++) {
                Coordinate position{ row, column };
                char cell = hideShips ? board.getVisibleCell(position) : board.getCell(position);
                std::cout << cell << " ";
            }
            std::cout << '\n';
        }
    }
}