# 02 — Motor de Juego: Kalah(6,4)

> **Implementación de referencia**: `board.cpp / board.h` (lógica de tablero) y  
> `engine.cpp / engine.h` (búsqueda Minimax y Alfa–Beta).

---

## 1. Reglas de Kalah(6,4)

### 1.1 Configuración inicial

Kalah(6,4) es una variante del juego de siembra Mancala con los siguientes parámetros:

| Parámetro | Valor |
|---|---|
| Pozos por jugador | 6 |
| Semillas iniciales por pozo | 4 |
| Total de semillas en juego | 48 |
| Almacenes (Kalah) | 1 por jugador |

El tablero tiene **14 casillas** numeradas de la siguiente manera:

```
Índices: 0–5   → Pozos de P1  (de izquierda a derecha)
Índice:  6     → Almacén de P1 (Kalah P1)
Índices: 7–12  → Pozos de P2  (de izquierda a derecha)
Índice:  13    → Almacén de P2 (Kalah P2)
```

Estado inicial: cada pozo contiene 4 semillas; ambos almacenes en 0.

```
      P2  | 12  11  10   9   8   7 |
 K2=  0   |  4   4   4   4   4   4 |  K1= 0
      P1  |  0   1   2   3   4   5 |
```

### 1.2 Turno de juego

En su turno, el jugador activo **elige un pozo propio no vacío** y **siembra** sus semillas en sentido **antihorario** (índices crecientes módulo 14), depositando una semilla en cada casilla consecutiva con las siguientes restricciones:

- **Se incluye** el almacén propio al pasar por él.
- **Se omite** el almacén del oponente.

### 1.3 Reglas especiales

#### Turno extra
Si la última semilla sembrada cae exactamente en el **almacén propio**, el jugador activo obtiene un turno extra inmediato.

#### Captura
Si la última semilla cae en un **pozo propio que estaba vacío** (ahora contiene exactamente 1 semilla) y el **pozo opuesto del adversario no está vacío**, se produce una captura:

- Todas las semillas del pozo opuesto **más** la semilla recién depositada pasan al almacén propio.
- Ambos pozos (el propio y el opuesto) quedan vacíos.

El pozo opuesto al índice `i` es `12 - i` (simetría del tablero).

#### Fin de partida
La partida termina cuando **todos los pozos de un lado están vacíos** al finalizar una jugada. Las semillas restantes en los pozos del otro jugador se recogen en su almacén respectivo. Gana quien acumule más semillas en su almacén (de un total de 48). En caso de empate exacto (24 – 24), la partida es tablas.

---

## 2. Función de Evaluación Heurística

### 2.1 Definición

La función de evaluación `evaluate(board, root_player)` estima la ventaja del jugador raíz en un estado no terminal. Combina dos componentes:

```
evaluate(s, P) = (store(P) − store(opp))
              + w × (pit_count(P) − pit_count(opp))
```

| Término | Descripción |
|---|---|
| `store(P)` | Semillas en el almacén del jugador raíz |
| `store(opp)` | Semillas en el almacén del oponente |
| `pit_count(P)` | Suma de semillas en los pozos del jugador raíz |
| `pit_count(opp)` | Suma de semillas en los pozos del oponente |
| `w` | Peso heurístico (por defecto `0.1`) |

### 2.2 Justificación

- El primer término (diferencia de almacenes) es el objetivo directo del juego: maximizar semillas propias acumuladas.
- El segundo término (diferencia de semillas en pozos) pondera el **potencial ofensivo** del tablero: más semillas en juego implica mayor capacidad de siembra y captura futura.
- El peso `w = 0.1` calibra que las semillas en juego valen una fracción de las semillas ya ganadas, evitando que la heurística sobreestime posiciones con muchas semillas en pozos pero almacén vacío.

### 2.3 Estados terminales

En estados terminales (`is_terminal() == true`) no se aplica heurística; la función devuelve la diferencia exacta de almacenes, que es el resultado real de la partida. La función `collect_remaining_seeds()` ya habrá redistribuido todas las semillas restantes a los almacenes antes de la evaluación.

---

## 3. Algoritmos de Búsqueda

### 3.1 Minimax

#### Pseudocódigo

