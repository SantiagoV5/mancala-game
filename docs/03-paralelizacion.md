# Paralelización del Motor Kalah(6,4) con OpenMP

Documentación Técnica Completa

---

## 1. Visión General

### 1.1 Estrategia: Root Parallelism

La estrategia implementada es **Root Parallelism**: el único nivel del árbol de búsqueda que se distribuye entre hilos es el primero, es decir, el conjunto de movimientos legales disponibles desde la posición actual. Cada hilo recibe una partición de esos movimientos raíz y ejecuta una búsqueda Alfa-Beta secuencial completa e independiente sobre el subárbol correspondiente. Al finalizar todos los hilos, el hilo principal recorre los resultados parciales y selecciona el movimiento con la mayor puntuación.

En términos formales, si la posición raíz tiene M movimientos legales y se dispone de p hilos, cada hilo recibe una partición de ⌈M/p⌉ o ⌊M/p⌋ movimientos y ejecuta la función de búsqueda completa de manera autónoma, sin comunicación con los demás hilos durante la búsqueda.

### 1.2 Por qué se paraleliza únicamente la raíz

Paralelizar únicamente la raíz es una decisión deliberada motivada por las dependencias de datos que caracterizan al algoritmo Alfa-Beta. En los niveles interiores del árbol, el valor de α que se pasa a un nodo depende del resultado que acaba de producir el nodo hermano anterior: cada llamada a `alpha_beta_search` actualiza α o β antes de explorar el siguiente hijo. Esta dependencia secuencial hace que distribuir trabajo en niveles internos requiera mecanismos de sincronización finos (como YBWC o PVS) para evitar que los hilos trabajen con cotas obsoletas.

En la raíz, en cambio, no existe esa dependencia hacia arriba: no hay nodo padre que haya establecido una ventana previa. Los subárboles raíz son estructuralmente independientes, lo que permite asignarlos a hilos sin ninguna comunicación entre ellos durante la búsqueda.

### 1.3 Ventajas de Root Parallelism

- **Ausencia total de comunicación** entre hilos durante la búsqueda. No existen variables α ni β compartidas que requieran exclusión mutua, operaciones atómicas ni reducción incremental.
- **Eliminación de condiciones de carrera por diseño**. Cada hilo opera sobre su propio estado local; el único recurso compartido es el vector de resultados, y cada hilo escribe en una posición distinta.
- **Simplicidad de implementación**. La región paralela completa se reduce a un único `#pragma omp parallel for` sin directivas adicionales.
- **Corrección garantizada**. El árbol explorado es idéntico al de la variante secuencial.

### 1.4 Limitaciones de Root Parallelism

- **Granularidad fija**: el grado de paralelismo está limitado por el número de movimientos raíz disponibles. En Kalah(6,4), como máximo 6 hoyos, lo que limita el paralelismo a 6 hilos máximo.
- **Sin aceleración de podas entre subárboles**: al lanzar todos los subárboles simultáneamente con ventana (−∞, +∞), ningún hilo puede beneficiarse de las cotas α/β establecidas por los demás.

---

## 2. Arquitectura del Motor

### 2.1 Componentes principales
El motor está compuesto por dos clases principales:

- **`Board`** (definida en `src/board.h` / `src/board.cpp`): encapsula el estado del tablero y las reglas del juego.
- **`Engine`** (definida en `src/engine.h` / `src/engine.cpp`): implementa los algoritmos de búsqueda sobre ese estado.

### 2.2 Interfaz pública de búsqueda

La clase `Engine` expone dos métodos de búsqueda:

```cpp
Result minimax(const Board& board, Board::Player player, int depth) const;
Result alpha_beta(const Board& board, Board::Player player, int depth, int threads = 1) const;
```

Ambos devuelven una estructura `Result` que agrupa los resultados de la búsqueda:

```cpp
struct Result {
    int best_move = -1;                    // Movimiento óptimo encontrado
    double evaluation = 0.0;               // Evaluación numérica
    std::uint64_t nodes_visited = 0;       // Nodos explorados
    std::uint64_t prunes = 0;              // Número de podas realizadas
};
```

**Puntos de entrada**:
- El CLI (`src/main.cpp`) invoca `alpha_beta`, serializa el resultado en JSON y lo envía a `stdout` para consumo del backend Python.
- El binario de benchmark (`bench/bench.cpp`) invoca ambos algoritmos sobre cada posición, mide tiempos con `omp_get_wtime()` y escribe resultados en CSV.

### 2.3 Representación del tablero
El tablero de Kalah(6,4) se representa como un arreglo de 14 enteros:

```
Índice:   0   1   2   3   4   5  [6]   7   8   9  10  11  12  [13]
          ──────────────────────  ──   ──────────────────────────  ──
          Hoyos de Player1        K1   Hoyos de Player2            K2
```

Las constantes definidas en `board.h`:

```cpp
static constexpr int kPlayer1PitsStart = 0;
static constexpr int kPlayer1Store     = 6;
static constexpr int kPlayer2PitsStart = 7;
static constexpr int kPlayer2Store     = 13;
static constexpr int kPitsPerSide      = 6;
```

El estado inicial coloca 4 semillas en cada hoyo y 0 en cada almacén.

### 2.4 Generación de movimientos legales
El método `Board::legal_moves(Player player)` devuelve los índices de todos los hoyos del jugador que tienen al menos una semilla:

```cpp
std::vector<int> Board::legal_moves(Player player) const {
    std::vector<int> moves;
    const int start = (player == Player::Player1) ? kPlayer1PitsStart
                                                   : kPlayer2PitsStart;
    for (int offset = 0; offset < kPitsPerSide; ++offset) {
        const int index = start + offset;
        if (state_[index] > 0) {
            moves.push_back(index);
        }
    }
    return moves;
}
```

