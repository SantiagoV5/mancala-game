cmake_minimum_required(VERSION 3.16)
project(MancalaMotor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP)

# ─────────────────────────────────────────────────────────────────────────────
# Motor principal
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_engine
    src/main.cpp
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Pruebas del tablero
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_tests
    tests/test_board.cpp
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_tests PRIVATE OpenMP::OpenMP_CXX)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Pruebas del motor de búsqueda
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_search_tests
    tests/test_search.cpp
    src/search.cpp
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_search_tests PRIVATE OpenMP::OpenMP_CXX)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Benchmark del motor legado / experimental
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_bench
    bench/bench.cpp
    src/engine.cpp
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)
endif()

enable_testing()

add_test(NAME board_tests COMMAND mancala_tests)
add_test(NAME search_tests COMMAND mancala_search_tests)
add_test(NAME bench_smoke COMMAND mancala_bench --depth 1 --positions tests/suite.txt --repeats 1 --threads 1)