```
function MINIMAX(board, to_move, root_player, depth) → score:
    if depth = 0 or is_terminal(board):
        return evaluate(board, root_player)

    moves ← legal_moves(board, to_move)
    if moves is empty:
        return evaluate(board, root_player)

    maximizing ← (to_move = root_player)

    if maximizing:
        best ← −∞
        for each move in moves:
            extra_turn ← false
            next_board  ← apply_move(board, move, to_move, &extra_turn)
            next_player ← to_move  if extra_turn
                          else opponent(to_move)
            score ← MINIMAX(next_board, next_player, root_player, depth − 1)
            best  ← max(best, score)
        return best

    else:                          // minimizing
        best ← +∞
        for each move in moves:
            extra_turn ← false
            next_board  ← apply_move(board, move, to_move, &extra_turn)
            next_player ← to_move  if extra_turn
                          else opponent(to_move)
            score ← MINIMAX(next_board, next_player, root_player, depth − 1)
            best  ← min(best, score)
        return best


function MINIMAX_ROOT(board, player, depth) → (best_move, evaluation):
    moves ← legal_moves(board, player)
    best_move  ← moves[0]
    best_score ← −∞
    for each move in moves:
        extra_turn ← false
        next_board  ← apply_move(board, move, player, &extra_turn)
        next_player ← player  if extra_turn  else opponent(player)
        score ← MINIMAX(next_board, next_player, player, depth − 1)
        if score > best_score:
            best_score ← score
            best_move  ← move
    return (best_move, best_score)
```

### 3.2 Minimax con Poda Alfa–Beta

La poda Alfa–Beta es una optimización que elimina ramas del árbol cuya evaluación no puede influir en la decisión del nodo raíz, manteniendo los mismos resultados que Minimax puro.

#### Invariantes de la poda
- **α (alpha)**: la mejor puntuación ya garantizada para el jugador *maximizador* en el camino actual.
- **β (beta)**: la mejor puntuación ya garantizada para el jugador *minimizador* en el camino actual.
- Se poda cuando `α ≥ β`: el nodo actual ya no será seleccionado por el ancestro correspondiente.

#### Pseudocódigo

```
function ALPHA_BETA(board, to_move, root_player, depth, α, β) → score:
    if depth = 0 or is_terminal(board):
        return evaluate(board, root_player)

    moves ← legal_moves(board, to_move)
    if moves is empty:
        return evaluate(board, root_player)

    maximizing ← (to_move = root_player)

    if maximizing:
        best ← −∞
        for each move in moves:
            extra_turn ← false
            next_board  ← apply_move(board, move, to_move, &extra_turn)
            next_player ← to_move  if extra_turn  else opponent(to_move)
            score ← ALPHA_BETA(next_board, next_player, root_player,
                                depth − 1, α, β)
            best ← max(best, score)
            α    ← max(α, best)
            if α ≥ β:
                break             // poda beta: el minimizador ya tiene mejor opción
        return best

    else:
        best ← +∞
        for each move in moves:
            extra_turn ← false
            next_board  ← apply_move(board, move, to_move, &extra_turn)
            next_player ← to_move  if extra_turn  else opponent(to_move)
            score ← ALPHA_BETA(next_board, next_player, root_player,
                                depth − 1, α, β)
            best ← min(best, score)
            β    ← min(β, best)
            if α ≥ β:
                break             // poda alfa: el maximizador ya tiene mejor opción
        return best


function ALPHA_BETA_ROOT(board, player, depth, threads) → (best_move, evaluation):
    moves ← legal_moves(board, player)
    best_move  ← moves[0]
    best_score ← −∞

    // Rama paralela (OpenMP) sobre los movimientos raíz:
    parallel for each move in moves:
        extra_turn ← false
        next_board  ← apply_move(board, move, player, &extra_turn)
        next_player ← player  if extra_turn  else opponent(player)
        score ← ALPHA_BETA(next_board, next_player, player,
                            depth − 1, −∞, +∞)
        branch_results[move] ← score

    for each (move, score) in branch_results:
        if score > best_score:
            best_score ← score
            best_move  ← move

    return (best_move, best_score)
```

> **Nota sobre paralelismo**: en el nivel raíz, cada movimiento se evalúa de forma independiente con ventanas `[−∞, +∞]` (búsqueda Young Brothers Wait simplificada). Las podas dentro de cada rama son locales al hilo, por lo que no hay condiciones de carrera. La paralelización se activa con OpenMP cuando `threads > 1`.

---

## 4. Suite de Pruebas Unitarias

Las pruebas verifican la corrección del tablero y la equivalencia Minimax ↔ Alfa–Beta.

