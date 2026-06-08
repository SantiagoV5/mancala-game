// bench/bench.cpp
//
// Benchmark independiente del motor Kalah(6,4).
// Ejecuta Minimax y Alfa-Beta (secuencial y paralelo con OpenMP) sobre un
// conjunto de posiciones fijas y reporta métricas reproducibles.
//
// Uso:
//   mancala_bench --depth N --positions ARCHIVO [--threads N] [--csv ARCHIVO]
//
// Opciones:
//   --depth N        Profundidad de búsqueda (requerido, N > 0).
//   --positions PATH Archivo de posiciones de prueba (requerido).
//   --threads N      Hilos OpenMP para Alfa-Beta paralelo (por defecto: 1).
//                    Tiene prioridad sobre la variable OMP_NUM_THREADS.
//   --csv PATH       Guardar resultados en CSV (opcional).
//
// Formato del archivo de posiciones (suite.txt):
//   - Líneas que empiezan con '#' son comentarios y se ignoran.
//   - Líneas vacías se ignoran.
//   - Cada posición válida tiene 14 enteros (estado del tablero) y,
//     opcionalmente, un 15.º entero que indica el jugador al turno:
//       1 → Player1,  2 → Player2.
//     Si la 15.ª columna no está presente, el jugador se infiere del estado.

#include "../src/board.h"
#include "../src/engine.h"

#include <chrono>
#include <cstdint>

#ifdef _OPENMP
#include <omp.h>
#endif
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// ── Timer de alta resolución ──────────────────────────────────────────────────
//
// Usa omp_get_wtime() cuando OpenMP está disponible (resolución ≥ microsegundos,
// thread-safe por especificación).  Sin OpenMP cae a steady_clock con la misma
// semántica.  Devuelve microsegundos como long long para que el CSV no pierda
// precisión al guardar valores < 1 ms.

inline long long now_us() {
#ifdef _OPENMP
    return static_cast<long long>(omp_get_wtime() * 1'000'000LL);
#else
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}

namespace {

// ── Estructura de posición ────────────────────────────────────────────────────

struct Position {
    Board::State  state{};
    Board::Player player = Board::Player::Player1;
};

// ── Ayuda de uso ──────────────────────────────────────────────────────────────

void print_usage(const char* program) {
    std::cerr
        << "Uso:\n"
        << "  " << program
        << " --depth N --positions ARCHIVO"
           " [--threads N] [--csv ARCHIVO]\n\n"
        << "Opciones:\n"
        << "  --depth N        Profundidad de busqueda (requerido, N > 0)\n"
        << "  --positions PATH Archivo de posiciones de prueba (requerido)\n"
        << "  --threads N      Hilos OpenMP para Alfa-Beta paralelo"
           " (por defecto: 1)\n"
        << "  --csv PATH       Guardar resultados en CSV (opcional)\n";
}

// ── Parseo de argumentos CLI ──────────────────────────────────────────────────

bool parse_args(
    int argc,
    char** argv,
    int& depth,
    int& threads,
    std::string& positions_path,
    std::string& csv_path)
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--depth") {
            if (i + 1 >= argc) return false;
            depth = std::stoi(argv[++i]);
        }
        else if (arg == "--threads") {
            if (i + 1 >= argc) return false;
            threads = std::stoi(argv[++i]);
        }
        else if (arg == "--positions") {
            if (i + 1 >= argc) return false;
            positions_path = argv[++i];
        }
        else if (arg == "--csv") {
            if (i + 1 >= argc) return false;
            csv_path = argv[++i];
        }
        else {
            std::cerr << "Argumento desconocido: " << arg << "\n";
            return false;
        }
    }

    return depth > 0 && !positions_path.empty();
}

// ── Inferencia de jugador cuando no hay columna 15 ────────────────────────────
//
// Heurística de último recurso: si el lado de Player1 está completamente vacío
// pero el de Player2 no, asume que le toca a Player2. En cualquier otro caso
// asume Player1. Solo se usa cuando el archivo omite la columna de jugador.

