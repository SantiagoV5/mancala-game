#include "search.hpp"
#include <algorithm>
#include <limits>

namespace kalah {

SearchResult Searcher::minimax(const Board& board, int max_depth) {
    // Obtener movimientos legales
    auto moves = board.legalMoves();

    // Si no hay movimientos, esto debería ser un estado terminal
    // (pero aseguramos manejarlo de todas formas)
    if (moves.empty()) {
        return SearchResult{-1, board.score()};
    }

    // El jugador en turno determine si es maximizador
    bool is_maximizer = (board.currentPlayer() == Player::P0);

    int best_move = moves[0];
    int best_score = is_maximizer ? std::numeric_limits<int>::min()
                                   : std::numeric_limits<int>::max();

    // Evaluar cada movimiento legal
    for (int move : moves) {
        Board next = board.applyMove(move);
        int eval = minimax_impl(next, max_depth - 1, next.currentPlayer() == Player::P0);

        if (is_maximizer) {
            if (eval > best_score) {
                best_score = eval;
                best_move = move;
            }
        } else {
            if (eval < best_score) {
                best_score = eval;
                best_move = move;
            }
        }
    }

    return SearchResult{best_move, best_score};
}

int Searcher::minimax_impl(const Board& board, int depth, bool is_maximizer) {
    // Condiciones de terminación
    if (depth == 0 || board.isTerminal()) {
        return board.score();
    }

    // Obtener movimientos legales
    auto moves = board.legalMoves();
    if (moves.empty()) {
        // Sin movimientos legales pero no terminal: caso raro, retornar score
        return board.score();
    }

    if (is_maximizer) {
        // Turno de P0: maximizar
        int max_eval = std::numeric_limits<int>::min();
        for (int move : moves) {
            Board next = board.applyMove(move);
            // Nota: next.currentPlayer() automáticamente es P1 o P0 según turno extra
            int eval = minimax_impl(next, depth - 1, next.currentPlayer() == Player::P0);
            max_eval = std::max(max_eval, eval);
        }
        return max_eval;
    } else {
        // Turno de P1: minimizar
        int min_eval = std::numeric_limits<int>::max();
        for (int move : moves) {
            Board next = board.applyMove(move);
            int eval = minimax_impl(next, depth - 1, next.currentPlayer() == Player::P0);
            min_eval = std::min(min_eval, eval);
        }
        return min_eval;
    }
}

} // namespace kalah
