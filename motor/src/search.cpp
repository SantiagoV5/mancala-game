#include "search.hpp"

#include <algorithm>
#include <chrono>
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

SearchResult Searcher::alphabeta(const Board& board, int max_depth) {

    // Reiniciar estadísticas
    last_stats_ = SearchStats{};

    auto start =
        std::chrono::high_resolution_clock::now();

    auto moves = board.legalMoves();

    if (moves.empty()) {

        auto end =
            std::chrono::high_resolution_clock::now();

        last_stats_.elapsed_microseconds =
            std::chrono::duration_cast<
                std::chrono::microseconds
            >(end - start).count();

        return SearchResult{
            -1,
            board.score()
        };
    }

    bool is_maximizer =
        (board.currentPlayer() == Player::P0);

    int best_move = moves[0];

    int best_score =
        is_maximizer
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    int alpha =
        std::numeric_limits<int>::min();

    int beta =
        std::numeric_limits<int>::max();

    for (int move : moves) {

        Board next =
            board.applyMove(move);

        int eval =
            alphabeta_impl(
                next,
                max_depth - 1,
                alpha,
                beta,
                next.currentPlayer() == Player::P0
            );

        if (is_maximizer) {

            if (eval > best_score) {
                best_score = eval;
                best_move = move;
            }

            alpha =
                std::max(alpha, best_score);

        } else {

            if (eval < best_score) {
                best_score = eval;
                best_move = move;
            }

            beta =
                std::min(beta, best_score);
        }
    }

    auto end =
        std::chrono::high_resolution_clock::now();

    last_stats_.elapsed_microseconds =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end - start).count();

    return SearchResult{
        best_move,
        best_score
    };
}

int Searcher::alphabeta_impl(const Board& board, int depth, int alpha, int beta, bool is_maximizer) {
    // Incrementar contador de nodos explorados
    ++last_stats_.nodes_explored;

    // Condiciones de terminación
    if (depth == 0 || board.isTerminal()) {
        return board.score();
    }

    // Obtener movimientos legales
    auto moves = board.legalMoves();
    if (moves.empty()) {
        return board.score();
    }

    if (is_maximizer) {
        // Turno de P0: maximizar
        int max_eval = std::numeric_limits<int>::min();
        for (int move : moves) {
            Board next = board.applyMove(move);
            int eval = alphabeta_impl(next, depth - 1, alpha, beta, next.currentPlayer() == Player::P0);
            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            
            // Poda Beta
            if (alpha >= beta) {
                ++last_stats_.pruning_count;
                break;
            }
        }
        return max_eval;
    } else {
        // Turno de P1: minimizar
        int min_eval = std::numeric_limits<int>::max();
        for (int move : moves) {
            Board next = board.applyMove(move);
            int eval = alphabeta_impl(next, depth - 1, alpha, beta, next.currentPlayer() == Player::P0);
            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            
            // Poda Alfa
            if (alpha >= beta) {
                ++last_stats_.pruning_count;
                break;
            }
        }
        return min_eval;
    }
}

} // namespace kalah
