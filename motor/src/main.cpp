// src/main.cpp
//
// Punto de entrada del motor Kalah(6,4).
// Usa board.h + engine.h (la misma interfaz que bench y el backend).
//
// Responsabilidades futuras:
//   - Servidor HTTP en el puerto declarado por Dockerfile.
//   - Recibir POST con { board, player, depth, threads } y responder con
//     { move, evaluation, elapsed_ms, nodes, prunes, threads }.
//   - El modo benchmark independiente vive en bench/bench.cpp.

#include <iomanip>
#include <iostream>

#include "board.h"
#include "engine.h"

#ifdef _OPENMP
#include <omp.h>
#endif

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

} // namespace

int main(int /*argc*/, char** /*argv*/) {
#ifdef _OPENMP
    std::cout << "OpenMP habilitado ("
              << omp_get_max_threads()
              << " hilos disponibles)\n";
#else
    std::cout << "OpenMP NO disponible (modo secuencial)\n";
#endif

    // ── Estado inicial ────────────────────────────────────────────────────────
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

    // ── Demostración: aplicar primer movimiento y consultar al motor ──────────
    if (!moves.empty()) {
        bool extra_turn = false;
        Board b2 = b.apply_move(moves[0], Board::Player::Player1, &extra_turn);

        std::cout << "\nTras mover desde indice " << moves[0] << ":";
        print_board(b2);
        if (extra_turn) {
            std::cout << "→ turno extra para P1\n\n";
        }

        // Consultar al motor con profundidad 6, 1 hilo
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

    return 0;
}