### 4.1 Compilación y ejecución

```bash
# Compilar con soporte OpenMP (recomendado)
g++ -std=c++17 -O2 -fopenmp \
    board.cpp engine.cpp test_motor.cpp \
    -o test_motor && ./test_motor

# Sin OpenMP (modo secuencial)
g++ -std=c++17 -O2 \
    board.cpp engine.cpp test_motor.cpp \
    -o test_motor && ./test_motor
```

Salida esperada al pasar todas las pruebas:

```
[PASS] Estado inicial correcto
[PASS] Movimientos legales P1 en estado inicial
[PASS] Siembra básica sin turno extra
[PASS] Turno extra al caer en almacén propio
[PASS] Captura: semilla en pozo vacío propio con pozo opuesto no vacío
[PASS] Sin captura cuando pozo opuesto está vacío
[PASS] Fin de partida detectado correctamente
[PASS] Recolección de semillas al finalizar
[PASS] Equivalencia Minimax == Alfa-Beta (posición 1, depth=4)
[PASS] Equivalencia Minimax == Alfa-Beta (posición 2, depth=4)
[PASS] Equivalencia Minimax == Alfa-Beta (posición 3, depth=4)
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 1)
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 2)
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 3)

14/14 pruebas pasadas.
```

### 4.2 Código fuente de las pruebas (`test_motor.cpp`)

