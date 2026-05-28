// TODO: punto de entrada del motor.
//
// Responsabilidades mínimas:
//   - Levantar un servidor HTTP/gRPC en el puerto declarado por el Dockerfile.
//   - Recibir POST con { board, side, depth, threads } y responder con
//     { move, evaluation, elapsed_ms, stats }.
//   - Aceptar un modo benchmark (sin servidor) que lee posiciones desde
//     `tests/suite.txt` y reporta tablas de T(p), S(p), E(p).
//
// La lógica del juego y la búsqueda Alfa--Beta viven en otros archivos
// (`board.cpp`, `search.cpp`, etc.).

#include <iostream>

int main(int argc, char** argv) {
    // TODO: parsear argumentos (--bench, --depth, --positions)
    // TODO: levantar servidor o ejecutar benchmark
    std::cerr << "TODO: implementar el motor Mancala/Kalah(6,4)\n";
    return 1;
}
