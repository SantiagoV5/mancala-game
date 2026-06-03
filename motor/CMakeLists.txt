cmake_minimum_required(VERSION 3.16)
project(MancalaMotor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

# Fuentes comunes del motor
set(MOTOR_SOURCES
    src/board.cpp
    src/engine.cpp
)

# Benchmark standalone
add_executable(mancala_bench
    src/bench.cpp
    ${MOTOR_SOURCES}
)
target_include_directories(mancala_bench PRIVATE src)
target_link_libraries(mancala_bench OpenMP::OpenMP_CXX)

# Tests
add_executable(test_board
    tests/test_board.cpp
    ${MOTOR_SOURCES}
)
target_include_directories(test_board PRIVATE src)
target_link_libraries(test_board OpenMP::OpenMP_CXX)