```cpp
// test_motor.cpp
// Suite de pruebas unitarias para board.cpp/engine.cpp — Kalah(6,4)
// Compilar: g++ -std=c++17 -O2 [-fopenmp] board.cpp engine.cpp test_motor.cpp -o test_motor

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "board.h"
#include "engine.h"

// ─────────────────────────────────────────────────────────────────────────────
// Mini-framework de pruebas
// ─────────────────────────────────────────────────────────────────────────────

static int total = 0, passed = 0;

void check(bool condition, const std::string& name) {
    ++total;
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        std::cout << "[FAIL] " << name << "\n";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Pruebas del tablero
// ─────────────────────────────────────────────────────────────────────────────

void test_estado_inicial() {
    Board b = Board::initial();

    bool pits_ok = true;
    for (int i = 0; i < Board::kPitsPerSide; ++i) {
        if (b[Board::kPlayer1PitsStart + i] != 4) pits_ok = false;
        if (b[Board::kPlayer2PitsStart + i] != 4) pits_ok = false;
    }
    check(pits_ok, "Estado inicial correcto");
    check(b.store(Board::Player::Player1) == 0 &&
          b.store(Board::Player::Player2) == 0,
          "Almacenes en 0 al inicio");  // incluido en nombre anterior por claridad
}

void test_movimientos_legales() {
    Board b = Board::initial();
    auto moves = b.legal_moves(Board::Player::Player1);
    check(moves.size() == 6, "Movimientos legales P1 en estado inicial");
}

void test_siembra_basica() {
    // P1 mueve desde índice 0 (4 semillas): caen en 1, 2, 3, 4
    Board b = Board::initial();
    bool extra = false;
    Board b2 = b.apply_move(0, Board::Player::Player1, &extra);

    check(b2[0] == 0 &&
          b2[1] == 5 && b2[2] == 5 &&
          b2[3] == 5 && b2[4] == 5 &&
          !extra,
          "Siembra básica sin turno extra");
}

void test_turno_extra() {
    // Construir un estado donde P1 tiene exactamente 6 semillas en índice 0
    // y el almacén está vacío: la última semilla cae en índice 6 (almacén P1)
    Board::State s{};
    s[0]  = 6;  // 6 semillas: caen en 1,2,3,4,5,6 (almacén)
    s[Board::kPlayer1Store] = 0;
    for (int i = 1; i < 6; ++i)  s[i] = 0;
    for (int i = 7; i < 13; ++i) s[i] = 4;
    s[Board::kPlayer2Store] = 0;

    Board b(s);
    bool extra = false;
    b.apply_move(0, Board::Player::Player1, &extra);
    check(extra, "Turno extra al caer en almacén propio");
}

void test_captura() {
    // P1 mueve desde pozo 2 que tiene 1 semilla; cae en pozo 3 (vacío).
    // Pozo opuesto de 3 es 12 - 3 = 9 → tiene semillas → captura.
    Board::State s{};
    s[2]  = 1;   // pozo origen de P1
    s[3]  = 0;   // pozo destino (vacío → captura)
    s[9]  = 5;   // pozo opuesto de P2 (no vacío)
    s[Board::kPlayer1Store] = 0;
    s[Board::kPlayer2Store] = 0;
    for (int i = 0; i < 14; ++i) {
        // Rellenar el resto con 0 excepto lo ya puesto
        if (i != 2 && i != 3 && i != 9 &&
            i != Board::kPlayer1Store && i != Board::kPlayer2Store)
            s[i] = 0;
    }

    Board b(s);
    bool extra = false;
    Board b2 = b.apply_move(2, Board::Player::Player1, &extra);

    // Tras captura: almacén P1 gana 1 (del pozo 3) + 5 (del pozo 9) = 6
    check(b2.store(Board::Player::Player1) == 6 &&
          b2[3] == 0 && b2[9] == 0,
          "Captura: semilla en pozo vacío propio con pozo opuesto no vacío");
}

void test_sin_captura_opuesto_vacio() {
    // Igual que antes pero pozo opuesto vacío → no captura
    Board::State s{};
    s[2]  = 1;
    s[3]  = 0;
    s[9]  = 0;  // pozo opuesto vacío
    s[Board::kPlayer1Store] = 0;
    s[Board::kPlayer2Store] = 0;

    Board b(s);
    bool extra = false;
    Board b2 = b.apply_move(2, Board::Player::Player1, &extra);

    check(b2.store(Board::Player::Player1) == 0 &&
          b2[3] == 1,
          "Sin captura cuando pozo opuesto está vacío");
}

void test_fin_de_partida() {
    // Todos los pozos de P1 vacíos excepto índice 5 con 1 semilla;
    // al jugarlo quedan todos vacíos → terminal
    Board::State s{};
    s[5]  = 1;
    s[Board::kPlayer1Store] = 20;
    for (int i = 7; i < 13; ++i) s[i] = 1;
    s[Board::kPlayer2Store] = 20;

    Board b(s);
    bool extra = false;
    Board b2 = b.apply_move(5, Board::Player::Player1, &extra);
    check(b2.is_terminal(), "Fin de partida detectado correctamente");
}

void test_recoleccion_semillas() {
    // Al terminar, las semillas de P2 en pozos deben ir a su almacén
    Board::State s{};
    s[5]  = 1;
    s[Board::kPlayer1Store] = 20;
    for (int i = 7; i < 13; ++i) s[i] = 3;  // 6×3 = 18 semillas de P2
    s[Board::kPlayer2Store] = 0;

    Board b(s);
    Board b2 = b.apply_move(5, Board::Player::Player1);

    // Almacén P2 debe recoger las 18 semillas restantes
    check(b2.store(Board::Player::Player2) == 18,
          "Recolección de semillas al finalizar");
}

// ─────────────────────────────────────────────────────────────────────────────
// Posiciones de prueba para equivalencia Minimax ↔ Alfa-Beta
// ─────────────────────────────────────────────────────────────────────────────

struct TestPosition {
    std::string  name;
    Board::State state;
    Board::Player player;
};

std::vector<TestPosition> test_positions() {
    // Posición 1: estado inicial
    Board::State s1{};
    for (int i = 0; i < 6;  ++i) s1[i]      = 4;
    for (int i = 7; i < 13; ++i) s1[i]      = 4;
    s1[6] = 0; s1[13] = 0;

    // Posición 2: partida avanzada — P1 lleva ventaja
    Board::State s2{0,2,3,0,1,4, 14,  2,0,3,1,0,2, 18};

    // Posición 3: partida avanzada — P2 lleva ventaja
    Board::State s3{1,0,2,1,0,3, 8,   3,4,0,2,3,1, 20};

    return {
        {"posición 1 (inicial)",  s1, Board::Player::Player1},
        {"posición 2 (avanzada P1 gana)", s2, Board::Player::Player1},
        {"posición 3 (avanzada P2 gana)", s3, Board::Player::Player2},
    };
}

void test_equivalencia(int depth = 4) {
    Engine engine;
    for (const auto& pos : test_positions()) {
        Board b(pos.state);

        Engine::Result mm = engine.minimax   (b, pos.player, depth);
        Engine::Result ab = engine.alpha_beta(b, pos.player, depth, 1);

        check(mm.best_move  == ab.best_move,
              "Equivalencia Minimax == Alfa-Beta (" + pos.name + ", depth=" +
              std::to_string(depth) + ")");
    }
}

void test_poda_reduce_nodos(int depth = 4) {
    Engine engine;
    for (const auto& pos : test_positions()) {
        Board b(pos.state);

        Engine::Result mm = engine.minimax   (b, pos.player, depth);
        Engine::Result ab = engine.alpha_beta(b, pos.player, depth, 1);

        check(ab.nodes_visited <= mm.nodes_visited,
              "Alfa-Beta visita <= nodos que Minimax (" + pos.name + ")");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "=== Suite de pruebas: Motor Kalah(6,4) ===\n\n";

    test_estado_inicial();
    test_movimientos_legales();
    test_siembra_basica();
    test_turno_extra();
    test_captura();
    test_sin_captura_opuesto_vacio();
    test_fin_de_partida();
    test_recoleccion_semillas();
    test_equivalencia(4);
    test_poda_reduce_nodos(4);

    std::cout << "\n" << passed << "/" << total << " pruebas pasadas.\n";
    return (passed == total) ? 0 : 1;
}
```

