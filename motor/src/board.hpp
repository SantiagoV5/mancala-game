#pragma once

#include <array>
#include <vector>
#include <stdexcept>
#include <string>
#include <sstream>
#include <ostream>

// ─────────────────────────────────────────────────────────────────────────────
// Kalah(6,4): 6 hoyos por jugador, 4 semillas iniciales por hoyo.
//
// Representación lineal (14 celdas):
//
//   índice  0 –  5  → hoyos del jugador 0 (izquierda → derecha)
//   índice  6       → kalaha del jugador 0
//   índice  7 – 12  → hoyos del jugador 1 (izquierda → derecha)
//   índice  13      → kalaha del jugador 1
//
// Este layout coincide exactamente con el formato de tests/suite.txt.
//
// Restricciones deliberadas en esta versión base:
//   • NO se aplica captura ni turno extra (se marcan con TODO).
//   • NO hay IA (Minimax / Alfa-Beta / MCTS).
//   • NO se usa OpenMP.
// ─────────────────────────────────────────────────────────────────────────────

namespace kalah {

// ── Constantes del juego ─────────────────────────────────────────────────────

inline constexpr int HOLES       = 6;    // hoyos por jugador
inline constexpr int SEEDS_INIT  = 4;    // semillas iniciales por hoyo
inline constexpr int STORE_0     = 6;    // índice de la kalaha del jugador 0
inline constexpr int STORE_1     = 13;   // índice de la kalaha del jugador 1
inline constexpr int BOARD_SIZE  = 14;   // total de celdas

// Jugadores
enum class Player : int { P0 = 0, P1 = 1 };

inline Player opponent(Player p) {
    return (p == Player::P0) ? Player::P1 : Player::P0;
}

// ── Clase Board ──────────────────────────────────────────────────────────────

class Board {
public:
    // Representación del tablero: array plano de 14 enteros.
    using Pits = std::array<int, BOARD_SIZE>;

    // ── Constructor ──────────────────────────────────────────────────────────

    // Crea un tablero en la posición inicial estándar de Kalah(6,4).
    Board()
        : pits_{}
        , current_player_(Player::P0)
    {
        reset();
    }

    // Crea un tablero a partir de un array de 14 valores (para pruebas / IA).
    // El jugador que mueve se indica explícitamente.
    explicit Board(const Pits& pits, Player to_move = Player::P0)
        : pits_(pits)
        , current_player_(to_move)
    {
        validate();
    }

    // ── Consultas básicas ────────────────────────────────────────────────────

    int  pit(int idx)      const { return pits_[idx]; }
    int  store(Player p)   const { return pits_[storeIndex(p)]; }
    Player currentPlayer() const { return current_player_; }
    const Pits& pits()     const { return pits_; }

    // Devuelve los índices (0-5 para P0, 7-12 para P1) de los hoyos
    // con al menos una semilla para el jugador dado.
    std::vector<int> legalMoves(Player p) const {
        std::vector<int> moves;
        moves.reserve(HOLES);
        int start = startIndex(p);
        for (int i = start; i < start + HOLES; ++i) {
            if (pits_[i] > 0)
                moves.push_back(i);
        }
        return moves;
    }

    // Equivalente usando el jugador en turno.
    std::vector<int> legalMoves() const {
        return legalMoves(current_player_);
    }

    // ── Estado terminal ──────────────────────────────────────────────────────

    // Un estado es terminal cuando alguno de los dos lados no tiene semillas
    // en sus hoyos (la kalaha no cuenta).
    bool isTerminal() const {
        return sideEmpty(Player::P0) || sideEmpty(Player::P1);
    }

    // Puntuación actual: diferencia store(P0) − store(P1).
    // Valor positivo favorece a P0; negativo favorece a P1.
    int score() const {
        return store(Player::P0) - store(Player::P1);
    }

    // ── Aplicar movimiento ───────────────────────────────────────────────────

