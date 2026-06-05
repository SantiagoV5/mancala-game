// Suite de pruebas unitarias para Board (Kalah 6,4).
// Usa exclusivamente la API oficial de board.h.
//
// Casos cubiertos:
//   1. Estado inicial: semillas, kalahas a 0, total de semillas.
//   2. Movimientos legales: cada jugador tiene 6 en apertura.
//   3. Siembra básica: aplicar movimiento desde el hoyo 0.
//   4. La kalaha del oponente se omite en la siembra circular.
//   5. Detección de estado terminal.
//   6. Diferencia de kalahas en posición terminal.
//   7. Constructor desde State personalizado.
//   8. Turno extra cuando la última semilla cae en la propia kalaha.
//   9. Captura en hoyo propio vacío con opuesto no vacío.
//  10. Sin captura si el hoyo opuesto está vacío.

#include "board.h"

#include <iostream>
#include <string>
#include <vector>

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(cond, msg)                                                     \
    do {                                                                     \
        ++tests_run;                                                         \
        if (!(cond)) {                                                       \
            ++tests_failed;                                                  \
            std::cerr << "[FALLO] " << msg << "\n"                          \
                      << "        " << __FILE__ << ":" << __LINE__ << "\n"; \
        } else {                                                             \
            std::cout << "[OK]    " << msg << "\n";                        \
        }                                                                    \
    } while (0)

static Board::State empty_state() {
    Board::State state{};
    state.fill(0);
    return state;
}

static int total_seeds(const Board& board) {
    return board.pit_count(Board::Player::Player1) +
           board.pit_count(Board::Player::Player2) +
           board.store(Board::Player::Player1) +
           board.store(Board::Player::Player2);
}

void test_initial_state() {
    Board board;

    const Board::State& s = board.state();

    for (int i = Board::kPlayer1PitsStart; i < Board::kPlayer1Store; ++i) {
        CHECK(s[static_cast<std::size_t>(i)] == 4,
              "hoyo P1[" + std::to_string(i) + "] == 4");
    }

    CHECK(board.store(Board::Player::Player1) == 0,
          "kalaha P1 inicial == 0");
    CHECK(board.store(Board::Player::Player2) == 0,
          "kalaha P2 inicial == 0");

    for (int i = Board::kPlayer2PitsStart; i < Board::kPlayer2Store; ++i) {
        CHECK(s[static_cast<std::size_t>(i)] == 4,
              "hoyo P2[" + std::to_string(i) + "] == 4");
    }

    CHECK(board.pit_count(Board::Player::Player1) == 24,
          "P1 tiene 24 semillas en sus hoyos");
    CHECK(board.pit_count(Board::Player::Player2) == 24,
          "P2 tiene 24 semillas en sus hoyos");
    CHECK(total_seeds(board) == 48, "total de semillas == 48");
}

void test_legal_moves_initial() {
    Board board;

    const std::vector<int> expected_p1{0, 1, 2, 3, 4, 5};
    const std::vector<int> expected_p2{7, 8, 9, 10, 11, 12};

    CHECK(board.legal_moves(Board::Player::Player1) == expected_p1,
          "P1 tiene 6 movimientos legales en apertura");
    CHECK(board.legal_moves(Board::Player::Player2) == expected_p2,
          "P2 tiene 6 movimientos legales en apertura");
}

void test_apply_move_pit0() {
    Board board;
    Board next = board.apply_move(0, Board::Player::Player1);

    const Board::State& s = next.state();

    CHECK(s[0] == 0, "hoyo 0 queda vacío tras mover");
    CHECK(s[1] == 5, "hoyo 1 == 5");
    CHECK(s[2] == 5, "hoyo 2 == 5");
    CHECK(s[3] == 5, "hoyo 3 == 5");
    CHECK(s[4] == 5, "hoyo 4 == 5");
    CHECK(s[5] == 4, "hoyo 5 sin cambio");

    CHECK(next.store(Board::Player::Player1) == 0,
          "kalaha P1 sin cambio tras mover desde 0");
    CHECK(next.store(Board::Player::Player2) == 0,
          "kalaha P2 sin cambio tras mover desde 0");
    CHECK(total_seeds(next) == 48, "se conservan las 48 semillas");
}

void test_skip_opponent_store() {
    Board::State state = empty_state();
    state[0] = 1;   // evita que el tablero quede terminal
    state[5] = 8;   // cruza la kalaha rival y termina en el hoyo 0

    Board board(state);
    Board next = board.apply_move(5, Board::Player::Player1);

    CHECK(next.state()[13] == 0, "la kalaha de P2 no recibe semillas");
    CHECK(next.state()[6] == 1, "la kalaha de P1 recibe 1 semilla");
    CHECK(next.state()[0] == 2, "hoyo 0 queda con 2 semillas");
    CHECK(total_seeds(next) == 9, "se conservan las semillas del estado de prueba");
    CHECK(!next.is_terminal(), "el estado resultante no es terminal");
}

void test_terminal_detection() {
    Board board;
    CHECK(!board.is_terminal(), "la posición inicial no es terminal");

    Board::State state = empty_state();
    state[7] = 2;
    state[8] = 3;
    state[Board::kPlayer2Store] = 5;

    Board terminal(state);
    CHECK(terminal.pit_count(Board::Player::Player1) == 0,
          "P1 no tiene semillas en sus hoyos");
    CHECK(terminal.pit_count(Board::Player::Player2) == 5,
          "P2 conserva semillas en sus hoyos");
    CHECK(terminal.is_terminal(), "posición con un lado vacío es terminal");
}

