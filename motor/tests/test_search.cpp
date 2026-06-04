// Suite de pruebas unitarias para Searcher Minimax
// No depende de ningún framework externo: usa assert + conteo de fallos.

#include <cassert>
#include <iostream>
#include "../src/search.hpp"

using namespace kalah;

static int tests_run    = 0;
static int tests_failed = 0;

#define CHECK(cond, msg)                                           \
    do {                                                           \
        ++tests_run;                                               \
        if (!(cond)) {                                             \
            ++tests_failed;                                        \
            std::cerr << "[FALLO] " << msg << "\n"                \
                      << "        " << __FILE__                   \
                      << ":" << __LINE__ << "\n";                  \
        } else {                                                   \
            std::cout << "[OK]    " << msg << "\n";               \
        }                                                          \
    } while(0)

// ─── Test 1: profundidad 0 devuelve score actual ─────────────────────────────
void test_depth_zero() {
    // Posición reducida para rapidez
    Board::Pits pits{};
    pits[0] = 2; pits[1] = 1;
    pits[7] = 1; pits[8] = 1;
    pits[STORE_0] = 5;
    pits[STORE_1] = 5;

    Board b(pits, Player::P0);
    Searcher s;
    SearchResult result = s.minimax(b, 0);

    // Con profundidad 0, el movimiento debe ser legal
    auto legal = b.legalMoves();
    bool is_legal = false;
    for (int m : legal) {
        if (result.move == m) {
            is_legal = true;
            break;
        }
    }
    CHECK(is_legal, "profundidad 0: movimiento es legal");

    // En profundidad 0, score retornado es evaluación tras aplicar el movimiento
    // (no el board.score() original, sino después de applyMove)
    // Solo verificamos que es un número válido
    CHECK(result.move >= 0 && result.move < 14, "profundidad 0: move en rango válido");
}

// ─── Test 2: movimiento retornado es legal ────────────────────────────────────
void test_move_is_legal() {
    // Posición muy reducida: solo 2 semillas por jugador
    Board::Pits pits{};
    pits[0] = 1;
    pits[7] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 9;

    Board b(pits, Player::P0);
    Searcher s;
    SearchResult result = s.minimax(b, 0);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "minimax profundidad 0: movimiento en conjunto legal");
}

// ─── Test 3: posición terminal ────────────────────────────────────────────────
void test_terminal_position() {
    // Construimos una posición terminal: P0 vacío, P1 tiene algunas semillas
    Board::Pits pits{};
    pits[STORE_0] = 20;
    pits[STORE_1] = 18;
    // P0 y P1 hoyos: todos vacíos (terminal)

    Board b(pits, Player::P0);
    CHECK(b.isTerminal(), "posición de prueba es terminal");

    Searcher s;
    SearchResult result = s.minimax(b, 5);

    // En terminal, movimiento debe ser -1 (sin movimientos legales)
    CHECK(result.move == -1, "posición terminal: move == -1");

    // Score debe ser la diferencia de kalahas
    CHECK(result.score == (20 - 18), "posición terminal: score == 2");
}

// ─── Test 4: profundidad creciente (posición muy reducida) ─────────────────────
void test_increasing_depth() {
    // Posición minimal: 1 hoyo activo por jugador
    Board::Pits pits{};
    pits[0] = 1;
    pits[7] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult r0 = s.minimax(b, 0);
    SearchResult r1 = s.minimax(b, 1);

    // Los movimientos deben ser legales en ambos casos
    auto legal = b.legalMoves();
    bool r0_legal = false, r1_legal = false;

    for (int m : legal) {
        if (r0.move == m) r0_legal = true;
        if (r1.move == m) r1_legal = true;
    }

    CHECK(r0_legal, "profundidad 0: movimiento legal");
    CHECK(r1_legal, "profundidad 1: movimiento legal");
}

// ─── Test 5: posición personalizada (P0 ganador) ──────────────────────────────
void test_custom_position_p0_advantage() {
    // P0 con ventaja clara: muchas semillas en kalaha
    Board::Pits pits{};
    pits[0] = 1;
    pits[STORE_0] = 15;
    pits[7] = 1;
    pits[STORE_1] = 3;

    Board b(pits, Player::P0);
    Searcher s;
    SearchResult result = s.minimax(b, 0);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "posición P0 ventaja: movimiento legal");

    // El score debe reflejar la ventaja de P0 (positivo)
    CHECK(result.score > 0, "posición P0 ventaja: score > 0");
}

