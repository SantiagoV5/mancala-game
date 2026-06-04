// Suite de pruebas unitarias para Board (Kalah 6,4).
// No depende de ningún framework externo: usa assert + conteo de fallos.
//
// Casos cubiertos:
//   1. Estado inicial: semillas, kalahas a 0, total de semillas.
//   2. Movimientos legales: P0 tiene exactamente 6 en apertura.
//   3. Siembra básica: aplicar movimiento desde índice 0.
//   4. La kalaha del oponente se omite en la siembra circular.
//   5. Detección de estado terminal.
//   6. Score en posición terminal.
//   7. Constructor desde array (posición personalizada).

#include <cassert>
#include <iostream>
#include <numeric>
#include "../src/board.hpp"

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

// ─── Test 1: estado inicial ───────────────────────────────────────────────────
void test_initial_state() {
    Board b;

    // Hoyos de P0
    for (int i = 0; i < HOLES; ++i)
        CHECK(b.pit(i) == SEEDS_INIT, "hoyo P0[" + std::to_string(i) + "] == 4");

    // Kalaha P0
    CHECK(b.store(Player::P0) == 0, "kalaha P0 inicial == 0");

    // Hoyos de P1
    for (int i = HOLES+1; i < STORE_1; ++i)
        CHECK(b.pit(i) == SEEDS_INIT, "hoyo P1[" + std::to_string(i) + "] == 4");

    // Kalaha P1
    CHECK(b.store(Player::P1) == 0, "kalaha P1 inicial == 0");

    // Total de semillas = 6*4*2 = 48
    int total = 0;
    for (int i = 0; i < BOARD_SIZE; ++i) total += b.pit(i);
    CHECK(total == HOLES * SEEDS_INIT * 2, "total de semillas == 48");

    // Jugador en turno
    CHECK(b.currentPlayer() == Player::P0, "turno inicial == P0");
}

// ─── Test 2: movimientos legales en apertura ──────────────────────────────────
void test_legal_moves_initial() {
    Board b;

    auto p0 = b.legalMoves(Player::P0);
    CHECK(p0.size() == 6, "P0 tiene 6 movimientos legales en apertura");

    auto p1 = b.legalMoves(Player::P1);
    CHECK(p1.size() == 6, "P1 tiene 6 movimientos legales en apertura");
}

// ─── Test 3: siembra básica desde índice 0 ────────────────────────────────────
void test_apply_move_pit0() {
    Board b;
    Board b2 = b.applyMove(0);

    // El hoyo 0 queda vacío
    CHECK(b2.pit(0) == 0, "hoyo 0 queda vacío tras mover");

    // Los hoyos 1-4 deben tener una semilla más (4 semillas sembradas)
    CHECK(b2.pit(1) == SEEDS_INIT + 1, "hoyo 1 == 5");
    CHECK(b2.pit(2) == SEEDS_INIT + 1, "hoyo 2 == 5");
    CHECK(b2.pit(3) == SEEDS_INIT + 1, "hoyo 3 == 5");
    CHECK(b2.pit(4) == SEEDS_INIT + 1, "hoyo 4 == 5");

    // Hoyos no alcanzados siguen igual
    CHECK(b2.pit(5) == SEEDS_INIT, "hoyo 5 sin cambio");

    // Total de semillas se conserva
    int total = 0;
    for (int i = 0; i < BOARD_SIZE; ++i) total += b2.pit(i);
    CHECK(total == HOLES * SEEDS_INIT * 2, "semillas totales se conservan");
}

// ─── Test 4: siembra omite kalaha del oponente ────────────────────────────────
void test_skip_opponent_store() {
    // Construimos una posición donde P0 mueve desde el hoyo 5 con suficientes
    // semillas para que la siembra "cruce" la kalaha de P1 (índice 13).
    // Hoyo 5 con 10 semillas: 5→K0(6)→7→8→9→10→11→12→[salta K1=13]→0→1→2
    // La última semilla (semilla 10) cae en hoyo 2 (vacío) y hoyo opuesto (10) tiene 1.
    // Esto causa captura: 1 (hoyo 2) + 1 (hoyo 10) = 2 → K0
    // K0 ya tenía 1 (de la siembra) → K0 final = 1 + 2 = 3
    Board::Pits pits{};
    pits[5]  = 10;
    pits[STORE_0] = 0;
    pits[STORE_1] = 0;
    // resto de hoyos vacíos para simplificar

    Board b(pits, Player::P0);
    Board b2 = b.applyMove(5);

    // La kalaha de P1 (índice 13) NO debe haber recibido semillas
    CHECK(b2.pit(STORE_1) == 0, "kalaha P1 no recibe semillas al cruzar");

    // Tras la captura: K0 recibe 1 (siembra a K0) + 1 (de hoyo 2) + 1 (de hoyo 10) = 3
    CHECK(b2.pit(STORE_0) == 3, "kalaha P0 recibe 3 semillas (1 siembra + 2 captura)");
}

// ─── Test 5: detección de terminal ───────────────────────────────────────────
void test_terminal_detection() {
    Board b;
    CHECK(!b.isTerminal(), "posición inicial no es terminal");

    // Construimos un tablero donde P0 no tiene semillas
    Board::Pits pits{};
    // P0: todos a 0
    pits[STORE_0] = 10;
    // P1: algunos hoyos con semillas
    pits[7] = 2; pits[8] = 3;
    pits[STORE_1] = 5;

    Board term(pits, Player::P1);
    CHECK(term.isTerminal(), "tablero con P0 vacío es terminal");
}

