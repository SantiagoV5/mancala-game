#pragma once

#include "board.hpp"

namespace kalah {

// ─────────────────────────────────────────────────────────────────────────────
// Estructura de resultado para búsqueda Minimax
// ─────────────────────────────────────────────────────────────────────────────

struct SearchResult {
    int move;       // índice del hoyo (movimiento recomendado)
    int score;      // evaluación del nodo raíz tras búsqueda
};

// ─────────────────────────────────────────────────────────────────────────────
// Clase Searcher: implementa algoritmo Minimax secuencial
// ─────────────────────────────────────────────────────────────────────────────

class Searcher {
public:
    Searcher() = default;

    // Ejecuta búsqueda Minimax desde el estado dado.
    // Devuelve el mejor movimiento según el jugador en turno y su evaluación.
    //
    // Parámetros:
    //   board     - estado actual del juego
    //   max_depth - profundidad máxima de búsqueda
    //
    // Retorna:
    //   SearchResult con:
    //     - move: índice del hoyo a jugar (o -1 si no hay movimientos)
    //     - score: evaluación heurística tras búsqueda
    SearchResult minimax(const Board& board, int max_depth);

private:
    // Implementación recursiva de Minimax.
    //
    // Parámetros:
    //   board        - estado actual
    //   depth        - profundidad actual (cuenta regresiva)
    //   is_maximizer - true si es turno de P0 (maximiza), false si es P1 (minimiza)
    //
    // Retorna:
    //   Evaluación del nodo
    int minimax_impl(const Board& board, int depth, bool is_maximizer);
};

} // namespace kalah