    // Aplica el movimiento `pit_idx` para el jugador en turno y devuelve
    // el nuevo estado del tablero.  No modifica *this.
    //
    // Reglas implementadas:
    //   • Siembra en sentido antihorario (índices crecientes, circular).
    //   • Se omite la kalaha del oponente.
    //   • Turno extra si la última semilla cae en kalaha propia.
    //   • Captura si la última semilla cae en hoyo propio vacío
    //     con hoyo opuesto del rival no vacío.
    Board applyMove(int pit_idx) const {
        // Validación básica
        if (pit_idx < 0 || pit_idx >= BOARD_SIZE)
            throw std::out_of_range("pit_idx fuera de rango");
        if (pit_idx == STORE_0 || pit_idx == STORE_1)
            throw std::invalid_argument("no se puede mover desde una kalaha");
        if (playerOfPit(pit_idx) != current_player_)
            throw std::invalid_argument("el hoyo no pertenece al jugador en turno");
        if (pits_[pit_idx] == 0)
            throw std::invalid_argument("el hoyo está vacío");

        Board next = *this;
        int seeds = next.pits_[pit_idx];
        next.pits_[pit_idx] = 0;

        int idx = pit_idx;
        int opponent_store = storeIndex(opponent(current_player_));

        while (seeds > 0) {
            idx = (idx + 1) % BOARD_SIZE;
            if (idx == opponent_store)          // salta kalaha del oponente
                idx = (idx + 1) % BOARD_SIZE;
            next.pits_[idx]++;
            --seeds;
        }

        // Turno extra: si la última semilla cae en la kalaha propia
        bool extra_turn = (idx == storeIndex(current_player_));

        // Captura: si la última semilla cae en un hoyo propio que estaba vacío
        // (ahora tiene exactamente 1) y el hoyo opuesto tiene semillas
        bool is_own_pit = (idx >= startIndex(current_player_) && idx < startIndex(current_player_) + HOLES);
        bool lands_on_empty = (next.pits_[idx] == 1 && pits_[idx] == 0);  // pits_ es el estado anterior
        
        if (is_own_pit && lands_on_empty) {
            int opposite_idx = 12 - idx;  // fórmula válida para todos los hoyos (0-5 y 7-12)
            if (next.pits_[opposite_idx] > 0) {
                // Capturar: sumar ambos hoyos a la kalaha propia
                int store_idx = storeIndex(current_player_);
                next.pits_[store_idx] += next.pits_[idx] + next.pits_[opposite_idx];
                next.pits_[idx] = 0;
                next.pits_[opposite_idx] = 0;
            }
        }

        // Recoger semillas restantes si el juego terminó
        next.collectRemaining();

        // Cambio de turno (solo si no hay turno extra)
        if (!extra_turn) {
            next.current_player_ = opponent(current_player_);
        }

        return next;
    }

    // ── Reset ────────────────────────────────────────────────────────────────

    void reset() {
        pits_.fill(0);
        for (int i = 0; i < HOLES; ++i)      pits_[i]      = SEEDS_INIT; // P0
        for (int i = HOLES+1; i < STORE_1; ++i) pits_[i]   = SEEDS_INIT; // P1
        // kalahas quedan en 0
        current_player_ = Player::P0;
    }

    // ── Representación textual ───────────────────────────────────────────────

    // Imprime el tablero en la orientación clásica:
    //
    //   P1   [12][11][10][ 9][ 8][ 7]
    //   K1=X                      K0=Y
    //   P0    [ 0][ 1][ 2][ 3][ 4][ 5]
    //
    std::string toString() const {
        std::ostringstream os;
        os << "\n";
        // Fila superior: hoyos de P1 (de derecha a izquierda visualmente)
        os << "      P1 |";
        for (int i = STORE_1 - 1; i >= HOLES + 1; --i)
            os << " " << pad(pits_[i]);
        os << " |\n";

        // Kalahas
        os << "  K1=" << pad(store(Player::P1))
           << " |                  | K0=" << pad(store(Player::P0)) << "\n";

        // Fila inferior: hoyos de P0 (de izquierda a derecha)
        os << "      P0 |";
        for (int i = 0; i < HOLES; ++i)
            os << " " << pad(pits_[i]);
        os << " |\n";

        os << "  Turno: " << (current_player_ == Player::P0 ? "P0" : "P1") << "\n";
        return os.str();
    }

    friend std::ostream& operator<<(std::ostream& os, const Board& b) {
        return os << b.toString();
    }

    // ── Comparación (útil para tests) ────────────────────────────────────────
    bool operator==(const Board& o) const {
        return pits_ == o.pits_ && current_player_ == o.current_player_;
    }

private:
    Pits   pits_;
    Player current_player_;

    // ── Helpers estáticos ────────────────────────────────────────────────────

    static int storeIndex(Player p) {
        return (p == Player::P0) ? STORE_0 : STORE_1;
    }

    static int startIndex(Player p) {
        return (p == Player::P0) ? 0 : HOLES + 1;
    }

    static Player playerOfPit(int idx) {
        if (idx >= 0 && idx < STORE_0)        return Player::P0;
        if (idx > STORE_0 && idx < STORE_1)   return Player::P1;
        throw std::invalid_argument("índice es una kalaha, no un hoyo");
    }

    bool sideEmpty(Player p) const {
        int start = startIndex(p);
        for (int i = start; i < start + HOLES; ++i)
            if (pits_[i] > 0) return false;
        return true;
    }

    // Cuando el juego termina, el jugador que aún tiene semillas las recoge
    // en su kalaha (regla estándar de Kalah).
    void collectRemaining() {
        if (!isTerminal()) return;
        for (int i = 0; i < HOLES; ++i) {
            pits_[STORE_0] += pits_[i];
            pits_[i] = 0;
        }
        for (int i = HOLES + 1; i < STORE_1; ++i) {
            pits_[STORE_1] += pits_[i];
            pits_[i] = 0;
        }
    }

    // Valida que todos los valores sean no negativos (protege constructores de prueba).
    void validate() const {
        for (int v : pits_)
            if (v < 0) throw std::invalid_argument("semillas negativas no permitidas");
    }

    static std::string pad(int v) {
        std::string s = std::to_string(v);
        return (s.size() < 2) ? " " + s : s;
    }
};

} // namespace kalah