// ─── Test 6: score en posición terminal ──────────────────────────────────────
void test_score() {
    Board::Pits pits{};
    pits[STORE_0] = 25;
    pits[STORE_1] = 23;
    // ambos lados vacíos → terminal
    Board b(pits, Player::P0);
    CHECK(b.isTerminal(), "posición con lados vacíos es terminal");
    CHECK(b.score() == 2, "score == 25 - 23 == 2");
}

// ─── Test 7: constructor desde array personalizado ────────────────────────────
void test_custom_constructor() {
    // Posición de suite.txt: posición inicial codificada como array
    Board::Pits pits = {4,4,4,4,4,4, 0, 4,4,4,4,4,4, 0};
    Board b(pits, Player::P0);
    CHECK(b.store(Player::P0) == 0, "constructor personalizado: kalaha P0 == 0");
    CHECK(b.pit(3) == 4,            "constructor personalizado: hoyo 3 == 4");
    CHECK(!b.isTerminal(),          "constructor personalizado: no terminal");
}

// ─── Test 8: turno extra cuando cae en kalaha propia ───────────────────────
void test_extra_turn() {
    // Construimos una posición donde P0 puede sembrar y la última semilla
    // caerá exactamente en su kalaha (índice 6).
    // Hoyo 2 con 4 semillas: 2→3→4→5→6(kalaha)
    // Agregamos semillas en P1 para que la posición NO sea terminal después de sembrar.
    Board::Pits pits{};
    pits[2]  = 4;
    pits[7]  = 1;  // una semilla en P1 para que no sea terminal
    pits[STORE_0] = 0;
    pits[STORE_1] = 0;
    // resto vacío

    Board b(pits, Player::P0);
    Board b2 = b.applyMove(2);

    // La kalaha P0 debe tener 1 semilla (la que cayó)
    CHECK(b2.store(Player::P0) == 1, "kalaha P0 recibe 1 semilla tras turno extra");

    // El turno NO debe cambiar (turno extra)
    CHECK(b2.currentPlayer() == Player::P0, "turno extra: P0 sigue jugando");
}

// ─── Test 9: captura cuando cae en hoyo propio vacío con opuesto lleno ──────
void test_capture() {
    // Construimos una posición donde P0 siembra y la última semilla cae
    // en un hoyo propio vacío con semillas en el hoyo opuesto.
    // P0: hoyo 1 con 1 semilla
    // P1: hoyo 11 (opuesto a hoyo 1) con 3 semillas
    // Sembramos desde hoyo 1: 1→2(vacío, cae aquí) → pero espera, 1 semilla va a índice 2.
    // Mejor: hoyo 0 con 1 semilla, cae en hoyo 1 que estaba vacío, hoyo opuesto 11 tiene semillas.
    // Espera, hoyo 0 opuesto a 12, hoyo 1 opuesto a 11. Vamos a usar:
    // hoyo 1 con 1 semilla → cae en hoyo 2 (vacío) → hoyo opuesto a 2 es 10
    Board::Pits pits{};
    pits[1] = 1;   // P0 siembra desde aquí
    pits[2] = 0;   // vacío (destino de la semilla)
    pits[10] = 3;  // hoyo opuesto tiene 3 semillas
    pits[STORE_0] = 0;
    pits[STORE_1] = 0;
    // resto vacío

    Board b(pits, Player::P0);
    Board b2 = b.applyMove(1);

    // Tras la captura:
    // - hoyo 2 debe estar vacío
    CHECK(b2.pit(2) == 0, "hoyo 2 queda vacío tras captura");

    // - hoyo 10 (opuesto) debe estar vacío
    CHECK(b2.pit(10) == 0, "hoyo opuesto 10 queda vacío tras captura");

    // - kalaha P0 debe tener 1 + 3 = 4 (la semilla que cayó + 3 capturadas)
    CHECK(b2.store(Player::P0) == 4, "kalaha P0 tiene 1 + 3 = 4 semillas capturadas");

    // El turno debe cambiar (no hay turno extra en captura sin caer en kalaha)
    CHECK(b2.currentPlayer() == Player::P1, "turno cambia tras captura");
}

// ─── Test 10: sin captura si el hoyo opuesto está vacío ─────────────────────
void test_no_capture_if_opposite_empty() {
    // Posición donde la semilla cae en hoyo propio vacío, pero el opuesto está vacío
    // Agregamos semillas en P1 para que la posición NO sea terminal
    Board::Pits pits{};
    pits[1] = 1;   // P0 siembra desde aquí
    pits[2] = 0;   // vacío (destino)
    pits[10] = 0;  // hoyo opuesto también vacío (sin semillas para capturar)
    pits[7] = 1;   // una semilla en P1 para que no sea terminal
    pits[STORE_0] = 0;
    pits[STORE_1] = 0;

    Board b(pits, Player::P0);
    Board b2 = b.applyMove(1);

    // No debe haber captura
    CHECK(b2.pit(2) == 1, "hoyo 2 mantiene 1 semilla (sin captura)");
    CHECK(b2.pit(10) == 0, "hoyo 10 sigue vacío");
    CHECK(b2.store(Player::P0) == 0, "kalaha P0 sin cambios");
}

// ─────────────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "=== Suite de pruebas Board Kalah(6,4) ===\n\n";

    test_initial_state();
    test_legal_moves_initial();
    test_apply_move_pit0();
    test_skip_opponent_store();
    test_terminal_detection();
    test_score();
    test_custom_constructor();
    test_extra_turn();
    test_capture();
    test_no_capture_if_opposite_empty();

    std::cout << "\n--- Resultado: "
              << (tests_run - tests_failed) << "/" << tests_run
              << " pruebas pasaron";
    if (tests_failed > 0)
        std::cout << "  (" << tests_failed << " FALLARON)";
    std::cout << " ---\n";

    return tests_failed > 0 ? 1 : 0;
}