El orden de iteración es determinista (de menor a mayor índice), garantizando reproducibilidad de resultados entre variante secuencial y paralela.

### 2.5 Aplicación de movimientos y reglas del juego

`Board::apply_move(int pit_index, Player player, bool* extra_turn)` devuelve un nuevo objeto `Board` sin modificar el original (semántica de valor, tablero inmutable):

1. Copia el tablero actual en `Board next(*this)`.
2. Distribuye las semillas del hoyo elegido en sentido horario, saltando el almacén del oponente.
3. Detecta si el último grano cayó en el almacén propio (turno extra) o en un hoyo vacío propio con semillas capturables (captura).
4. Si el tablero es terminal, ejecuta `collect_remaining_seeds()`.
5. Devuelve `next` por valor.

**Aspecto crítico**: la inmutabilidad del tablero es fundamental para la corrección de la búsqueda paralela. Cada hilo crea su propia copia al aplicar su movimiento raíz, sin interferir con otros hilos.

### 2.6 Función de evaluación estática
Cuando la búsqueda alcanza profundidad 0 o un nodo terminal, se invoca `Engine::evaluate`:
```cpp
double Engine::evaluate(const Board& board, Board::Player player) const {
    const Board::Player opponent = (player == Board::Player::Player1)
                                   ? Board::Player::Player2
                                   : Board::Player::Player1;
    const double own_store  = static_cast<double>(board.store(player));
    const double opp_store  = static_cast<double>(board.store(opponent));
    const double own_seeds  = static_cast<double>(board.pit_count(player));
    const double opp_seeds  = static_cast<double>(board.pit_count(opponent));
    return (own_store - opp_store)
           + heuristic_weight_ * (own_seeds - opp_seeds);
}
```
La evaluación combina la diferencia de almacenes (término principal) con la diferencia de semillas en los hoyos ponderada por `heuristic_weight_` (valor por defecto: 0.1). Esta función es `const` y no modifica ningún estado, lo que la hace segura para invocación concurrente desde múltiples hilos.
1.6 Flujo completo de `Engine::alpha_beta`
A continuación se describe el flujo de ejecución completo cuando se invoca `alpha_beta` con `threads > 1` y hay más de un movimiento disponible, que es el caso de interés para la paralelización.
```
alpha_beta(board, player, depth, threads)
│
├─ 1. legal_moves(player)      → vector de índices de movimientos raíz
│
├─ 2. Guardia: si threads < 1, forzar threads = 1
│
├─ 3. Rama secuencial (threads == 1 o moves.size() == 1)
│     └─ bucle for sobre moves:
│           apply_move → next_board
│           alpha_beta_search(next_board, ..., -∞, +∞, ...) → score
│           actualizar best_score / best_move
│
└─ 4. Rama paralela (threads > 1 y moves.size() > 1)
      ├─ reservar branch_results[moves.size()]
      ├─ #pragma omp parallel for num_threads(threads) schedule(static)
      │     para cada i: apply_move → next / alpha_beta_search → branch_results[i]
      ├─ [barrera implícita — todos los hilos sincronizan aquí]
      └─ reducción secuencial sobre branch_results → best_move / best_score
```
La reducción final es el único punto de sincronización observable desde el exterior: ocurre después de que todos los hilos han terminado y es ejecutada exclusivamente por el hilo principal.
---
2. Estrategia de paralelización: Root Parallelism
2.1 Descripción general
La estrategia implementada es Root Parallelism: el único nivel del árbol de búsqueda que se distribuye entre hilos es el primero, es decir, el conjunto de movimientos legales disponibles desde la posición actual. Cada hilo recibe una partición de esos movimientos raíz y ejecuta una búsqueda Alfa-Beta secuencial completa e independiente sobre el subárbol correspondiente. Al finalizar todos los hilos, el hilo principal recorre los resultados parciales y selecciona el movimiento con la mayor puntuación.
En términos formales, si la posición raíz tiene M movimientos legales y se dispone de p hilos, cada hilo recibe una partición de ⌈M/p⌉ o ⌊M/p⌋ movimientos y ejecuta la función de búsqueda completa —`alpha_beta_search`— de manera autónoma, sin comunicación con los demás hilos durante la búsqueda.
En la implementación concreta del método `Engine::alpha_beta`, esto se materializa así:
```cpp
#pragma omp parallel for num_threads(threads) schedule(static)
for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
    // cada hilo calcula apply_move + alpha_beta_search sobre su subárbol
    branch_results[i] = BranchResult{move, score, branch_nodes, branch_prunes};
}
```
Después de la barrera implícita que cierra la región paralela, el hilo principal reduce los resultados secuencialmente para obtener el mejor movimiento global.
2.2 Por qué se paraleliza únicamente la raíz
Paralelizar únicamente la raíz es una decisión deliberada motivada por las dependencias de datos que caracterizan al algoritmo Alfa-Beta. En los niveles interiores del árbol, el valor de α que se pasa a un nodo depende del resultado que acaba de producir el nodo hermano anterior: cada llamada a `alpha_beta_search` actualiza α o β antes de explorar el siguiente hijo. Esta dependencia secuencial hace que distribuir trabajo en niveles internos requiera mecanismos de sincronización finos (como los que usa Young Brothers Wait Concept o Principal Variation Splitting) para evitar que los hilos trabajen con cotas obsoletas.
En la raíz, en cambio, no existe esa dependencia hacia arriba: no hay nodo padre que haya establecido una ventana previa. Los subárboles raíz son estructuralmente independientes, lo que permite asignarlos a hilos sin ninguna comunicación entre ellos durante la búsqueda.
2.3 Ventajas respecto a paralelizar niveles internos
Comparado con estrategias más sofisticadas como Principal Variation Splitting (PVS) o Young Brothers Wait Concept (YBWC), Root Parallelism ofrece varias ventajas concretas:
Ausencia total de comunicación entre hilos durante la búsqueda. No existen variables α ni β compartidas que requieran exclusión mutua, operaciones atómicas ni reducción incremental.
Eliminación de condiciones de carrera por diseño. Cada hilo opera sobre su propio estado local; el único recurso compartido es el vector `branch_results`, y cada hilo escribe en una posición distinta de ese vector.
Simplicidad de implementación. La región paralela completa se reduce a un único `#pragma omp parallel for` sin directivas adicionales.
Corrección garantizada. Dado que cada subárbol recibe la misma ventana `(−∞, +∞)` que la variante secuencial, el resultado es idéntico al de la búsqueda secuencial (ver sección 8).
2.4 Limitaciones estructurales
Root Parallelism presenta dos limitaciones inherentes al diseño:
Granularidad fija. El grado de paralelismo está limitado por el número de movimientos raíz disponibles. En Kalah(6,4), ese número es como máximo 6 (uno por hoyo). Si se solicitan más hilos que movimientos disponibles, los hilos sobrantes no realizan ningún trabajo útil.
Ausencia de aceleración de podas entre subárboles. Al lanzar todos los subárboles simultáneamente con ventana `(−∞, +∞)`, ningún hilo puede beneficiarse de las cotas α/β establecidas por los demás. En la variante secuencial con propagación de cotas entre movimientos raíz, el segundo movimiento se exploraría con una cota α ya ajustada por el primero, lo que potencialmente lo podaría con mayor eficiencia. En Root Parallelism esta optimización no existe.
---
3. Explicación línea por línea de la región OpenMP
La región paralela se encuentra en `engine.cpp`, dentro del método `Engine::alpha_beta`:
```cpp
std::vector<BranchResult> branch_results(moves.size());   // (A)

#pragma omp parallel for num_threads(threads) schedule(static)  // (B)
for (int i = 0; i < static_cast<int>(moves.size()); ++i) {     // (C)
    const int move = moves[static_cast<std::size_t>(i)];        // (D)
    bool extra_turn = false;                                     // (E)
    Board next = board.apply_move(move, player, &extra_turn);   // (F)
    Board::Player next_player = extra_turn ? player             // (G)
        : (player == Board::Player::Player1
           ? Board::Player::Player2
           : Board::Player::Player1);

    std::uint64_t branch_nodes  = 0;                            // (H)
    std::uint64_t branch_prunes = 0;                            // (I)
    const double score = alpha_beta_search(                     // (J)
        next, next_player, player,
        depth - 1,
        kNegativeInfinity, kPositiveInfinity,
        branch_nodes, branch_prunes);

    branch_results[static_cast<std::size_t>(i)] =              // (K)
        BranchResult{move, score, branch_nodes, branch_prunes};
}
// [barrera implícita de OpenMP aquí]                           // (L)
```
3.1 Cláusula `num_threads(threads)`
Esta cláusula le indica a la biblioteca de OpenMP cuántos hilos deben participar en la región paralela. El valor de `threads` proviene del argumento del mismo nombre de `alpha_beta`, que a su vez es recibido desde la línea de comandos (`--threads N`) o desde el benchmark. La cláusula tiene prioridad sobre la variable de entorno `OMP_NUM_THREADS`. Si `threads` supera el número de hilos disponibles en el sistema, OpenMP lo reduce automáticamente.
3.2 Cláusula `schedule(static)`
Con `schedule(static)` sin tamaño de bloque explícito, el estándar de OpenMP establece que las iteraciones se dividen en bloques de tamaño aproximadamente igual y se asignan a los hilos de manera determinista al comienzo de la región paralela:
La asignación se realiza una sola vez, antes de que comience la ejecución paralela, sin redistribución dinámica del trabajo durante el bucle.
La distribución es determinista: para los mismos valores de `N` (número de iteraciones) y `p` (número de hilos), cada ejecución produce el mismo reparto.
No existe overhead de gestión en tiempo de ejecución para asignar tareas: a diferencia de `schedule(dynamic)`, ningún hilo consulta una cola de trabajo compartida ni requiere sincronización adicional para obtener su siguiente iteración.
El estándar no especifica una fórmula exacta de asignación, por lo que el comportamiento preciso puede variar entre implementaciones. En la práctica, con GCC/libgomp y Clang/libomp sin tamaño de bloque explícito, los `N` índices se reparten en bloques contiguos de tamaño `⌈N/p⌉`, asignados en orden creciente de identificador de hilo.
3.3 Variables privadas dentro del cuerpo del bucle
Todas las variables declaradas dentro del cuerpo del `for` son automáticas (en pila) y, por tanto, privadas a cada iteración e hilo:
Variable	Tipo	Privacidad	Explicación
`move` (línea D)	`const int`	privada	índice del movimiento de esta iteración
`extra_turn` (línea E)	`bool`	privada	indicador de turno extra para este movimiento
`next` (línea F)	`Board`	privada	copia del tablero tras aplicar `move`
`next_player` (línea G)	`Board::Player`	privada	jugador que mueve en el nivel 1
`branch_nodes` (línea H)	`std::uint64_t`	privada	contador de nodos de este subárbol
`branch_prunes` (línea I)	`std::uint64_t`	privada	contador de podas de este subárbol
`score` (línea J)	`const double`	privada	evaluación del subárbol
3.4 Variables compartidas
Las siguientes variables existen antes de la región paralela y son accedidas por todos los hilos:
Variable	Acceso	Tipo de acceso
`board`	lectura	el tablero raíz; inmutable, no hay escritura
`player`	lectura	el jugador raíz
`depth`	lectura	la profundidad de búsqueda
`moves`	lectura	el vector de índices de movimientos raíz
`branch_results`	escritura por índice exclusivo	cada hilo escribe solo en `branch_results[i]`
3.5 Por qué `branch_results[i]` no produce condición de carrera
Cada iteración `i` escribe exclusivamente en `branch_results[i]` (línea K). La cláusula `schedule(static)` garantiza que cada valor de `i` es procesado por exactamente un hilo. Por tanto, no existen dos hilos que escriban simultáneamente en la misma posición del vector. Las lecturas del vector de resultados ocurren fuera de la región paralela (en el bucle de reducción), por lo que tampoco existe un acceso concurrente entre lectura y escritura.
3.6 Qué sucede exactamente cuando termina el `parallel for`
Al terminar el bucle paralelo:
Todos los hilos llegan a la barrera implícita y el último en llegar la libera.
El hilo principal (hilo 0) continúa la ejecución secuencial desde la línea siguiente a la directiva `#pragma omp`.
Los hilos auxiliares retornan al thread pool de OpenMP y quedan en espera.
El hilo principal ejecuta el bucle de reducción sobre `branch_results`, que selecciona el mejor movimiento global y acumula los contadores de nodos y podas.
---
4. Gestión de α y β
4.1 Compartición de α y β entre hilos
En esta implementación los valores α y β no se comparten entre hilos. Cada hilo arranca su llamada a `alpha_beta_search` con la ventana máxima `(−∞, +∞)`:
```cpp
const double score = alpha_beta_search(
    next, next_player, player,
    depth - 1,
    kNegativeInfinity, kPositiveInfinity,   // ventana independiente
    branch_nodes, branch_prunes);
```
donde:
```cpp
constexpr double kNegativeInfinity = -std::numeric_limits<double>::infinity();
constexpr double kPositiveInfinity =  std::numeric_limits<double>::infinity();
```
4.2 Dónde viven α y β durante la recursión
`alpha_beta_search` recibe α y β por valor, no por referencia:
```cpp
double Engine::alpha_beta_search(const Board& board,
                                 Board::Player to_move,
                                 Board::Player root_player,
                                 int depth,
                                 double alpha,       // copia local
                                 double beta,        // copia local
                                 std::uint64_t& nodes,
                                 std::uint64_t& prunes) const {
```
Cada llamada crea su propia copia de `alpha` y `beta` en la pila de ejecución del hilo que la invoca. Cuando la función actualiza esas variables internamente:
```cpp
// rama maximizadora:
alpha = std::max(alpha, best_score);
if (alpha >= beta) { ++prunes; break; }

// rama minimizadora:
beta = std::min(beta, best_score);
if (alpha >= beta) { ++prunes; break; }
```
esas modificaciones son estrictamente locales al marco de pila de esa invocación. Las llamadas recursivas reciben el valor actualizado de `alpha` o `beta` como argumento, también por valor, propagando las cotas hacia abajo dentro del subárbol de ese hilo. Hacia los hilos hermanos, no existe ninguna propagación.
4.3 Diagrama de la propagación de α y β por hilo
```
alpha_beta(board, P1, depth=8, threads=4)
│
│  Hilo 0            Hilo 1            Hilo 2            Hilo 3
│  move=0            move=1            move=2            move=3
│  α=−∞ β=+∞         α=−∞ β=+∞         α=−∞ β=+∞         α=−∞ β=+∞
│  │                 │                 │                 │
│  alpha_beta_       alpha_beta_       alpha_beta_       alpha_beta_
│  search(...)       search(...)       search(...)       search(...)
│  │  α,β actuali-   │  α,β actuali-   │  α,β actuali-   │  α,β actuali-
│  │  zan solo en    │  zan solo en    │  zan solo en    │  zan solo en
│  │  este subárbol  │  este subárbol  │  este subárbol  │  este subárbol
│
│  score0            score1            score2            score3
│
│  [barrera implícita]
│
└─ Reducción secuencial: max(score0, score1, score2, score3) → best_move
```
4.4 La decisión de no compartir α como trade-off deliberado
La ausencia de comunicación de cotas entre hilos no es una limitación accidental sino una decisión de diseño explícita orientada a simplificar la paralelización. En un esquema hipotético donde los hilos publicasen su mejor cota α conforme terminan sus subárboles, los hilos aún en ejecución podrían usar esa información para podar ramas adicionales. Sin embargo, implementar esto correctamente requeriría operaciones `atomic` o secciones `critical`, introduciendo contención entre hilos.
Algoritmos como Principal Variation Splitting (PVS) o Young Brothers Wait Concept (YBWC) resuelven este problema de maneras más sofisticadas, pero a costa de una implementación considerablemente más compleja. La implementación de este motor opta por sacrificar las podas adicionales potenciales a cambio de obtener una paralelización sencilla, determinista y completamente libre de condiciones de carrera.
---
5. Ausencia de condiciones de carrera
5.1 Definición
Una condición de carrera ocurre cuando dos o más hilos acceden concurrentemente a la misma ubicación de memoria, al menos uno de esos accesos es de escritura, y no existe ningún mecanismo de sincronización que ordene esos accesos.
5.2 Análisis variable por variable
`branch_nodes` y `branch_prunes` — Declaradas dentro del cuerpo del `for`, son variables automáticas en la pila del hilo. Su dirección de memoria es diferente para cada iteración e hilo. Privadas por definición de C++.
`score` — Variable automática local al cuerpo del bucle, `const`, imposible de modificar una vez asignada. Privada al hilo.
`next` — `apply_move` devuelve un nuevo objeto `Board` por valor. La variable `next` es una copia local en la pila del hilo. `board` (el parámetro de `alpha_beta`) es accedido solo en lectura por todos los hilos; no existe escritura sobre él.
`branch_results[i]` — El vector está preasignado con `moves.size()` elementos antes de la región paralela. Cada iteración `i` escribe exclusivamente en el elemento `i`. La cláusula `schedule(static)` garantiza que cada `i` pertenece a exactamente un hilo. No existen dos accesos concurrentes al mismo elemento.
5.3 Por qué no se necesitan `mutex`, `critical` ni `atomic`
Estas primitivas son necesarias cuando varios hilos necesitan acceder o modificar la misma ubicación de memoria. En esta implementación:
Todas las variables de trabajo son privadas a cada iteración.
El único objeto escrito desde múltiples iteraciones es `branch_results`, pero cada iteración escribe en un índice distinto, por lo que no hay solapamiento.
Los contadores globales solo se modifican en el bucle de reducción, que es secuencial y ocurre después de la barrera implícita.
5.4 La reducción final ocurre fuera de la región paralela
```cpp
for (const BranchResult& branch : branch_results) {  // bucle secuencial
    total_nodes  += branch.nodes;
    total_prunes += branch.prunes;
    if (is_better_score(branch.score, best_score, maximizing_root)) {
        best_score = branch.score;
        best_move  = branch.move;
    }
}
```
Este bucle se ejecuta después de la barrera implícita del `parallel for`, en el hilo principal y de manera completamente secuencial. No existe ningún riesgo de concurrencia.
---
6. Distribución del trabajo
6.1 Mecanismo de `schedule(static)`
Con la cláusula `schedule(static)` y sin tamaño de bloque explícito, OpenMP divide las `N` iteraciones del bucle entre `p` hilos en bloques de tamaño aproximadamente igual, asignados de forma determinista al comenzar la región paralela. El comportamiento observado para este proyecto es el reparto en bloques contiguos donde el hilo `t` recibe aproximadamente:
```
inicio(t) ≈ t * ⌈N/p⌉
fin(t)    ≈ min(inicio(t) + ⌈N/p⌉, N) - 1
```
6.2 Ejemplo: 6 movimientos y 2 hilos
```
┌─────────────────────────────────────────────────────────┐
│  threads = 2,  moves = {0, 1, 2, 3, 4, 5}              │
├──────────────┬──────────────────────────────────────────┤
│  Hilo 0      │  i = 0, 1, 2   → moves[0]=0, [1]=1, [2]=2 │
│  Hilo 1      │  i = 3, 4, 5   → moves[3]=3, [4]=4, [5]=5 │
└──────────────┴──────────────────────────────────────────┘
```
Reparto uniforme de 3 movimientos por hilo.
6.3 Ejemplo: 6 movimientos y 4 hilos
```
┌─────────────────────────────────────────────────────────┐
│  threads = 4,  moves = {0, 1, 2, 3, 4, 5}              │
├──────────────┬──────────────────────────────────────────┤
│  Hilo 0      │  i = 0, 1  → moves[0]=0, [1]=1           │
│  Hilo 1      │  i = 2, 3  → moves[2]=2, [3]=3           │
│  Hilo 2      │  i = 4, 5  → moves[4]=4, [5]=5           │
│  Hilo 3      │  (sin iteraciones asignadas)              │
└──────────────┴──────────────────────────────────────────┘
```
Con 6 movimientos y 4 hilos, ⌈6/4⌉ = 2; los tres primeros hilos reciben 2 movimientos y el cuarto queda ocioso. Esto introduce desbalance estructural: el hilo 3 paga el costo de activación sin realizar ningún trabajo útil.
6.4 Ejemplo: 6 movimientos y 8 hilos
```
┌─────────────────────────────────────────────────────────┐
│  threads = 8,  moves = {0, 1, 2, 3, 4, 5}              │
├──────────────┬──────────────────────────────────────────┤
│  Hilo 0      │  i = 0  → moves[0] = 0                   │
│  Hilo 1      │  i = 1  → moves[1] = 1                   │
│  Hilo 2      │  i = 2  → moves[2] = 2                   │
│  Hilo 3      │  i = 3  → moves[3] = 3                   │
│  Hilo 4      │  i = 4  → moves[4] = 4                   │
│  Hilo 5      │  i = 5  → moves[5] = 5                   │
│  Hilo 6      │  (sin iteraciones asignadas)              │
│  Hilo 7      │  (sin iteraciones asignadas)              │
└──────────────┴──────────────────────────────────────────┘
```
Con 8 hilos y solo 6 movimientos, dos hilos quedan completamente ociosos. Aunque los seis hilos activos tienen exactamente un movimiento cada uno, los subárboles asociados a distintos movimientos tienen tamaños diferentes, lo que introduce desbalance de carga: el tiempo total de la región paralela queda determinado por el hilo que tenga el subárbol más costoso.
6.5 Impacto del desbalance en el tiempo de pared
La barrera implícita al final del `parallel for` obliga a todos los hilos a esperar al más lento antes de continuar:
```
T_paralelo = max(T_hilo[0], T_hilo[1], ..., T_hilo[p-1])
```
Si los subárboles de los movimientos 0 y 5 tardan respectivamente 50 ms y 5 ms, el hilo asignado al movimiento 5 esperará 45 ms en la barrera sin hacer trabajo útil. Este fenómeno explica por qué el speedup observado a profundidades bajas, donde los subárboles son muy pequeños y sus tamaños relativos varían más, es inferior al obtenido a profundidades mayores.
---
7. Costos introducidos por OpenMP
7.1 Activación del thread pool
OpenMP mantiene un conjunto de hilos en estado de espera (thread pool) para evitar la creación y destrucción de hilos del sistema operativo en cada invocación de una región paralela. Sin embargo, la transición de los hilos del estado de reposo al estado activo tiene un costo no nulo: implica señales entre hilos del sistema operativo, sincronización de cachés y distribución de la información de la región paralela. Este costo es independiente del trabajo real de la búsqueda y se incurre en cada llamada a `alpha_beta` con `threads > 1`.
7.2 Distribución de iteraciones
Con `schedule(static)`, la distribución de iteraciones es una operación de tiempo constante que ocurre al inicio de la región paralela. Cada hilo calcula su rango de índices localmente, sin comunicación con los otros hilos.
7.3 Barrera implícita
La barrera implícita al final del `parallel for` tiene dos componentes de costo: el costo fijo de la sincronización (señales entre hilos) y el costo de espera (tiempo en que los hilos terminados aguardan sin producir trabajo). El segundo componente crece con el desbalance de carga entre subárboles.
7.4 Reducción final
El bucle de reducción sobre `branch_results` es una operación O(M) completamente secuencial. Para Kalah(6,4) con M ≤ 6, este bucle itera como máximo 6 veces y su costo es despreciable en cualquier profundidad.
7.5 Overhead medido y relación con profundidad
El costo total medido de esta infraestructura en el entorno de referencia oscila entre 33 µs y 343 µs para `depth=4`. A `depth=4`, el tiempo secuencial de `alpha_beta_search` por posición es del orden de pocas decenas de microsegundos; el costo de activación del thread pool y la barrera implícita puede superar ese tiempo de búsqueda, haciendo que la versión paralela sea más lenta que la secuencial. A medida que la profundidad crece, el tiempo de búsqueda escala superlinealmente (×7.8 a ×10.2 por cada incremento de 2 en la profundidad), mientras que los costos de infraestructura permanecen aproximadamente constantes. El umbral a partir del cual el paralelismo es rentable se sitúa en la profundidad donde el tiempo de trabajo útil por hilo supera con amplitud el costo de la infraestructura.
---
8. Relación entre la implementación secuencial y la paralela
8.1 El camino secuencial (threads == 1)
Cuando `threads == 1` (o cuando hay un único movimiento disponible), `alpha_beta` ejecuta la rama secuencial:
```cpp
if (threads == 1 || moves.size() == 1) {
    for (int move : moves) {
        bool extra_turn = false;
        Board next = board.apply_move(move, player, &extra_turn);
        Board::Player next_player = extra_turn ? player
            : (player == Board::Player::Player1
               ? Board::Player::Player2
               : Board::Player::Player1);

        std::uint64_t branch_nodes  = 0;
        std::uint64_t branch_prunes = 0;
        const double score = alpha_beta_search(
            next, next_player, player,
            depth - 1,
            kNegativeInfinity, kPositiveInfinity,   // ventana: (−∞, +∞)
            branch_nodes, branch_prunes);
        // ...
    }
}
```
No existe actualización de la cota α entre movimientos raíz consecutivos: el siguiente movimiento raíz recibe también `(−∞, +∞)`, sin importar el valor que haya devuelto el anterior.
8.2 El camino paralelo (threads > 1)
En la rama paralela, cada iteración del `for` también llama a `alpha_beta_search` con la ventana `(−∞, +∞)` para cada movimiento raíz, independientemente del número de hilos. La ventana es exactamente la misma que en el camino secuencial.
8.3 Por qué el árbol explorado es idéntico
La función `alpha_beta_search` es determinista: dados el mismo estado del tablero, el mismo jugador, la misma profundidad y la misma ventana inicial, produce el mismo árbol de exploración, el mismo número de nodos visitados y el mismo número de podas. Dado que:
El estado de la posición raíz es el mismo.
El conjunto y orden de movimientos generados por `legal_moves` es determinista.
La ventana inicial `(−∞, +∞)` es la misma en ambas variantes.
La función `apply_move` es determinista y pura.
la secuencia de llamadas a `alpha_beta_search` —y por tanto el árbol de nodos explorados— es idéntica entre `threads=1` y cualquier valor de `threads > 1`. La única diferencia observable es el tiempo de pared.
8.4 Consecuencia verificable
Esta identidad tiene una consecuencia experimental directa: las columnas `alphabeta_nodes` y `prunes` de los archivos CSV del benchmark muestran exactamente el mismo valor para `midgame_dN_t1.csv`, `midgame_dN_t2.csv`, `midgame_dN_t4.csv` y `midgame_dN_t8.csv` para cualquier profundidad N y cualquier posición. No es una coincidencia ni una aproximación: es una consecuencia matemática del diseño de la implementación.
---
9. Resultados experimentales del benchmark
9.1 Por qué depth=4 presenta speedup menor que 1
En los experimentos realizados, el tiempo promedio de Alfa-Beta secuencial (`threads=1`) para `depth=4` es de aproximadamente 28.8 µs. Los tiempos con paralelismo fueron:
Hilos	T(p) promedio	Overhead estimado	Overhead / T(1)
1	28.8 µs	—	—
2	61.2 µs	32.4 µs	≈ 113 %
4	62.0 µs	33.2 µs	≈ 115 %
8	372.2 µs	343.4 µs	≈ 1192 %
El overhead fijo de OpenMP supera con amplitud el trabajo útil cuando ese trabajo es de apenas decenas de microsegundos. En `depth=4`, cada posición tiene en promedio 419 nodos Alfa-Beta en total. La función `alpha_beta_search` termina en menos de 30 µs en modo secuencial, pero la infraestructura paralela cuesta entre 33 µs y 343 µs adicionales. El resultado es que el programa paralelo es entre 2× y 13× más lento que el secuencial.
La anomalía observada con `threads=8` (372.2 µs, el mayor de todos) refleja que con solo 6 movimientos raíz y 8 hilos, dos hilos quedan sin trabajo asignado mientras los seis activos padecen contención adicional de barrera y variabilidad propia del entorno virtualizado.
9.2 Por qué el speedup mejora al aumentar la profundidad
El trabajo computacional de Alfa-Beta crece de forma superlineal con la profundidad. En los datos observados:
Profundidad	Nodos AB promedio	Factor de crecimiento
4	419	—
6	4,259	×10.2
8	35,642	×8.4
10	295,829	×8.3
12	2,303,677	×7.8
El overhead de OpenMP, en cambio, es prácticamente constante en valor absoluto. A medida que la profundidad aumenta, el trabajo útil crece varios órdenes de magnitud mientras el overhead permanece fijo. El exceso sobre el tiempo ideal como proporción de T(1) ilustra este efecto:
`depth=8`, `threads=8`: exceso ≈ 1,189 µs, T(1) = 2,413.7 µs → exceso = 49.3 % del trabajo secuencial.
`depth=12`, `threads=8`: exceso ≈ 31,568 µs, T(1) = 149,851.8 µs → exceso = 21.1 % del trabajo secuencial.
9.3 Por qué la eficiencia disminuye al aumentar el número de hilos
La eficiencia `E(p) = S(p)/p` disminuye al crecer `p` por dos razones acumulativas:
Primera razón: el overhead de OpenMP crece con el número de hilos. Activar un equipo de 8 hilos cuesta más que activar uno de 2. La barrera implícita fuerza a los hilos terminados a esperar al más lento, y la probabilidad de desbalance crece con `p` porque se hace más probable que al menos uno de los subárboles sea significativamente más costoso que los demás.
Segunda razón: la granularidad fija no escala con p. Kalah(6,4) tiene exactamente 6 hoyos por lado, lo que limita el número de movimientos raíz disponibles a un máximo de 6. Con `p = 8` hilos y solo 6 movimientos, dos hilos quedan ociosos desde el inicio. Con `p = 4` y 6 movimientos, el reparto es 2-2-1-1, introduciendo desbalance intrínseco. Esta limitación estructural es inherente al juego, no al algoritmo.
9.4 Pérdida de podas en Root Parallelism: análisis y verificación
El problema teórico. En Alfa-Beta secuencial, la eficiencia de la poda depende del orden en que se exploran los movimientos: si el primer movimiento analizado produce una cota α alta, los movimientos siguientes se podan con mayor frecuencia. Esta propiedad es secuencialmente dependiente. En Root Parallelism, todos los subárboles raíz se lanzan simultáneamente con la ventana inicial `(−∞, +∞)`, por lo que esa información no existe en el momento en que los otros hilos comienzan su exploración.
Verificación experimental. Los datos del benchmark muestran un resultado que puede parecer contraintuitivo: el número de nodos explorados y el número de podas son exactamente idénticos para `threads=1` y para todos los valores de `threads > 1`, en las 30 combinaciones (posición, profundidad) medidas.
Esta identidad se explica por la arquitectura específica de la implementación: el método `alpha_beta` con `threads=1` también invoca `alpha_beta_search` con la ventana `(−∞, +∞)` para cada movimiento raíz, sin propagar la cota α acumulada entre movimientos raíz. Esto significa que la implementación secuencial de la raíz tampoco aprovecha la propagación de α entre movimientos raíz: cada movimiento raíz se evalúa con ventana plena, exactamente igual que en el caso paralelo. La pérdida de podas de Root Parallelism respecto al caso secuencial es cero en esta implementación.
Si se implementara una variante secuencial en la que la cota α se propagase entre movimientos raíz (base del algoritmo PVS), entonces sí existiría una diferencia medible de podas entre el caso secuencial y el paralelo. En el estado actual del motor, esa diferencia no existe.
---
10. Speedups y análisis de rendimiento
10.1 Régimen de overhead dominante (depth=4)
Con un tiempo de Alfa-Beta secuencial de 28.8 µs y un overhead de OpenMP de entre 33 µs y 343 µs, el speedup con paralelismo es entre 0.08 y 0.47: el programa paralelo es entre 2× y 13× más lento que el secuencial. Este resultado no representa un defecto de implementación sino la consecuencia esperada de aplicar paralelismo a un problema cuyo trabajo útil es inferior al costo de gestión del paralelismo.
10.2 Transición hacia speedup positivo (depth=6)
Con `depth=6` y `threads=4`, el speedup medido es 1.55 con una eficiencia de 0.39, representando el mejor resultado para esta profundidad. La reducción del tiempo de pared de 278.5 µs a 179.2 µs confirma que a esta profundidad el paralelismo empieza a ser rentable.
`threads=2`: speedup 1.07, eficiencia 0.53.
`threads=4`: speedup 1.55, eficiencia 0.39.
`threads=8`: speedup 1.45, eficiencia 0.18 — queda por debajo del de `threads=4` por el desbalance de carga.
10.3 Régimen de speedup creciente (depth=8 a depth=12)
A partir de `depth=8`, el speedup supera 1 en todas las configuraciones de hilos y crece con la profundidad:
Profundidad	Speedup ×2	Speedup ×4	Speedup ×8
depth=8	1.15	1.32	1.62
depth=10	1.18	1.65	1.95
depth=12	1.66	2.09	2.98
El mejor speedup observado en el experimento es 2.98, obtenido con `depth=12` y `threads=8`, con un tiempo de pared reducido de 149,851.8 µs a 50,299.8 µs. Estos resultados corresponden a un entorno virtualizado de CPU compartida; en una máquina física con múltiples núcleos dedicados, los speedups serían aún mayores.
10.4 Relación con la Ley de Amdahl
Denotando como `f` la fracción del tiempo total que puede ejecutarse en paralelo (el tiempo de exploración de los subárboles raíz) y como `(1−f)` la fracción serial (overhead de OpenMP más fase de reducción), la Ley de Amdahl predice un speedup máximo de:
```
S_max = 1 / ((1−f) + f/p)
```
A `depth=4`, `f < 0.5` y el speedup máximo teórico es inferior a 1 independientemente de `p`. A `depth=12`, `f` es significativamente mayor y el speedup observado de 2.98 con `threads=8` refleja que la fracción paralelizable domina el tiempo total. La transición observada en los datos entre `depth=4` y `depth=12` reproduce cualitativamente esta curva.
---
11. Resumen final
11.1 Qué parte del algoritmo se paralelizó
El motor paraleliza exclusivamente el nivel raíz del árbol de búsqueda Alfa-Beta. Concretamente, el método `Engine::alpha_beta` distribuye entre hilos OpenMP el conjunto de movimientos legales disponibles en la posición inicial, de modo que cada hilo evalúa uno o más subárboles raíz de manera completamente secuencial e independiente. La región paralela está delimitada por un único `#pragma omp parallel for num_threads(threads) schedule(static)` en `engine.cpp`.
11.2 Qué parte permanece secuencial
La generación del vector de movimientos legales (`board.legal_moves`), que ocurre antes de la región paralela.
La reserva del vector `branch_results`, que ocurre antes de la región paralela.
Todo el algoritmo de búsqueda dentro de cada subárbol (`alpha_beta_search` y sus llamadas recursivas), ejecutado por un único hilo por subárbol.
La reducción final sobre `branch_results` para determinar el mejor movimiento global, que ocurre después de la barrera implícita.
La serialización del resultado en JSON (`main.cpp`) y la escritura en CSV (`bench.cpp`).
11.3 Qué sincronización existe
La única sincronización presente en la implementación es la barrera implícita al final del `#pragma omp parallel for`. Esta barrera garantiza que todos los hilos han escrito sus resultados en `branch_results` antes de que el hilo principal comience la reducción. No existen `mutex`, secciones `critical`, operaciones `atomic`, ni ningún otro primitivo de sincronización explícito en el código.
11.4 Modelo de paralelización: SPMD
La implementación sigue un esquema SPMD (Single Program Multiple Data): todos los hilos ejecutan exactamente el mismo código —la función `alpha_beta_search`— pero cada uno opera sobre un subconjunto diferente de los datos de entrada. No existe código diferenciado por hilo: el comportamiento de cada hilo se distingue únicamente por el valor de `i` que le corresponde según la distribución de `schedule(static)`.
11.5 Ventajas de esta estrategia
Corrección garantizada. La identidad del árbol explorado entre la variante secuencial y la paralela está garantizada por el diseño.
Ausencia de comunicación entre hilos durante la búsqueda. No existen variables α ni β compartidas.
Simplicidad de implementación y análisis. La región paralela completa se expresa en una directiva OpenMP sin cláusulas adicionales de sincronización.
Escalabilidad favorable con la profundidad. El trabajo de búsqueda crece superlinealmente con la profundidad mientras el overhead de OpenMP permanece aproximadamente constante.
11.6 Limitaciones de esta estrategia
Grado de paralelismo limitado por los movimientos raíz. Con un máximo de 6 hoyos por jugador en Kalah(6,4), el motor no puede beneficiarse de más de 6 hilos. Con `threads=8`, dos hilos permanecen ociosos en cualquier posición que tenga exactamente 6 movimientos legales.
Sin aceleración de podas entre subárboles. Ningún hilo comparte sus cotas α/β con los demás. En la práctica, el número total de nodos explorados en la variante paralela es idéntico al de la variante secuencial.
Desbalance de carga potencial. Con `schedule(static)`, la distribución de movimientos entre hilos es fija y no se adapta a los tamaños variables de los subárboles.
Overhead fijo de OpenMP. La activación del equipo de hilos y la barrera implícita introducen un costo independiente de la profundidad. A profundidades bajas, este overhead puede superar el tiempo de búsqueda.
11.7 Síntesis
Root Parallelism es la estrategia de paralelización más simple aplicable a Alfa-Beta y la única que garantiza que nodos y podas sean idénticos al caso secuencial. Su ventaja es la ausencia total de comunicación entre hilos durante la búsqueda y la eliminación de cualquier riesgo de condición de carrera. Su desventaja es que no aprovecha las cotas α/β establecidas por otros hilos para mejorar la poda, y que su escalabilidad está limitada por el número de movimientos en la raíz.
Para Kalah(6,4) con profundidades prácticas (depth ≥ 8), los datos muestran speedups útiles y crecientes con `threads=2`, `threads=4` y `threads=8`, con la eficiencia esperadamente decreciente dado el límite estructural de 6 movimientos raíz disponibles. El mejor resultado observado —speedup de 2.98 con `depth=12` y `threads=8`— muestra que la estrategia es efectiva en el régimen de alta profundidad, que es precisamente el de mayor interés práctico para la toma de decisiones del motor en partida real.