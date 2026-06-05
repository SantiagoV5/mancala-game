// src/main.cpp
//
// Punto de entrada del motor Kalah(6,4).
// Usa board.h + engine.h (implementación oficial; search.cpp/search.hpp son
// historia académica y permanecen sin modificar en src/).
//
// ─────────────────────────────────────────────────────────────────────────────
// Modos de ejecución
// ─────────────────────────────────────────────────────────────────────────────
//
//  1. MODO CLI / SERVICIO  (invocado por el backend Python vía subprocess)
//
//       mancala_engine --board B0 B1 ... B13 --side 0|1 [--depth N] [--threads N]
//
//     • El motor lee los 14 enteros del tablero más el lado a mover.
//     • Ejecuta Alfa-Beta con los parámetros indicados.
//     • Imprime UNA línea JSON a stdout y termina con código 0:
//
//       {"move":3,"evaluation":7.0000,"elapsed_ms":124,
//        "nodes":1845210,"prunes":312088,"threads_used":4}
//
//     Cualquier mensaje de error se escribe en stderr (no contamina stdout).
//
//  2. MODO DEMO  (sin argumentos, para pruebas manuales)
//
//       mancala_engine
//
//     Muestra el tablero inicial, una jugada de ejemplo y el resultado del motor.
//     Mantiene compatibilidad con el comportamiento original.
//
// ─────────────────────────────────────────────────────────────────────────────

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "board.h"
#include "engine.h"

#ifdef _OPENMP
#include <omp.h>
#endif

// =============================================================================
// Modo demo (sin argumentos)
// =============================================================================

