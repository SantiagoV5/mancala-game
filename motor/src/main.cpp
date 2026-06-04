// Punto de entrada del motor Kalah(6,4).
//
// En esta primera versión sólo instancia un Board, imprime el estado
// inicial y los movimientos legales — útil para verificar que todo compila.
//
// Responsabilidades futuras (v2+):
//   - Servidor HTTP/gRPC en el puerto declarado por Dockerfile.
//   - Recibir POST con { board, side, depth, threads } y responder con
//     { move, evaluation, elapsed_ms, stats }.
//   - Modo benchmark que lee posiciones desde tests/suite.txt.

#include <iostream>
#include "board.hpp"

int main(int /*argc*/, char** /*argv*/) {
    using namespace kalah;

    Board b;
    std::cout << "=== Kalah(6,4) — estado inicial ===" << b << "\n";

    auto moves = b.legalMoves();
    std::cout << "Movimientos legales de P0: ";
    for (int m : moves) std::cout << m << " ";
    std::cout << "\n";

    std::cout << "¿Terminal? " << (b.isTerminal() ? "sí" : "no") << "\n";
    std::cout << "Score (P0 - P1): " << b.score() << "\n";

    // Aplicar el primer movimiento disponible como demostración
    if (!moves.empty()) {
        Board b2 = b.applyMove(moves[0]);
        std::cout << "\nTras mover desde índice " << moves[0] << ":" << b2;
    }

    return 0;
}
