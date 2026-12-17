#pragma once


constexpr int BOARD_SIZE = 10;
constexpr int NUM_SHIPS = 5;
constexpr int NUM_PLAYERS = 2;
struct Coordinate {
    int row;
    int column;
};
enum class Orientation {
    Horizontal,
    Vertical
};
enum class PlayerType {
    Human,
    CPURandom,
    CPUMethodical,
    CPUTactical
};
enum class ShotResult {
    Invalid,
    Miss,
    Hit,
    Sunk
};
enum class CellState {
    Empty,
    Occupied,
    Miss,
    Hit,
    Sunk
};
struct Cell {
    CellState state = CellState::Empty;
    int shipIndex = -1;
};
enum class GameState {
    Setup,
    InProgress,
    Finished,
    Cancelled
};