namespace {

void print_board(const Board& b) {
    const Board::State& s = b.state();

    std::cout << "\n      P2 |";
    for (int i = Board::kPlayer2PitsStart + Board::kPitsPerSide - 1;
         i >= Board::kPlayer2PitsStart; --i) {
        std::cout << " " << std::setw(2) << s[i];
    }
    std::cout << " |\n";

    std::cout << "  K2=" << std::setw(2) << b.store(Board::Player::Player2)
              << " |                    | K1="
              << std::setw(2) << b.store(Board::Player::Player1) << "\n";

    std::cout << "      P1 |";
    for (int i = Board::kPlayer1PitsStart;
         i < Board::kPlayer1PitsStart + Board::kPitsPerSide; ++i) {
        std::cout << " " << std::setw(2) << s[i];
    }
    std::cout << " |\n\n";
}

void run_demo() {
#ifdef _OPENMP
    std::cout << "OpenMP habilitado ("
              << omp_get_max_threads()
              << " hilos disponibles)\n";
#else
    std::cout << "OpenMP NO disponible (modo secuencial)\n";
#endif

    Board b = Board::initial();
    std::cout << "\n=== Kalah(6,4) — estado inicial ===";
    print_board(b);

    auto moves = b.legal_moves(Board::Player::Player1);
    std::cout << "Movimientos legales de P1: ";
    for (int m : moves) std::cout << m << " ";
    std::cout << "\n";

    std::cout << "Terminal: " << (b.is_terminal() ? "si" : "no") << "\n";
    std::cout << "Score (P1 - P2): "
              << (b.store(Board::Player::Player1)
                  - b.store(Board::Player::Player2))
              << "\n";

    if (!moves.empty()) {
        bool extra_turn = false;
        Board b2 = b.apply_move(moves[0], Board::Player::Player1, &extra_turn);

        std::cout << "\nTras mover desde indice " << moves[0] << ":";
        print_board(b2);
        if (extra_turn) {
            std::cout << "-> turno extra para P1\n\n";
        }

        Engine engine;
        const int depth   = 6;
        const int threads = 1;

        const Engine::Result result =
            engine.alpha_beta(b2, Board::Player::Player2, depth, threads);

        std::cout << "Motor (depth=" << depth << ", threads=" << threads << "):\n"
                  << "  Mejor movimiento : " << result.best_move     << "\n"
                  << "  Evaluacion       : " << result.evaluation    << "\n"
                  << "  Nodos visitados  : " << result.nodes_visited << "\n"
                  << "  Podas Alfa-Beta  : " << result.prunes        << "\n";
    }
}

// =============================================================================
// Modo CLI — parseo de argumentos
// =============================================================================

struct CliArgs {
    Board::State  board{};
    Board::Player player  = Board::Player::Player1;
    int           depth   = 8;
    int           threads = 1;
    bool          valid   = false;
};

CliArgs parse_cli(int argc, char** argv) {
    CliArgs args;
    bool has_board = false;
    bool has_side  = false;

    int i = 1;
    while (i < argc) {
        const std::string flag = argv[i++];   // consume el token de flag

        if (flag == "--board") {
            // Requiere exactamente kBoardSize enteros consecutivos.
            if (i + Board::kBoardSize > argc) {
                std::cerr << "Error: --board requiere "
                          << Board::kBoardSize << " enteros\n";
                return args;
            }
            for (int j = 0; j < Board::kBoardSize; ++j) {
                args.board[static_cast<std::size_t>(j)] = std::stoi(argv[i++]);
            }
            has_board = true;
        }
        else if (flag == "--side") {
            if (i >= argc) {
                std::cerr << "Error: --side requiere 0 (P1) o 1 (P2)\n";
                return args;
            }
            const int side = std::stoi(argv[i++]);
            if (side == 0) {
                args.player = Board::Player::Player1;
            } else if (side == 1) {
                args.player = Board::Player::Player2;
            } else {
                std::cerr << "Error: --side debe ser 0 (P1) o 1 (P2), "
                             "recibido: " << side << "\n";
                return args;
            }
            has_side = true;
        }
        else if (flag == "--depth") {
            if (i >= argc) {
                std::cerr << "Error: --depth requiere un entero positivo\n";
                return args;
            }
            args.depth = std::stoi(argv[i++]);
        }
        else if (flag == "--threads") {
            if (i >= argc) {
                std::cerr << "Error: --threads requiere un entero positivo\n";
                return args;
            }
            args.threads = std::stoi(argv[i++]);
        }
        else {
            std::cerr << "Argumento desconocido: " << flag << "\n";
            return args;
        }
    }

    if (!has_board) std::cerr << "Error: --board es obligatorio\n";
    if (!has_side)  std::cerr << "Error: --side  es obligatorio\n";

    args.valid = has_board && has_side;
    return args;
}

// =============================================================================
// Serialización JSON (sin dependencias externas)
// =============================================================================

void print_json(int move,
                double evaluation,
                long long elapsed_ms,
                std::uint64_t nodes,
                std::uint64_t prunes,
                int threads_used)
{
    // Una sola línea a stdout; el backend lee la primera (y única) línea.
    std::cout << "{"
              << "\"move\":"         << move          << ","
              << "\"evaluation\":"   << std::fixed
                                     << std::setprecision(4)
                                     << evaluation    << ","
              << "\"elapsed_ms\":"   << elapsed_ms    << ","
              << "\"nodes\":"        << nodes         << ","
              << "\"prunes\":"       << prunes        << ","
              << "\"threads_used\":" << threads_used
              << "}" << std::endl;   // flush explícito para que subprocess lo lea
}

} // namespace

// =============================================================================
// Punto de entrada
// =============================================================================

int main(int argc, char** argv) {

    // Sin argumentos → modo demo (comportamiento original intacto).
    if (argc == 1) {
        run_demo();
        return 0;
    }

    // Con argumentos → modo CLI/servicio.
    CliArgs args;
    try {
        args = parse_cli(argc, argv);
    } catch (const std::exception& exc) {
        std::cerr << "Error parseando argumentos: " << exc.what() << "\n";
        return 1;
    }

    if (!args.valid) {
        std::cerr << "Uso: mancala_engine --board B0..B13 --side 0|1"
                     " [--depth N] [--threads N]\n";
        return 1;
    }

    // Sanitizar rangos
    if (args.depth   < 1)  args.depth   = 1;
    if (args.threads < 1)  args.threads = 1;

    const Board board(args.board);

    Engine engine;

    const auto t0 = std::chrono::steady_clock::now();
    const Engine::Result result =
        engine.alpha_beta(board, args.player, args.depth, args.threads);
    const auto t1 = std::chrono::steady_clock::now();

    const long long elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    print_json(result.best_move,
               result.evaluation,
               elapsed_ms,
               result.nodes_visited,
               result.prunes,
               args.threads);

    return 0;
}