Board::Player infer_player(const Board::State& state) {
    const Board board_tmp(state);
    const bool p1_empty = board_tmp.pit_count(Board::Player::Player1) == 0;
    const bool p2_has   = board_tmp.pit_count(Board::Player::Player2) > 0;
    if (p1_empty && p2_has) {
        return Board::Player::Player2;
    }
    return Board::Player::Player1;
}

// ── Carga de posiciones ───────────────────────────────────────────────────────

std::vector<Position> load_positions(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error(
            "No se puede abrir el archivo de posiciones: " + path);
    }

    std::vector<Position> positions;
    std::string line;
    int line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;

        // Ignorar líneas vacías y comentarios (comienzan con '#')
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream stream(line);
        Position pos;

        // Leer los 14 enteros del tablero
        for (int i = 0; i < Board::kBoardSize; ++i) {
            if (!(stream >> pos.state[static_cast<std::size_t>(i)])) {
                throw std::runtime_error(
                    "Linea " + std::to_string(line_number)
                    + ": se esperaban 14 enteros, formato invalido: " + line);
            }
        }

        // Columna 15 opcional: jugador al turno (1 = Player1, 2 = Player2)
        int player_col = 0;
        if (stream >> player_col) {
            if (player_col == 1) {
                pos.player = Board::Player::Player1;
            } else if (player_col == 2) {
                pos.player = Board::Player::Player2;
            } else {
                throw std::runtime_error(
                    "Linea " + std::to_string(line_number)
                    + ": columna de jugador invalida (esperado 1 o 2),"
                      " recibido: " + std::to_string(player_col));
            }

            // Verificar que no haya columnas inesperadas adicionales
            int extra = 0;
            if (stream >> extra) {
                throw std::runtime_error(
                    "Linea " + std::to_string(line_number)
                    + ": demasiadas columnas (maximo 15): " + line);
            }
        } else {
            // Sin columna de jugador: inferir heurísticamente
            pos.player = infer_player(pos.state);
        }

        positions.push_back(pos);
    }

    if (positions.empty()) {
        throw std::runtime_error(
            "El archivo no contiene posiciones validas: " + path);
    }

    return positions;
}

// ── Helpers de formato ────────────────────────────────────────────────────────

std::string player_name(Board::Player player) {
    return player == Board::Player::Player1 ? "P1" : "P2";
}

} // namespace anónimo

// ── Punto de entrada ──────────────────────────────────────────────────────────