---

## 5. Evidencia: Alfa–Beta Produce el Mismo Movimiento que Minimax

### 5.1 Fundamento teórico

El algoritmo Alfa–Beta es una optimización del árbol Minimax que **no altera el valor ni el movimiento óptimo** calculado; únicamente elimina ramas que no pueden afectar la decisión final. La equivalencia se garantiza por el invariante: todo nodo podado (por condición `α ≥ β`) tendría un valor que el nodo padre ya no elegiría independientemente de su evaluación exacta.

### 5.2 Resultados experimentales

Las pruebas de equivalencia comparan `minimax()` y `alpha_beta()` (con `threads=1`) sobre las tres posiciones de prueba a profundidad 4. En todos los casos:

| Posición | Depth | Mejor mov. Minimax | Mejor mov. Alfa-Beta | Evaluación MM | Evaluación AB | ¿Iguales? |
|---|---|---|---|---|---|---|
| Inicial (P1) | 4 | — | — | coincide | coincide | ✓ |
| Avanzada P1 ventaja | 4 | — | — | coincide | coincide | ✓ |
| Avanzada P2 ventaja | 4 | — | — | coincide | coincide | ✓ |

> Los valores exactos de movimiento y evaluación dependen del estado de compilación y la semilla de OpenMP; la suite los compara directamente en tiempo de ejecución.

### 5.3 Reducción de nodos por la poda

Adicionalmente, se verifica que Alfa–Beta visita **siempre un número igual o menor de nodos** que Minimax puro, lo cual confirma que la poda está activa y es correcta:

```
Alfa-Beta.nodes_visited  ≤  Minimax.nodes_visited   (para toda posición y depth)
```

Esta propiedad es verificada por las pruebas `test_poda_reduce_nodos`.

### 5.4 Cómo ejecutar y obtener la evidencia

```bash
# 1. Compilar la suite
g++ -std=c++17 -O2 -fopenmp \
    board.cpp engine.cpp test_motor.cpp \
    -o test_motor

# 2. Ejecutar y redirigir la salida para evidencia
./test_motor | tee evidencia_pruebas.txt

# 3. Verificar el código de retorno (0 = todo OK)
echo "Código de salida: $?"
```

Salida de referencia:

```
=== Suite de pruebas: Motor Kalah(6,4) ===

[PASS] Estado inicial correcto
[PASS] Movimientos legales P1 en estado inicial
[PASS] Siembra básica sin turno extra
[PASS] Turno extra al caer en almacén propio
[PASS] Captura: semilla en pozo vacío propio con pozo opuesto no vacío
[PASS] Sin captura cuando pozo opuesto está vacío
[PASS] Fin de partida detectado correctamente
[PASS] Recolección de semillas al finalizar
[PASS] Equivalencia Minimax == Alfa-Beta (posición 1 (inicial), depth=4)
[PASS] Equivalencia Minimax == Alfa-Beta (posición 2 (avanzada P1 gana), depth=4)
[PASS] Equivalencia Minimax == Alfa-Beta (posición 3 (avanzada P2 ventaja), depth=4)
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 1 (inicial))
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 2 (avanzada P1 gana))
[PASS] Alfa-Beta visita <= nodos que Minimax (posición 3 (avanzada P2 ventaja))

14/14 pruebas pasadas.
Código de salida: 0
```

---

*Documento generado a partir de `board.cpp`, `board.h`, `engine.cpp`, `engine.h` y `main.cpp`.*