// ─── Test 6: posición personalizada (P1 ganador) ──────────────────────────────
void test_custom_position_p1_advantage() {
    // P1 con ventaja clara: muchas semillas en kalaha
    Board::Pits pits{};
    pits[0] = 1;
    pits[STORE_0] = 2;
    pits[7] = 1;
    pits[STORE_1] = 14;

    Board b(pits, Player::P1);
    Searcher s;
    SearchResult result = s.minimax(b, 0);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "posición P1 ventaja: movimiento legal");

    // El score debe reflejar ventaja de P1 (negativo)
    CHECK(result.score < 0, "posición P1 ventaja: score < 0");
}

// ─── Test 7: búsqueda profundidad 1 en posición muy reducida ────────────────
void test_shallow_search_depth1() {
    // Posición muy reducida para permitir profundidad 1
    Board::Pits pits{};
    pits[1] = 1;  // solo 1 hoyo activo
    pits[8] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult result = s.minimax(b, 1);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "búsqueda profundidad 1 (reducida): movimiento legal");
    CHECK(result.move >= 0, "búsqueda profundidad 1: move >= 0");
}

// ─── Test 8: resultados válidos en múltiples posiciones ──────────────────────
void test_multiple_positions() {
    // Prueba varias posiciones pequeñas
    for (int p = 0; p < 2; ++p) {
        Board::Pits pits{};
        pits[p] = 1;
        pits[7 + p] = 1;
        pits[STORE_0] = 8;
        pits[STORE_1] = 8;

        Board b(pits, Player::P0);
        Searcher s;
        SearchResult result = s.minimax(b, 0);

        auto legal = b.legalMoves();
        bool found = false;
        for (int m : legal) {
            if (result.move == m) {
                found = true;
                break;
            }
        }
        CHECK(found, "posición reducida " + std::to_string(p) + ": movimiento legal");
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// PRUEBAS PARA ALFA-BETA
// ═════════════════════════════════════════════════════════════════════════════

// ─── Test AB 1: movimiento legal ──────────────────────────────────────────────
void test_alphabeta_move_is_legal() {
    Board::Pits pits{};
    pits[0] = 1;
    pits[7] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;
    SearchResult result = s.alphabeta(b, 0);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "alfabeta profundidad 0: movimiento en conjunto legal");
}

// ─── Test AB 2: Minimax y Alfa-Beta devuelven mismo resultado ────────────────
void test_minimax_vs_alphabeta_depth0() {
    Board::Pits pits{};
    pits[0] = 1;
    pits[7] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult mm_result = s.minimax(b, 0);
    SearchResult ab_result = s.alphabeta(b, 0);

    CHECK(mm_result.move == ab_result.move, 
          "profundidad 0: Minimax y Alfa-Beta devuelven mismo movimiento");
    CHECK(mm_result.score == ab_result.score, 
          "profundidad 0: Minimax y Alfa-Beta devuelven mismo score");
}

// ─── Test AB 3: Minimax y Alfa-Beta profundidad 1 ────────────────────────────
void test_minimax_vs_alphabeta_depth1() {
    Board::Pits pits{};
    pits[1] = 1;
    pits[8] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult mm_result = s.minimax(b, 1);
    SearchResult ab_result = s.alphabeta(b, 1);

    CHECK(mm_result.move == ab_result.move, 
          "profundidad 1: Minimax y Alfa-Beta devuelven mismo movimiento");
    CHECK(mm_result.score == ab_result.score, 
          "profundidad 1: Minimax y Alfa-Beta devuelven mismo score");
}

// ─── Test AB 4: estadísticas de Alfa-Beta ────────────────────────────────────
void test_alphabeta_stats() {
    Board::Pits pits{};
    pits[0] = 1;
    pits[7] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult result = s.alphabeta(b, 1);
    SearchStats stats = s.getLastStats();

    CHECK(stats.nodes_explored > 0, "alfabeta: nodes_explored > 0");
    CHECK(stats.pruning_count >= 0, "alfabeta: pruning_count >= 0");
}


// ─── Test AB 5: tiempo de ejecución registrado ──────────────────────────────
void test_alphabeta_elapsed_time() {

    Board::Pits pits{};

    pits[0] = 1;
    pits[7] = 1;

    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(
        pits,
        Player::P0
    );

    Searcher s;

    s.alphabeta(
        b,
        1
    );

    SearchStats stats =
        s.getLastStats();

    CHECK(
        stats.elapsed_microseconds >= 0,
        "alfabeta: elapsed_microseconds registrado"
    );
}



// ─── Test AB 5: posición terminal ─────────────────────────────────────────────
void test_alphabeta_terminal() {
    Board::Pits pits{};
    pits[STORE_0] = 20;
    pits[STORE_1] = 18;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult result = s.alphabeta(b, 5);

    CHECK(result.move == -1, "alfabeta posición terminal: move == -1");
    CHECK(result.score == (20 - 18), "alfabeta posición terminal: score == 2");
}



// ─── Test AB 6: P0 con ventaja ────────────────────────────────────────────────
void test_alphabeta_p0_advantage() {
    Board::Pits pits{};
    pits[0] = 1;
    pits[STORE_0] = 15;
    pits[7] = 1;
    pits[STORE_1] = 3;

    Board b(pits, Player::P0);
    Searcher s;
    SearchResult result = s.alphabeta(b, 0);

    auto legal = b.legalMoves();
    bool found = false;
    for (int m : legal) {
        if (result.move == m) {
            found = true;
            break;
        }
    }
    CHECK(found, "alfabeta P0 ventaja: movimiento legal");
    CHECK(result.score > 0, "alfabeta P0 ventaja: score > 0");
}

// ─── Test AB 7: profundidades crecientes ──────────────────────────────────────
void test_alphabeta_increasing_depths() {
    Board::Pits pits{};
    pits[1] = 1;
    pits[8] = 1;
    pits[STORE_0] = 10;
    pits[STORE_1] = 10;

    Board b(pits, Player::P0);
    Searcher s;

    SearchResult r0 = s.alphabeta(b, 0);
    SearchResult r1 = s.alphabeta(b, 1);

    auto legal = b.legalMoves();
    bool r0_legal = false, r1_legal = false;

    for (int m : legal) {
        if (r0.move == m) r0_legal = true;
        if (r1.move == m) r1_legal = true;
    }

    CHECK(r0_legal, "alfabeta profundidad 0: movimiento legal");
    CHECK(r1_legal, "alfabeta profundidad 1: movimiento legal");
}

// ─── Test AB 8: Comparación múltiples posiciones ────────────────────────────
void test_alphabeta_vs_minimax_multiple() {
    for (int p = 0; p < 2; ++p) {
        Board::Pits pits{};
        pits[p] = 1;
        pits[7 + p] = 1;
        pits[STORE_0] = 8;
        pits[STORE_1] = 8;

        Board b(pits, Player::P0);
        Searcher s;

        SearchResult mm = s.minimax(b, 0);
        SearchResult ab = s.alphabeta(b, 0);

        CHECK(mm.move == ab.move, 
              "posición " + std::to_string(p) + ": Minimax y Alfa-Beta mismo movimiento");
        CHECK(mm.score == ab.score, 
              "posición " + std::to_string(p) + ": Minimax y Alfa-Beta mismo score");
    }
}

// ─────────────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "=== Suite de pruebas Searcher Minimax y Alfa-Beta ===\n\n";

    std::cout << "--- Pruebas Minimax ---\n\n";
    test_depth_zero();
    test_move_is_legal();
    test_terminal_position();
    test_increasing_depth();
    test_custom_position_p0_advantage();
    test_custom_position_p1_advantage();
    test_shallow_search_depth1();
    test_multiple_positions();

    std::cout << "\n--- Pruebas Alfa-Beta ---\n\n";
    test_alphabeta_move_is_legal();
    test_minimax_vs_alphabeta_depth0();
    test_minimax_vs_alphabeta_depth1();
    
    test_alphabeta_stats();
    test_alphabeta_elapsed_time();
    test_alphabeta_terminal();

    test_alphabeta_p0_advantage();
    test_alphabeta_increasing_depths();
    test_alphabeta_vs_minimax_multiple();

    std::cout << "\n--- Resumen Final: "
              << (tests_run - tests_failed) << "/" << tests_run
              << " pruebas pasaron";
    if (tests_failed > 0)
        std::cout << "  (" << tests_failed << " FALLARON)";
    std::cout << " ---\n";

    return tests_failed > 0 ? 1 : 0;
}

