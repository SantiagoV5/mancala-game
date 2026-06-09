cmake_minimum_required(VERSION 3.16)
project(MancalaMotor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP)

# ── cpp-httplib (puede ser header-only o librería compilada según el sistema) ──
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(HTTPLIB QUIET cpp-httplib)
endif()

# nlohmann/json
find_package(nlohmann_json QUIET)

if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP encontrado: ${OpenMP_CXX_FLAGS}")
else()
    message(WARNING "OpenMP NO encontrado. El motor se compilara en modo secuencial.")
endif()

if(HTTPLIB_FOUND)
    message(STATUS "cpp-httplib encontrado via pkg-config (compilada como .so)")
else()
    message(STATUS "cpp-httplib no encontrada via pkg-config; usando como header-only")
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Servidor HTTP del motor
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_motor_http
    src/http_server.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_motor_http PRIVATE
    src
    /opt/motor/include   # ruta legacy opcional
    /usr/include
)

# Definiciones necesarias para la versión compilada de cpp-httplib en Ubuntu 24+
if(HTTPLIB_FOUND)
    target_compile_definitions(mancala_motor_http PRIVATE ${HTTPLIB_CFLAGS_OTHER})
    target_link_libraries(mancala_motor_http PRIVATE ${HTTPLIB_LIBRARIES})
    target_link_directories(mancala_motor_http PRIVATE ${HTTPLIB_LIBRARY_DIRS})
else()
    # Header-only: no flags de OpenSSL/zlib para mantener compatibilidad
    target_compile_definitions(mancala_motor_http PRIVATE
        CPPHTTPLIB_OPENSSL_SUPPORT
        CPPHTTPLIB_ZLIB_SUPPORT
        CPPHTTPLIB_BROTLI_SUPPORT
    )
endif()

if(nlohmann_json_FOUND)
    target_link_libraries(mancala_motor_http PRIVATE nlohmann_json::nlohmann_json)
endif()

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_motor_http PRIVATE OpenMP::OpenMP_CXX)
endif()

# Hilo de red necesario para cpp-httplib
target_link_libraries(mancala_motor_http PRIVATE pthread)

# ─────────────────────────────────────────────────────────────────────────────
# Ejecutable CLI original
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_engine
    src/main.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_engine PRIVATE src)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Benchmark
# ─────────────────────────────────────────────────────────────────────────────
add_executable(mancala_bench
    bench/bench.cpp
    src/board.cpp
    src/engine.cpp
)

target_include_directories(mancala_bench PRIVATE src)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Tests
# ─────────────────────────────────────────────────────────────────────────────
enable_testing()

add_executable(mancala_tests
    tests/test_board.cpp
    src/board.cpp
)

target_include_directories(mancala_tests PRIVATE src)

add_test(NAME board_tests COMMAND mancala_tests)