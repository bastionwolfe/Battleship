# Battleship

A console-based Battleship game written in C++17, featuring three computer opponent strategies, modular gameplay systems, and automated tests.

Originally developed as a college programming project, this application was refactored to improve encapsulation, reliability, testability, and separation of responsibilities.

## Features

- Classic Battleship gameplay on a 10 × 10 board with five ships per player.
- Manual player fleet placement and randomized computer fleet placement.
- Three computer opponent strategies, with difficulty selected randomly at launch.
- Ship collision and boundary validation during placement.
- Shot validation, damage tracking, ship sinking, and victory detection.
- Round tracking and player statistics.
- Seedable random number generation for reproducible testing.
- Console-independent gameplay logic.

## Computer Opponents

| Strategy | Behavior |
| --- | --- |
| Random | Uniformly selects an available target. |
| Methodical | Searches a checkerboard pattern before falling back to random targeting. |
| Tactical | Extends consecutive hits, investigates adjacent cells, and falls back to methodical targeting. |

The targeting strategies use visible shot information rather than hidden ship positions. Target selection returns `std::optional<Coordinate>` to represent the absence of a valid target.

## Architecture

| Component | Responsibility |
| --- | --- |
| `Ship` | Ship placement, geometry, damage, and sinking state. |
| `Board` | Grid state, fleet placement, shot validation, and collision detection. |
| `Player` | Player statistics, shot processing, and computer targeting strategies. |
| `Game` | Game lifecycle, turn order, round tracking, random number generation, and victory detection. |
| `BoardConsole` | Board presentation. |
| `GameConsole` | Interactive setup, input handling, gameplay presentation, and console game loop. |

The gameplay classes are compiled into a static library (`BattleshipCore`) shared by the console executable, automated tests, and benchmarks. This allows gameplay logic to be tested without interactive input.

## Project Structure

```text
Battleship/
├── include/          # Public headers and shared types
├── src/              # Gameplay and console implementations
├── tests/            # Standalone automated test suites
├── Benchmarks/       # Standalone performance benchmarks
├── CMakeLists.txt    # Build, test, and benchmark configuration
├── .gitignore
└── README.md
```

## Building

### Requirements

- A C++17-compatible compiler (MSVC, GCC, or Clang)
- CMake 3.20 or newer (for the commands below)

From the repository root:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
```

### Running

Windows (Visual Studio generator):

```powershell
.\build\Debug\Battleship.exe
```

Linux or macOS (single-configuration generator):

```sh
./build/Battleship
```

Executable locations may vary depending on the CMake generator.

## How to Play

1. Place each ship by entering its starting row, column, and orientation (`H` or `V`). Coordinates range from 0 to 9.
2. Enter a target row and column on each turn.
3. Use the displayed shot results to locate and sink the opposing fleet.
4. Destroy all five opposing ships to win.

| Symbol | Meaning |
| --- | --- |
| `~` | Water or hidden cell |
| `C` | Carrier |
| `B` | Battleship |
| `R` | Cruiser |
| `U` | Submarine |
| `D` | Destroyer |
| `M` | Miss |
| `H` | Hit |
| `X` | Sunk ship |

## Automated Testing

Run the registered test suites using CTest:

```sh
ctest --test-dir build -C Debug --output-on-failure
```

The project includes four standalone test suites:

- `ShipTests`: ship behavior and placement geometry.
- `BoardTests`: fleet placement, shot processing, and board state.
- `PlayerTests`: player statistics and computer targeting.
- `GameTests`: game lifecycle, turn processing, and victory conditions.

## Performance Benchmarks

Three standalone benchmarks measure fleet placement, shot processing, CPU targeting, and complete headless games. They use `std::chrono::steady_clock` and fixed random seeds, with no external benchmarking dependencies.

Build in Release mode:

```sh
cmake -S . -B build -DBUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Windows (Visual Studio generator):

```powershell
.\build\Release\BoardBenchmarks.exe
.\build\Release\PlayerBenchmarks.exe
.\build\Release\GameBenchmarks.exe
```

Linux or macOS (single-configuration generator):

```sh
./build/BoardBenchmarks
./build/PlayerBenchmarks
./build/GameBenchmarks
```

Benchmarks are enabled by default and can be disabled with `-DBUILD_BENCHMARKS=OFF`. They are not registered as CTest correctness tests.

### Example results

Single Release-build run on a Linux environment with an Intel Xeon Platinum 8573C and GCC 14.2.0. All four automated test suites also passed in this build.

`BoardBenchmarks` processed 10,000 fleet placements at approximately 127,782 fleets/s and 950,167 shots at approximately 69.9 million shots/s.

| CPU strategy | Average shots to sink a fleet | Complete games/s | Wins against random opponent |
| --- | ---: | ---: | ---: |
| Random | 95.63 | 3,903 | 43.45% |
| Methodical | 95.51 | 4,569 | 43.95% |
| Tactical | 54.83 | 6,163 | 99.95% |

The targeting benchmark uses 2,000 identical starting fleet layouts per strategy and measures target selection together with shot processing. The game benchmark runs 2,000 games per strategy, including fleet setup, against a random-targeting opponent that always goes first.

Tactical targeting required approximately 42.7% fewer shots than random targeting. Checkerboard searching alone produced little improvement in total shots because it does not prioritize finishing discovered ships.

These are illustrative single-run measurements, not statistically rigorous performance estimates. Throughput depends on hardware, compiler, optimization settings, and system load. Fixed seeds support repeatability within the same standard library implementation; results may differ across implementations. Win rates describe the simulated matchup, not performance against human players.

## Engineering Decisions

- **Encapsulation:** Private state and validated public interfaces help maintain gameplay invariants.
- **Separation of concerns:** Console interaction is separated from gameplay logic.
- **Modern C++:** Scoped enumerations, `std::array`, `std::optional`, and standard random number facilities replace less expressive legacy interfaces.
- **Bounded target selection:** Computer opponents enumerate or search available targets instead of relying on potentially unbounded random retries.
- **Reproducibility:** Explicit random seeds support deterministic testing within the same implementation.
- **Build organization:** CMake manages the application, shared gameplay library, compiler warnings, test registration, and optional benchmark targets.

## Project Scope

This project focuses on C++ fundamentals, software architecture, defensive programming, automated testing, and performance measurement. It intentionally retains a console interface and heuristic computer opponents rather than introducing graphics, networking, or external dependencies.