void test_terminal_store_difference() {
    Board::State state = empty_state();
    state[Board::kPlayer1Store] = 25;
    state[Board::kPlayer2Store] = 23;

    Board terminal(state);
    CHECK(terminal.is_terminal(), "posición con ambos lados vacíos es terminal");
    CHECK(terminal.store(Board::Player::Player1) -
              terminal.store(Board::Player::Player2) == 2,
          "diferencia de kalahas == 2");
    CHECK(terminal.pit_count(Board::Player::Player1) == 0,
          "P1 no tiene semillas en hoyos terminales");
    CHECK(terminal.pit_count(Board::Player::Player2) == 0,
          "P2 no tiene semillas en hoyos terminales");
}

void test_custom_constructor() {
    Board::State state = {4, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 4, 4, 0};
    Board board(state);

    CHECK(board.store(Board::Player::Player1) == 0,
          "constructor personalizado: kalaha P1 == 0");
    CHECK(board.store(Board::Player::Player2) == 0,
          "constructor personalizado: kalaha P2 == 0");
    CHECK(board.state()[3] == 4, "constructor personalizado: hoyo 3 == 4");
    CHECK(board.pit_count(Board::Player::Player1) == 24,
          "constructor personalizado: P1 tiene 24 semillas");
    CHECK(board.pit_count(Board::Player::Player2) == 24,
          "constructor personalizado: P2 tiene 24 semillas");
    CHECK(!board.is_terminal(), "constructor personalizado: no terminal");
}

void test_extra_turn() {
    Board::State state = empty_state();
    state[0] = 1;   // evita terminal al final
    state[2] = 4;   // 2 -> 3 -> 4 -> 5 -> 6 (kalaha propia)
    state[7] = 1;   // evita que el tablero sea terminal por el lado rival

    Board board(state);
    bool extra_turn = false;
    Board next = board.apply_move(2, Board::Player::Player1, &extra_turn);

    CHECK(extra_turn, "la última semilla en la propia kalaha concede turno extra");
    CHECK(next.store(Board::Player::Player1) == 1,
          "kalaha P1 recibe 1 semilla");
    CHECK(next.state()[6] == 1, "la kalaha P1 queda con 1");
    CHECK(next.pit_count(Board::Player::Player1) == 4,
          "P1 conserva cuatro semillas en hoyos");
    CHECK(next.pit_count(Board::Player::Player2) == 1,
          "P2 conserva una semilla en un hoyo");
    CHECK(!next.is_terminal(), "el estado resultante no es terminal");
}

void test_capture() {
    Board::State state = empty_state();
    state[0] = 1;   // evita terminal después del movimiento
    state[1] = 1;   // se mueve desde aquí
    state[7] = 1;   // evita que el lado rival quede vacío
    state[10] = 3;  // opuesto a 2

    Board board(state);
    bool extra_turn = false;
    Board next = board.apply_move(1, Board::Player::Player1, &extra_turn);

    CHECK(!extra_turn, "la captura no concede turno extra");
    CHECK(next.state()[2] == 0, "hoyo 2 queda vacío tras capturar");
    CHECK(next.state()[10] == 0, "hoyo opuesto 10 queda vacío tras capturar");
    CHECK(next.store(Board::Player::Player1) == 4,
          "kalaha P1 recibe 1 + 3 semillas");
    CHECK(next.pit_count(Board::Player::Player1) == 1,
          "P1 conserva una semilla en otro hoyo");
    CHECK(next.pit_count(Board::Player::Player2) == 1,
          "P2 conserva una semilla en otro hoyo");
    CHECK(!next.is_terminal(), "el estado resultante no es terminal");
}

void test_no_capture_if_opposite_empty() {
    Board::State state = empty_state();
    state[0] = 1;   // evita terminal después del movimiento
    state[1] = 1;   // se mueve desde aquí
    state[10] = 0;  // opuesto vacío
    state[7] = 1;   // evita terminal por el lado rival

    Board board(state);
    Board next = board.apply_move(1, Board::Player::Player1);

    CHECK(next.state()[2] == 1, "hoyo 2 conserva 1 semilla (sin captura)");
    CHECK(next.state()[10] == 0, "hoyo 10 sigue vacío");
    CHECK(next.store(Board::Player::Player1) == 0, "kalaha P1 sin cambios");
    CHECK(next.pit_count(Board::Player::Player1) == 2,
          "P1 conserva dos semillas en sus hoyos");
    CHECK(next.pit_count(Board::Player::Player2) == 1,
          "P2 conserva una semilla en un hoyo");
    CHECK(!next.is_terminal(), "el estado resultante no es terminal");
}

int main() {
    std::cout << "=== Suite de pruebas Board Kalah(6,4) ===\n\n";

    test_initial_state();
    test_legal_moves_initial();
    test_apply_move_pit0();
    test_skip_opponent_store();
    test_terminal_detection();
    test_terminal_store_difference();
    test_custom_constructor();
    test_extra_turn();
    test_capture();
    test_no_capture_if_opposite_empty();

    std::cout << "\n--- Resultado: " << (tests_run - tests_failed)
              << "/" << tests_run << " pruebas pasaron";
    if (tests_failed > 0) {
        std::cout << "  (" << tests_failed << " FALLARON)";
    }
    std::cout << " ---\n";

    return tests_failed > 0 ? 1 : 0;
}