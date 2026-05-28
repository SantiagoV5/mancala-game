cmake_minimum_required(VERSION 3.16)
project(mancala_engine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenMP REQUIRED)

# TODO: el grupo debe agregar aquí las fuentes del motor.
# add_executable(mancala_engine
#     src/main.cpp
#     src/board.cpp
#     src/search.cpp
# )
# target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)

# TODO: ejecutable de benchmark
# add_executable(mancala_bench bench/bench.cpp src/board.cpp src/search.cpp)
# target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)

# TODO: pruebas unitarias (Catch2, GoogleTest o doctest)
# enable_testing()
# add_subdirectory(tests)