int main(int argc, char** argv) {
    int         depth   = 0;
    int         threads = 0;   // 0 = no especificado por CLI
    std::string positions_path;
    std::string csv_path;

    if (!parse_args(argc, argv, depth, threads, positions_path, csv_path)) {
        print_usage(argv[0]);
        return 1;
    }

    // Resolución de hilos:
    //   1) --threads N tiene prioridad máxima.
    //   2) Si no se especificó, usar OMP_NUM_THREADS como fallback.
    //   3) Si tampoco está definida, usar 1 (secuencial).
    if (threads <= 0) {
        if (const char* env = std::getenv("OMP_NUM_THREADS")) {
            const int parsed = std::atoi(env);
            if (parsed > 0) {
                threads = parsed;
            }
        }
    }
    if (threads < 1) threads = 1;

#ifdef _OPENMP
    std::cout
        << "========================================\n"
        << "OpenMP HABILITADO\n"
        << "Version  : " << _OPENMP << "\n"
        << "Hilos    : " << threads << "\n"
        << "Depth    : " << depth   << "\n"
        << "========================================\n\n";
#else
    std::cout
        << "========================================\n"
        << "OpenMP DESHABILITADO — modo secuencial\n"
        << "Depth    : " << depth << "\n"
        << "========================================\n\n";
    threads = 1;   // sin OpenMP, forzar 1
#endif

    // Cargar posiciones
    std::vector<Position> positions;
    try {
        positions = load_positions(positions_path);
    }
    catch (const std::exception& error) {
        std::cerr << "Error al cargar posiciones: " << error.what() << '\n';
        return 1;
    }

    std::cout << "Posiciones cargadas : " << positions.size() << "\n\n";

    // Abrir CSV si se solicitó
    std::ofstream csv;
    if (!csv_path.empty()) {
        csv.open(csv_path);
        if (!csv) {
            std::cerr
                << "No se puede crear el archivo CSV: "
                << csv_path << '\n';
            return 1;
        }
        csv << "position,"
            << "player,"
            << "depth,"
            << "threads,"
            << "minimax_move,"
            << "alphabeta_move,"
            << "minimax_nodes,"
            << "alphabeta_nodes,"
            << "prunes,"
            << "minimax_us,"
            << "alphabeta_us\n";
    }

    Engine engine;

    // Encabezado de tabla en consola
    const int W = 115;
    std::cout << std::left
              << std::setw(6)  << "idx"
              << std::setw(5)  << "pl"
              << std::setw(12) << "mm_move"
              << std::setw(12) << "ab_move"
              << std::setw(16) << "mm_nodes"
              << std::setw(16) << "ab_nodes"
              << std::setw(12) << "prunes"
              << std::setw(14) << "mm_us"
              << std::setw(14) << "ab_us"
              << std::setw(8)  << "ok"
              << '\n'
              << std::string(W, '-') << '\n';

    int mismatches = 0;

    for (std::size_t idx = 0; idx < positions.size(); ++idx) {
        const Board        board  = Board(positions[idx].state);
        const Board::Player player = positions[idx].player;

        // ── Minimax ──────────────────────────────────────────────────────
        const long long mm_t0 = now_us();

        const Engine::Result mm_res =
            engine.minimax(board, player, depth);

        const long long mm_t1 = now_us();

        // ── Alfa-Beta (paralelo si threads > 1) ──────────────────────────
        const long long ab_t0 = now_us();

        const Engine::Result ab_res =
            engine.alpha_beta(board, player, depth, threads);

        const long long ab_t1 = now_us();

        const long long mm_us = mm_t1 - mm_t0;
        const long long ab_us = ab_t1 - ab_t0;

        const bool ok = (mm_res.best_move == ab_res.best_move);
        if (!ok) {
            ++mismatches;
            std::cerr
                << "[MISMATCH] posicion " << idx
                << " : minimax="    << mm_res.best_move
                << "  alphabeta="   << ab_res.best_move
                << '\n';
        }

        std::cout << std::left
                  << std::setw(6)  << idx
                  << std::setw(5)  << player_name(player)
                  << std::setw(12) << mm_res.best_move
                  << std::setw(12) << ab_res.best_move
                  << std::setw(16) << mm_res.nodes_visited
                  << std::setw(16) << ab_res.nodes_visited
                  << std::setw(12) << ab_res.prunes
                  << std::setw(14) << mm_us
                  << std::setw(14) << ab_us
                  << std::setw(8)  << (ok ? "ok" : "MISMATCH")
                  << '\n';

        if (csv.is_open()) {
            csv << idx               << ","
                << player_name(player) << ","
                << depth             << ","
                << threads           << ","
                << mm_res.best_move  << ","
                << ab_res.best_move  << ","
                << mm_res.nodes_visited << ","
                << ab_res.nodes_visited << ","
                << ab_res.prunes     << ","
                << mm_us             << ","
                << ab_us             << '\n';
        }
    }

    if (csv.is_open()) {
        csv.close();
        std::cout << "\nCSV guardado en: " << csv_path << '\n';
    }

    std::cout << std::string(W, '-') << '\n';

    if (mismatches > 0) {
        std::cerr
            << "\n[ERROR] " << mismatches
            << " posicion(es) con discrepancia entre Minimax y Alfa-Beta.\n";
        return 2;
    }

    std::cout << "\nTodos los movimientos son consistentes. OK\n";
    return 0;
}
