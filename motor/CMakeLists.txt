cmake_minimum_required(VERSION 3.16)
project(MancalaMotor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP)
find_package(nlohmann_json QUIET)

if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP encontrado: ${OpenMP_CXX_FLAGS}")
else()
    message(WARNING "OpenMP NO encontrado. El motor se compilara en modo secuencial.")
endif()

# Servidor HTTP del motor
add_executable(mancala_motor_http
    src/http_server.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_motor_http PRIVATE src /opt/motor/include /usr/include)

if(nlohmann_json_FOUND)
    target_link_libraries(mancala_motor_http PRIVATE nlohmann_json::nlohmann_json)
endif()

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_motor_http PRIVATE OpenMP::OpenMP_CXX)
endif()

# Ejecutable CLI original
add_executable(mancala_engine
    src/main.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_engine PRIVATE src)

add_executable(mancala_bench
    bench/bench.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_bench PRIVATE src)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
    target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)
endif()

enable_testing()

add_executable(mancala_tests
    tests/test_board.cpp
    src/board.cpp
)

target_include_directories(mancala_tests PRIVATE src)

add_test(NAME board_tests COMMAND mancala_tests)