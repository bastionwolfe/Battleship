cmake_minimum_required(VERSION 3.20)

project(Battleship VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4
            /permissive-
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()
endfunction()

add_library(BattleshipCore STATIC
    src/Ship.cpp
    src/Board.cpp
    src/Player.cpp
    src/Game.cpp
)

target_include_directories(BattleshipCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

enable_warnings(BattleshipCore)

add_executable(Battleship
    src/main.cpp
    src/BoardConsole.cpp
    src/GameConsole.cpp
)

target_link_libraries(Battleship PRIVATE
    BattleshipCore
)

enable_warnings(Battleship)

include(CTest)

if(BUILD_TESTING)
    foreach(test_name
        ShipTests
        BoardTests
        PlayerTests
        GameTests
    )
        add_executable(${test_name}
            tests/${test_name}.cpp
        )

        target_link_libraries(${test_name} PRIVATE
            BattleshipCore
        )

        enable_warnings(${test_name})

        add_test(
            NAME ${test_name}
            COMMAND ${test_name}
        )
    endforeach()
endif()

option(BUILD_BENCHMARKS
    "Build standalone performance benchmarks"
    ON
)

if(BUILD_BENCHMARKS)
    foreach(benchmark_name
        BoardBenchmarks
        PlayerBenchmarks
        GameBenchmarks
    )
        add_executable(${benchmark_name}
            Benchmarks/${benchmark_name}.cpp
        )

        target_link_libraries(${benchmark_name} PRIVATE
            BattleshipCore
        )

        enable_warnings(${benchmark_name})
    endforeach()
endif()