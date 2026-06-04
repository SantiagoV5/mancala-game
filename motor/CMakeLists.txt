cmake_minimum_required(VERSION 3.16)
project(MancalaMotor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================================================================
# OpenMP
# ============================================================================

find_package(OpenMP)

if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP encontrado: ${OpenMP_CXX_FLAGS}")
else()
    message(WARNING "OpenMP NO encontrado. El motor se compilara en modo secuencial.")
endif()

# ============================================================================
# Motor principal  (board.h + engine.h → usa el mismo tablero que bench)
# ============================================================================

add_executable(mancala_engine
    src/main.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_engine PRIVATE src)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
endif()

# ============================================================================
# Tests del tablero  (board.hpp / kalah namespace — header-only)
# No necesita board.cpp ni engine.cpp porque board.hpp es auto-contenido.
# ============================================================================

add_executable(mancala_tests
    tests/test_board.cpp
)

target_include_directories(mancala_tests PRIVATE src)

# ============================================================================
# Tests del buscador  (search.hpp / search.cpp + board.hpp, kalah namespace)
# ============================================================================

add_executable(mancala_search_tests
    tests/test_search.cpp
    src/search.cpp
)

target_include_directories(mancala_search_tests PRIVATE src)

# ============================================================================
# Benchmark  (board.h + engine.h — mismo tablero que el motor principal)
# ============================================================================

add_executable(mancala_bench
    bench/bench.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_bench PRIVATE src)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_bench    PRIVATE OpenMP::OpenMP_CXX)
    target_link_libraries(mancala_engine   PRIVATE OpenMP::OpenMP_CXX)
endif()

# ============================================================================
# CTest
# ============================================================================

enable_testing()
add_test(NAME board_tests  COMMAND mancala_tests)
add_test(NAME search_tests COMMAND mancala_search_tests)
