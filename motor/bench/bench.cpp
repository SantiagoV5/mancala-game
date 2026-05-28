// TODO: modo benchmark del motor (sin pasar por el backend HTTP).
//
// Flujo esperado:
//   1. Leer las posiciones fijas desde --positions tests/suite.txt.
//   2. Para cada profundidad de la línea de comandos (--depth 8 12)
//      y para p in {1, 2, 4, 8}:
//        - Setear OMP_NUM_THREADS=p.
//        - Medir T(p) con omp_get_wtime() o std::chrono::steady_clock.
//        - Contar nodos explorados y podas Alfa--Beta efectuadas.
//   3. Imprimir tabla CSV de T(p), S(p) = T(1)/T(p), E(p) = S(p)/p, nodos, podas.
//   4. Verificar que el movimiento óptimo coincide con la versión secuencial.

#include <iostream>

int main(int argc, char** argv) {
    std::cerr << "TODO: implementar el modo benchmark\n";
    return 1;
}
