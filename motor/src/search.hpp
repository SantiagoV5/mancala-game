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
// Estructura de estadísticas de búsqueda
// ─────────────────────────────────────────────────────────────────────────────

struct SearchStats {
    // Cantidad total de nodos explorados durante la búsqueda.
    long long nodes_explored = 0;

    // Cantidad de veces que ocurrió una poda alfa-beta.
    long long pruning_count = 0;

    // Tiempo total de ejecución de la búsqueda (microsegundos).
    long long elapsed_microseconds = 0;
};

// ─────────────────────────────────────────────────────────────────────────────
// Clase Searcher: implementa algoritmos Minimax y Alfa-Beta secuencial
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

    // Ejecuta búsqueda Alfa-Beta desde el estado dado.
    // Devuelve el mejor movimiento según el jugador en turno y su evaluación.
    // Recopila estadísticas de búsqueda (nodos explorados, podas realizadas).
    //
    // Parámetros:
    //   board     - estado actual del juego
    //   max_depth - profundidad máxima de búsqueda
    //
    // Retorna:
    //   SearchResult con:
    //     - move: índice del hoyo a jugar (o -1 si no hay movimientos)
    //     - score: evaluación heurística tras búsqueda
    SearchResult alphabeta(const Board& board, int max_depth);

    // Retorna las estadísticas de la última búsqueda ejecutada.
    SearchStats getLastStats() const { return last_stats_; }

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

    // Implementación recursiva de Alfa-Beta.
    //
    // Parámetros:
    //   board        - estado actual
    //   depth        - profundidad actual (cuenta regresiva)
    //   alpha        - mejor valor encontrado para maximizador
    //   beta         - mejor valor encontrado para minimizador
    //   is_maximizer - true si es turno de P0 (maximiza), false si es P1 (minimiza)
    //
    // Retorna:
    //   Evaluación del nodo
    int alphabeta_impl(const Board& board, int depth, int alpha, int beta, bool is_maximizer);

    SearchStats last_stats_;    // estadísticas de la última búsqueda
};

} // namespace kalah
