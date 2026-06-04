cmake_minimum_required(VERSION 3.16)
project(MancalaMotor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenMP es opcional en esta versión base; se activará cuando se implemente
# la búsqueda paralela.
find_package(OpenMP)

# ── Motor principal ──────────────────────────────────────────────────────────
add_executable(mancala_engine
    src/main.cpp
)
# board.hpp es header-only: no necesita fuente propia todavía.
# Cuando se separe en board.cpp, agregar aquí.

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
endif()

# ── Pruebas unitarias ────────────────────────────────────────────────────────
add_executable(mancala_tests
    tests/test_board.cpp
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_tests PRIVATE OpenMP::OpenMP_CXX)
endif()

enable_testing()
add_test(NAME board_tests COMMAND mancala_tests)

# ── Benchmark (stub) ─────────────────────────────────────────────────────────
# Descomentarlo cuando bench.cpp esté implementado.
# add_executable(mancala_bench bench/bench.cpp src/board.cpp src/search.cpp)
# if(OpenMP_CXX_FOUND)
#     target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)
# endif()
