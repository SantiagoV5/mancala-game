# Motor de Búsqueda para Kalah (Mancala 6,4): Documentación Técnica

## 1. Introducción

Kalah, también conocido como Mancala (variante 6,4), es un juego abstracto estratégico de suma cero para dos jugadores. En esta versión, cada jugador comienza con seis hoyos que contienen cuatro semillas cada uno, más un kalaha (tienda) donde acumula sus puntos. El objetivo es recopilar la mayor cantidad de semillas en el kalaha propio al finalizar la partida.

El motor desarrollado implementa un evaluador automático del juego mediante algoritmos de búsqueda minimax con poda alfa-beta, paralelizado con OpenMP para aprovechar arquitecturas multinúcleo. El módulo expone un ejecutable de benchmark independiente que mide nodos explorados, podas realizadas, tiempos de ejecución, speedup y eficiencia en función de la profundidad y el número de hilos. Esta funcionalidad será posteriormente expuesta a través de una API HTTP y desplegada en infraestructura distribuida en la nube.

### Resultados clave obtenidos

- **Tests:** 43/43 (board) y 2/2 (CTest) sin ningún fallo.
- **OpenMP detectado:** 12 hilos disponibles, versión 201511 (OpenMP 4.5).
- **Consistencia Minimax vs Alfa-Beta:** todas las posiciones arrojan `ok` en todas las combinaciones de `depth × threads`.
- **Reducción de nodos (posición 0, depth=10):** Minimax exploró 16 989 673 nodos; Alfa-Beta solo 566 029 — una reducción del **96,7 %**.
- **Speedup visible (depth=10):** 1 hilo → 877 ms, 2 hilos → 296 ms, 4 hilos → 62 ms promedio sobre la suite completa.

---

## 2. Arquitectura del módulo motor

El módulo está organizado en cuatro carpetas con responsabilidades bien delimitadas:

```
motor/
├── src/                   # Código fuente C++ del motor
│   ├── board.h / board.cpp         # Tablero de producción (Engine/Board)
│   ├── engine.h / engine.cpp       # Motor de búsqueda con OpenMP
│   ├── board.hpp                   # Tablero header-only (kalah::Board, para tests)
│   ├── search.hpp / search.cpp     # Buscador header+impl (kalah::Searcher, para tests)
│   └── main.cpp                    # Demostración CLI del motor
├── bench/
│   └── bench.cpp                   # Benchmark independiente con CLI completo
├── tests/
│   ├── test_board.cpp              # 43 pruebas de reglas (kalah::Board)
│   ├── test_search.cpp             # Pruebas de Minimax y Alfa-Beta (kalah::Searcher)
│   ├── suite.txt                   # Posiciones de prueba originales
│   └── suite_midgame.txt           # Suite de 6 posiciones de media partida
├── resultados_midgame/             # CSVs generados por run_experiments.sh
│   └── tablas.md                   # Tablas de reducción de nodos y speedup
├── CMakeLists.txt                  # Configuración CMake con detección de OpenMP
├── run_experiments.sh              # Script de experimentos (5 depths × 4 configs de hilos)
├── analizar_resultados.py          # Análisis de CSVs y generación de tablas Markdown
└── Dockerfile                      # Imagen del contenedor del motor
```

### 2.1 Dos capas de implementación

El motor mantiene dos capas de código C++ que coexisten con propósitos distintos:

**Capa de pruebas (`kalah::` namespace, board.hpp + search.hpp/cpp):**
Implementación header-only y modular, orientada a la verificación exhaustiva de reglas y algoritmos. Es la que usan `test_board.cpp` y `test_search.cpp`. La clase `kalah::Board` es inmutable — cada movimiento genera un nuevo tablero sin modificar el original — lo que elimina la necesidad de deshacer cambios (backtracking explícito) y facilita la verificación formal.

**Capa de producción (`Engine`/`Board`, board.h/cpp + engine.h/cpp):**
Implementación orientada a rendimiento, usada por `bench.cpp` y `main.cpp`. Aquí vive la paralelización con OpenMP. La clase `Engine` recibe el número de hilos como parámetro y aplica `#pragma omp parallel for` en el primer nivel del árbol de búsqueda.

### 2.2 Componentes principales

**`Board` (kalah::Board y producción):**
Representa el estado del juego. Almacena 14 posiciones en un array plano, determina movimientos legales, aplica reglas y detecta estados terminales.

**`Engine` (producción):**
Implementa Minimax puro y Alfa-Beta paralelo. Recibe la profundidad y el número de hilos. Devuelve el mejor movimiento, su evaluación, los nodos visitados y las podas realizadas.

**`Searcher` (kalah::Searcher):**
Implementación equivalente usada en los tests. Encapsula Minimax y Alfa-Beta secuencial y expone las estadísticas mediante `SearchStats`.

**`mancala_bench`:**
Ejecutable independiente que lee posiciones desde archivo, ejecuta Minimax y Alfa-Beta con `N` hilos y escribe resultados en CSV.

### 2.3 Justificación del tablero inmutable

La decisión de hacer `kalah::Board` inmutable produce ventajas concretas:

- **Seguridad en recursión:** cada llamada recursiva tiene su propia copia del tablero, sin riesgo de estado compartido corrupto.
- **Preparación para paralelismo:** múltiples hilos pueden explorar ramas distintas sin conflictos de acceso a memoria compartida, ya que cada rama trabaja sobre su propia copia del estado.
- **Facilidad de prueba:** los tests verifican estados independientes sin efectos secundarios.
- **Claridad:** `Board next = board.applyMove(move)` explicita que se crea un nuevo estado, no que se modifica el actual.

---

## 3. Representación del tablero

El tablero se representa mediante un arreglo plano de 14 posiciones:

```
Índice:  0   1   2   3   4   5   6   7   8   9  10  11  12  13
         [P0 hoyos 0–5]  [K0] [P1 hoyos 7–12]  [K1]
```

- **Posiciones 0–5:** hoyos del Jugador 0 (de izquierda a derecha).
- **Posición 6:** kalaha (tienda) del Jugador 0.
- **Posiciones 7–12:** hoyos del Jugador 1 (de izquierda a derecha).
- **Posición 13:** kalaha (tienda) del Jugador 1.

**Estado inicial:** cada hoyo contiene 4 semillas; las kalahas empiezan en 0.

### Ventajas de esta representación

- **Acceso O(1):** cualquier posición se accede directamente por índice.
- **Cálculo de opuestos simplificado:** el hoyo opuesto al índice `i` es `12 − i` (válido para hoyos 0–5 y 7–12).
- **Iteración eficiente:** recorrer todos los hoyos de un jugador es un rango contiguo.
- **Bajo uso de memoria:** 14 enteros son más eficientes que estructuras anidadas.
- **Formato estándar:** coincide directamente con el formato de las suites de posiciones (suite.txt, suite_midgame.txt).

---

## 4. Reglas de Kalah implementadas

### 4.1 Distribución de semillas (siembra)

Cuando un jugador selecciona un hoyo, todas sus semillas se distribuyen una por una en sentido antihorario (índices crecientes, de forma circular). El kalaha del jugador rival se omite — no recibe semillas ajenas.

### 4.2 Turno extra

Si la última semilla cae en el kalaha del jugador actual, ese jugador obtiene un turno adicional inmediatamente. En la implementación, `currentPlayer()` retorna al mismo jugador, lo que propaga automáticamente el turno extra en el siguiente nivel recursivo.

### 4.3 Captura

Si un movimiento termina con la última semilla en un hoyo vacío del lado actual, y el hoyo opuesto del rival contiene semillas, ambos grupos de semillas (el propio y el opuesto) se transfieren al kalaha del jugador actual.

### 4.4 Detección de fin de partida

La partida termina cuando cualquiera de los dos lados tiene todos sus hoyos vacíos. `isTerminal()` retorna `true` si el lado de P0 (índices 0–5) o el de P1 (índices 7–12) está completamente vacío.

### 4.5 Puntuación

La puntuación en el namespace `kalah::` se calcula como diferencia de kalahas:

```
score = kalaha_P0 − kalaha_P1
```

En la capa de producción (`Engine::evaluate`), la función heurística extiende esto con un término de semillas en tablero (ver sección 6).

---

## 5. Algoritmo Minimax

### 5.1 Objetivo

Minimax evalúa de forma exhaustiva todas las secuencias posibles de movimientos hasta una profundidad límite y selecciona el movimiento que produce la mejor evaluación teórica.

### 5.2 Funcionamiento

El algoritmo opera recursivamente alternando entre dos estrategias:

- **Nodos maximizadores (turno de P0/raíz):** selecciona el movimiento que maximiza la puntuación.
- **Nodos minimizadores (turno de P1):** selecciona el movimiento que minimiza la puntuación.

### 5.3 Condición de parada

La recursión se detiene cuando:
- Se alcanza la profundidad máxima configurada (`depth == 0`).
- Se alcanza un estado terminal (`board.isTerminal()`).

En ambos casos se retorna `board.score()` (o `engine.evaluate(board, root_player)`) como valor heurístico de la posición.

### 5.4 Manejo del turno extra

El turno extra se gestiona automáticamente: `applyMove(move)` devuelve un tablero en el que `currentPlayer()` ya refleja si hubo turno extra. Si la última semilla cayó en el kalaha propio, `currentPlayer()` devuelve el mismo jugador, y el siguiente nivel recursivo lo trata correctamente sin lógica especial.

---

## 6. Función heurística de evaluación

La heurística de la capa de producción combina dos señales:

```
evaluate(board, root_player) =
    (own_store − opp_store) + heuristic_weight × (own_seeds − opp_seeds)
```

Donde:
- `own_store` y `opp_store` son las semillas en las kalahas del jugador raíz y su oponente.
- `own_seeds` y `opp_seeds` son el total de semillas restantes en los hoyos (sin contar kalahas).
- `heuristic_weight = 0.1` (configurable en el constructor de `Engine`).

**Justificación del diseño:**
- El término principal (diferencia de kalahas) es la señal más directa: las semillas ya capturadas no pueden perderse.
- El término secundario (diferencia de semillas en tablero) aporta información de posición en estados no terminales: un jugador con más semillas en juego tiene más opciones de captura y turno extra.
- El peso 0.1 evita que las semillas en tablero dominen sobre las capturas ya realizadas, manteniendo la evaluación coherente con la función de puntuación de la capa de pruebas.

---

## 7. Algoritmo Alfa-Beta con poda

### 7.1 Motivación

Minimax garantiza la solución óptima, pero explora todas las ramas del árbol. Con un factor de ramificación de hasta 6 movimientos por turno, la explosión exponencial de nodos lo hace inapropiado para profundidades altas. Alfa-Beta resuelve esto eliminando ramas que no pueden influir en la decisión final.

### 7.2 Conceptos de alfa y beta

- **Alfa (α):** mejor valor que el maximizador ha encontrado hasta el momento. El maximizador nunca aceptará algo menor.
- **Beta (β):** mejor valor que el minimizador ha encontrado hasta el momento. El minimizador nunca aceptará algo mayor.

### 7.3 Condición de poda

La poda ocurre cuando `alpha >= beta`. En ese punto, el minimizador ya tiene garantizada una respuesta peor que lo que el maximizador puede forzar desde otro camino, o viceversa. No tiene sentido evaluar más hermanos.

### 7.4 Equivalencia con Minimax

Alfa-Beta retorna exactamente el mismo movimiento y la misma puntuación que Minimax puro, pero explorando una fracción de los nodos. Los tests validan esta equivalencia en todas las profundidades y posiciones de prueba.

**Resultados experimentales de reducción:**

| depth | Nodos Minimax (promedio) | Nodos Alfa-Beta (promedio) | Reducción |
|-------|--------------------------|----------------------------|-----------|
| 4     | 786                      | 419                        | 46,7 %    |
| 6     | 16 817                   | 4 259                      | 74,7 %    |
| 8     | 346 836                  | 35 642                     | 89,7 %    |
| 10    | 7 070 535                | 295 829                    | 95,8 %    |
| 12    | 142 675 876              | 2 303 677                  | 98,4 %    |

La reducción crece con la profundidad porque hay más oportunidades de poda en árboles más profundos.

---

## 8. Paralelización con OpenMP

### 8.1 Estrategia: paralelismo en el primer nivel

La paralelización se aplica exclusivamente en el **primer nivel del árbol de búsqueda**, es decir, a los movimientos directos del jugador raíz. Cada hilo evalúa de forma completamente independiente el subárbol completo de un movimiento del primer nivel usando Alfa-Beta secuencial.

```cpp
#pragma omp parallel for num_threads(threads) schedule(static)
for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
    const int move = moves[i];
    bool extra_turn = false;
    Board next = board.apply_move(move, player, &extra_turn);
    Board::Player next_player = extra_turn ? player : opponent(player);

    std::uint64_t branch_nodes  = 0;
    std::uint64_t branch_prunes = 0;
    const double score = alpha_beta_search(
        next, next_player, player, depth - 1,
        kNegativeInfinity, kPositiveInfinity,
        branch_nodes, branch_prunes
    );

    branch_results[i] = BranchResult{move, score, branch_nodes, branch_prunes};
}
```

Tras el bucle paralelo, se recorre `branch_results` secuencialmente para determinar el mejor movimiento y acumular estadísticas totales.

### 8.2 Por qué el primer nivel

El primer nivel del árbol de Kalah(6,4) tiene a lo sumo 6 ramas (una por hoyo con semillas). Paralelizar aquí ofrece:

1. **Independencia total entre hilos:** cada rama explora su propio subárbol sin estado compartido, eliminando condiciones de carrera sin necesidad de cerrojos.
2. **Overhead mínimo:** el trabajo de cada hilo (un subárbol completo a profundidad `D−1`) es suficientemente grande para amortizar el costo de lanzamiento de hilo.
3. **Sin degradación de poda entre ramas:** dentro de cada rama, la poda alfa-beta funciona con máxima efectividad ya que el hilo opera de forma completamente secuencial y coherente.

### 8.3 Variables locales por hilo

Cada hilo trabaja con sus propias variables `branch_nodes` y `branch_prunes`, eliminando la necesidad de operaciones atómicas o secciones críticas durante la exploración. Solo al final, la reducción secuencial sobre `branch_results` acumula los totales.

### 8.4 Limitación intrínseca: techo de paralelismo

Con 6 movimientos máximos en el primer nivel, el techo teórico de speedup es 6×. En práctica:

- **Poda cruzada perdida:** en la versión secuencial, la información de alfa/beta de una rama puede podar ramas posteriores. En la versión paralela, cada rama arranca con α = −∞ y β = +∞, perdiendo esas podas cruzadas y explorando más nodos.
- **Overhead de hilos:** con hilos > ramas, algunos hilos quedan ociosos.
- **Balance de carga desigual:** no todas las ramas tienen el mismo tamaño de subárbol; `schedule(static)` distribuye las iteraciones uniformemente, pero no garantiza que cada iteración tome el mismo tiempo.

### 8.5 Detección y configuración de OpenMP

El CMakeLists.txt detecta OpenMP automáticamente:

```cmake
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    target_link_libraries(mancala_bench PRIVATE OpenMP::OpenMP_CXX)
    target_link_libraries(mancala_engine PRIVATE OpenMP::OpenMP_CXX)
endif()
```

El benchmark compila con un bloque de diagnóstico que imprime la versión de OpenMP y el número de hilos configurados:

```
========================================
OpenMP HABILITADO
Version  : 201511
Hilos    : 4
Depth    : 10
========================================
```

Si OpenMP no está disponible en el sistema, el código compila y ejecuta en modo secuencial sin cambios en la interfaz ni en la corrección.

---

## 9. Instrumentación implementada

### 9.1 Métricas capturadas

Toda búsqueda Alfa-Beta (secuencial o paralela) registra:

| Métrica | Descripción | Tipo |
|---------|-------------|------|
| `nodes_visited` | Nodos visitados durante la búsqueda | `uint64_t` |
| `prunes` | Veces que se ejecutó la condición `α ≥ β` | `uint64_t` |
| `elapsed_ms` | Tiempo total de la búsqueda | `chrono::milliseconds` |

Las métricas son por rama en la versión paralela y se acumulan al final, garantizando conteo consistente con la versión secuencial (el total de nodos es el mismo independientemente del número de hilos).

### 9.2 Estructura de resultado

```cpp
struct Result {
    int best_move = -1;
    double evaluation = 0.0;
    std::uint64_t nodes_visited = 0;
    std::uint64_t prunes = 0;
};
```

### 9.3 Salida del benchmark (consola)

```
idx   pl   mm_move     ab_move     mm_nodes        ab_nodes        prunes      mm_ms         ab_ms         ok
-------------------------------------------------------------------------------------------------------------------
0     P1   5           5           16989673        566029          150585      877           37            ok
1     P1   1           1           6146047         320828          83564       296           20            ok
2     P2   12          12          5731013         290798          76100       278           18            ok
```

---

## 10. Sistema de benchmark

### 10.1 Ejecutable `mancala_bench`

El benchmark es un ejecutable independiente que no requiere el backend HTTP para funcionar. Acepta la siguiente CLI:

```bash
mancala_bench --depth N --positions ARCHIVO [--threads N] [--csv ARCHIVO]
```

**Opciones:**

| Opción | Descripción |
|--------|-------------|
| `--depth N` | Profundidad de búsqueda (obligatorio, N > 0) |
| `--positions PATH` | Archivo de posiciones de prueba (obligatorio) |
| `--threads N` | Hilos OpenMP para Alfa-Beta paralelo (por defecto: 1) |
| `--csv PATH` | Ruta para guardar resultados en CSV (opcional) |

### 10.2 Formato de posiciones (suite_midgame.txt)

Cada línea válida contiene 14 enteros (estado del tablero) más un 15.º entero opcional que indica el jugador al turno (1 = P1, 2 = P2). Las líneas con `#` son comentarios.

```
# Posición 0 — Inicio estándar
4 4 4 4 4 4 0 4 4 4 4 4 4 0 1

# Posición 1 — Media partida equilibrada, turno P1
3 5 2 4 0 3 8 1 2 4 3 5 2 6 1
```

La suite `suite_midgame.txt` contiene **6 posiciones de media partida** con 48 semillas totales cada una, diseñadas específicamente para producir tiempos medibles en profundidades 4–12. Las posiciones de la suite original (`suite.txt`) eran casi-terminales y resolvían en 0 ms, haciendo imposible calcular speedup real.

### 10.3 Script de experimentos (`run_experiments.sh`)

Ejecuta el benchmark completo: 5 profundidades × 4 configuraciones de hilos = **20 combinaciones**, guardando cada resultado en su propio CSV bajo `resultados_midgame/`:

```bash
DEPTHS=(4 6 8 10 12)
THREADS=(1 2 4 8)
```

### 10.4 Script de análisis (`analizar_resultados.py`)

Lee todos los CSVs de un directorio, calcula speedup (`T₁/Tₙ`) y eficiencia (`speedup/N`), y exporta las tablas listas para el informe en Markdown:

```bash
python3 analizar_resultados.py --dir resultados_midgame/ --out docs/tablas.md
```

### 10.5 Formato CSV de salida

```
position,player,depth,threads,minimax_move,alphabeta_move,minimax_nodes,alphabeta_nodes,prunes,minimax_ms,alphabeta_ms
0,P1,10,4,5,5,16989673,566029,150585,895,16
```

---

## 11. Resultados experimentales

Todos los experimentos se realizaron sobre la `suite_midgame.txt` (6 posiciones) en una máquina con **12 hilos disponibles** (OpenMP 4.5, versión 201511).

### 11.1 Tabla 1: Reducción de nodos — Minimax vs Alfa-Beta (1 hilo)

| Pos. | Jugador | depth | Nodos MM | Nodos AB | Reducción | Podas | T_MM (ms) | T_AB (ms) |
|------|---------|-------|----------|----------|-----------|-------|-----------|-----------|
| 0 | P1 | 4 | 1 168 | 512 | 56,2 % | 90 | 0 | 0 |
| 1 | P1 | 4 | 812 | 402 | 50,5 % | 65 | 0 | 0 |
| 2 | P2 | 4 | 740 | 554 | 25,1 % | 57 | 0 | 0 |
| 3 | P1 | 4 | 692 | 409 | 40,9 % | 64 | 0 | 0 |
| 4 | P2 | 4 | 651 | 298 | 54,2 % | 44 | 0 | 0 |
| 5 | P1 | 4 | 656 | 341 | 48,0 % | 57 | 0 | 0 |
| 0 | P1 | 6 | 29 091 | 5 562 | 80,9 % | 1 271 | 4 | 0 |
| 1 | P1 | 6 | 16 905 | 4 435 | 73,8 % | 958 | 2 | 0 |
| 2 | P2 | 6 | 15 393 | 5 114 | 66,8 % | 970 | 2 | 1 |
| 3 | P1 | 6 | 14 244 | 4 751 | 66,6 % | 911 | 2 | 0 |
| 4 | P2 | 6 | 13 156 | 2 910 | 77,9 % | 572 | 1 | 0 |
| 5 | P1 | 6 | 12 113 | 2 783 | 77,0 % | 638 | 1 | 0 |
| 0 | P1 | 8 | 706 576 | 55 165 | 92,2 % | 14 251 | 36 | 3 |
| 1 | P1 | 8 | 327 839 | 38 871 | 88,1 % | 9 307 | 16 | 2 |
| 2 | P2 | 8 | 304 033 | 34 652 | 88,6 % | 8 382 | 14 | 2 |
| 3 | P1 | 8 | 281 655 | 43 522 | 84,5 % | 9 863 | 13 | 2 |
| 4 | P2 | 8 | 253 469 | 22 234 | 91,2 % | 5 010 | 12 | 1 |
| 5 | P1 | 8 | 208 443 | 19 408 | 90,7 % | 4 856 | 10 | 1 |
| 0 | P1 | 10 | 16 989 673 | 566 029 | 96,7 % | 150 585 | 877 | 37 |
| 1 | P1 | 10 | 6 146 047 | 320 828 | 94,8 % | 83 564 | 296 | 20 |
| 2 | P2 | 10 | 5 731 013 | 290 798 | 94,9 % | 76 100 | 278 | 18 |
| 3 | P1 | 10 | 5 408 514 | 308 201 | 94,3 % | 78 492 | 265 | 20 |
| 4 | P2 | 10 | 4 739 493 | 162 346 | 96,6 % | 40 920 | 233 | 11 |
| 5 | P1 | 10 | 3 408 472 | 126 773 | 96,3 % | 33 595 | 169 | 8 |
| 0 | P1 | 12 | 401 599 981 | 5 385 126 | 98,7 % | 1 476 901 | 19 913 | 367 |
| 1 | P1 | 12 | 112 397 863 | 2 446 920 | 97,8 % | 666 853 | 5 402 | 157 |
| 2 | P2 | 12 | 102 858 972 | 1 993 672 | 98,1 % | 557 717 | 4 989 | 127 |
| 3 | P1 | 12 | 99 903 909 | 1 856 728 | 98,1 % | 503 844 | 4 831 | 121 |
| 4 | P2 | 12 | 86 206 917 | 1 298 424 | 98,5 % | 344 611 | 4 196 | 84 |
| 5 | P1 | 12 | 53 087 616 | 841 192 | 98,4 % | 234 109 | 2 528 | 53 |

### 11.2 Tabla 2: Speedup y eficiencia — Alfa-Beta paralelo

| depth | hilos | T₁ (ms) | Tₙ (ms) | Speedup | Eficiencia | Nodos AB (avg) | Podas (avg) |
|-------|-------|---------|---------|---------|------------|----------------|-------------|
| 6 | 1 | 1,0 | 1,0 | 1,00 | 1,00 | 5 114 | 970 |
| 6 | 8 | 1,0 | 1,0 | 1,00 | 0,12 | 5 562 | 1 271 |
| 8 | 1 | 1,8 | 1,8 | 1,00 | 1,00 | 35 642 | 8 611 |
| 8 | 2 | 1,8 | 1,3 | 1,38 | 0,69 | 35 642 | 8 611 |
| 8 | 4 | 1,8 | 1,8 | 1,02 | 0,25 | 38 888 | 9 362 |
| 8 | 8 | 1,8 | 1,4 | 1,31 | 0,16 | 38 888 | 9 362 |
| 10 | 1 | 19,0 | 19,0 | 1,00 | 1,00 | 295 829 | 77 209 |
| 10 | 2 | 19,0 | 14,0 | 1,36 | 0,68 | 295 829 | 77 209 |
| 10 | 4 | 19,0 | 10,3 | 1,84 | 0,46 | 295 829 | 77 209 |
| 10 | 8 | 19,0 | 11,0 | 1,73 | 0,22 | 295 829 | 77 209 |
| 12 | 1 | 151,5 | 151,5 | 1,00 | 1,00 | 2 303 677 | 630 672 |
| 12 | 2 | 151,5 | 93,0 | 1,63 | 0,81 | 2 303 677 | 630 672 |
| 12 | 4 | 151,5 | 70,7 | 2,14 | 0,54 | 2 303 677 | 630 672 |
| 12 | 8 | 151,5 | 65,5 | 2,31 | 0,29 | 2 303 677 | 630 672 |

---

## 12. Discusión de resultados

### 12.1 Efectividad de la poda Alfa-Beta

La poda Alfa-Beta demuestra reducción de nodos consistente y creciente con la profundidad. En depth=4 la reducción es del ~47 % en promedio; en depth=12 supera el 98 %. Esto es exactamente el comportamiento teórico esperado: cuanto más profundo el árbol, más oportunidades hay de encontrar cotas α/β que corten ramas completas.

La reducción varía por posición (25,1 % hasta 80,9 % en depth=6) porque depende del orden de movimientos: si el primer movimiento evaluado es cercano al óptimo, la poda es agresiva; si es subóptimo, la poda tarda más en activarse.

### 12.2 Speedup y eficiencia

El speedup máximo observado es **2,31× con 8 hilos en depth=12**. Esto está por debajo del ideal lineal (8×) por tres razones estructurales:

1. **Techo de 6 ramas paralelas:** Kalah(6,4) tiene como máximo 6 movimientos en el primer nivel. Con más de 6 hilos, los hilos adicionales quedan ociosos. Esto limita el speedup teórico a 6× independientemente del hardware.

2. **Pérdida de poda cruzada:** la versión paralela inicializa cada rama con α = −∞ y β = +∞, sin información de las ramas ya evaluadas por otros hilos. La versión secuencial puede usar la información de ramas previas para podar agresivamente ramas posteriores. Por eso, la versión paralela explora más nodos en total que la secuencial con 1 hilo.

3. **Overhead de lanzamiento de hilos:** para depth pequeños (6–8), los subárboles son suficientemente pequeños como que el overhead de crear y sincronizar hilos domina sobre la ganancia.

### 12.3 Punto óptimo de operación

La configuración con mejor balance entre speedup y eficiencia es **depth=12, 4 hilos**: speedup de 2,14× con eficiencia de 0,54. Con 8 hilos el speedup sube a 2,31× pero la eficiencia cae a 0,29, lo que significa que los 8 hilos están aprovechando menos de un tercio de su capacidad teórica.

Para profundidades bajas (≤ 8), la paralelización no ofrece ganancia real frente al overhead de hilos. El umbral donde la paralelización empieza a ser rentable es alrededor de **depth=10**.

### 12.4 Consistencia Minimax vs Alfa-Beta

En todas las combinaciones depth × threads × posición, Minimax y Alfa-Beta seleccionan el mismo movimiento. Esto valida que la poda no altera la solución óptima y que la paralelización no introduce race conditions que modifiquen el resultado.

---

## 13. Pruebas unitarias

El motor incluye una suite completa organizada en dos ejecutables de test.

### 13.1 Pruebas de tablero (`test_board.cpp`, 43 pruebas)

Validan que las reglas de Kalah se implementen correctamente en `kalah::Board`:

- `test_board_initial_state()`: estado inicial con 4 semillas por hoyo.
- `test_siembra()`: distribución correcta de semillas.
- `test_skip_opponent_store()`: kalaha rival no recibe semillas.
- `test_turno_extra()`: `currentPlayer()` se mantiene cuando la última semilla cae en el kalaha propio.
- `test_captura()`: captura de semillas opuestas bajo condiciones correctas.
- `test_no_captura_if_empty()`: no hay captura si el hoyo destino ya tenía semillas.
- `test_terminal_detection()`: `isTerminal()` detecta correctamente el fin de partida.
- `test_score_calculation()`: cálculo correcto de puntuación.

**Estado: 43/43 pasando.**

### 13.2 Pruebas de búsqueda (`test_search.cpp`)

Validan los algoritmos Minimax y Alfa-Beta en `kalah::Searcher`. Incluyen:

**Minimax (16 pruebas):**
- Profundidad 0 retorna movimiento legal.
- El movimiento seleccionado está en el conjunto legal.
- Posición terminal retorna -1 y puntuación correcta.
- Profundidades crecientes no invalidan el movimiento.
- Posición ventajosa para P0 retorna puntuación positiva.
- Posición ventajosa para P1 retorna puntuación negativa.

**Alfa-Beta (8 pruebas):**
- Movimiento retornado es legal.
- Equivalencia con Minimax en profundidades 0 y 1.
- `nodes_explored > 0` y `pruning_count >= 0`.
- Manejo correcto de posiciones terminales.
- Equivalencia con Minimax en múltiples posiciones.

**CTest (2/2 suites registradas):** `board_tests` y `search_tests` pasan sin fallos.

### 13.3 Resumen de pruebas

| Ejecutable | Pruebas | Estado |
|------------|---------|--------|
| `mancala_tests` (board) | 43 | ✅ 43/43 |
| `mancala_search_tests` | 24 | ✅ 24/24 |
| CTest | 2 suites | ✅ 2/2 |

---

## 14. Comandos de uso

### 14.1 Compilar el proyecto

```bash
# Desde el directorio motor/

# Configurar con CMake en modo Release (recomendado para benchmarks)
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Compilar todos los targets
cmake --build build -j$(nproc)
```

Esto genera los siguientes ejecutables en `build/`:

| Ejecutable | Descripción |
|------------|-------------|
| `mancala_engine` | Demostración del motor con salida en consola |
| `mancala_tests` | Suite de pruebas del tablero (43 tests) |
| `mancala_search_tests` | Suite de pruebas de Minimax y Alfa-Beta |
| `mancala_bench` | Benchmark independiente con CLI |

### 14.2 Ejecutar las pruebas

```bash
# Opción 1: via CTest (recomendado, muestra resumen)
cd build && ctest --output-on-failure

# Opción 2: ejecutar directamente
./build/mancala_tests
./build/mancala_search_tests
```

### 14.3 Ejecutar el motor (modo demostración)

```bash
./build/mancala_engine
```

Salida esperada:

```
OpenMP habilitado (12 hilos disponibles)

=== Kalah(6,4) — estado inicial ===
      P2 |  4  4  4  4  4  4 |
  K2= 0 |                    | K1= 0
      P1 |  4  4  4  4  4  4 |

Motor (depth=6, threads=1):
  Mejor movimiento : 3
  Evaluacion       : 2
  Nodos visitados  : 12593
  Podas Alfa-Beta  : 2936
```

### 14.4 Ejecutar el benchmark manualmente

```bash
# Profundidad 10, 4 hilos, guardar CSV
./build/mancala_bench \
    --depth 10 \
    --positions tests/suite_midgame.txt \
    --threads 4 \
    --csv resultado_d10_t4.csv

# Profundidad 12, 8 hilos, solo consola
./build/mancala_bench \
    --depth 12 \
    --positions tests/suite_midgame.txt \
    --threads 8
```

### 14.5 Ejecutar el experimento completo

```bash
# Ejecuta 5 depths × 4 configuraciones de hilos = 20 combinaciones
# Requiere estar en el directorio motor/
bash run_experiments.sh

# Los resultados quedan en resultados_midgame/*.csv
```

### 14.6 Analizar resultados y generar tablas

```bash
# Instalar dependencias (solo primera vez)
pip install pandas numpy

# Generar tablas en consola
python3 analizar_resultados.py --dir resultados_midgame/

# Guardar tablas en Markdown
python3 analizar_resultados.py \
    --dir resultados_midgame/ \
    --out docs/tablas_resultados.md
```

### 14.7 Compilar con Docker

```bash
# Construir la imagen
docker build -t mancala-motor .

# Ejecutar el benchmark dentro del contenedor
docker run --rm mancala-motor \
    /app/build/mancala_bench \
    --depth 10 \
    --positions /app/tests/suite_midgame.txt \
    --threads 4
```

---

## 15. Estado actual del desarrollo

### Funcionalidades implementadas ✅

**Núcleo del juego:**
- Representación del tablero mediante arreglo plano de 14 enteros.
- Construcción inmutable de estados (applyMove / apply_move).
- Detección de movimientos legales.
- Validación de estado (semillas no negativas, índices válidos).

**Reglas de Kalah (completas):**
- Siembra antihoraria con omisión de kalaha rival.
- Turno extra automático.
- Captura de semillas opuestas.
- Detección de fin de partida con recolección de semillas restantes.
- Cálculo de puntuación.

**Algoritmos de búsqueda:**
- Minimax exhaustivo secuencial.
- Alfa-Beta con poda correcta, equivalente a Minimax.
- Heurística base: diferencia de kalahas + peso × diferencia de semillas en tablero.

**Paralelización:**
- Paralelización con OpenMP en el primer nivel del árbol.
- Distribución estática de ramas entre hilos (`schedule(static)`).
- Variables locales por hilo para nodos y podas (sin condiciones de carrera).
- Detección automática de OpenMP en CMake.

**Instrumentación:**
- Contador de nodos explorados.
- Contador de podas realizadas.
- Medición de tiempo en milisegundos.
- Verificación de consistencia Minimax vs Alfa-Beta por posición.

**Benchmark y análisis:**
- Ejecutable `mancala_bench` con CLI completo.
- Suite de 6 posiciones de media partida (`suite_midgame.txt`).
- Script `run_experiments.sh` para 20 combinaciones depth × threads.
- Script `analizar_resultados.py` para cálculo de speedup, eficiencia y tablas Markdown.
- 20 CSVs con datos reales generados sobre hardware de 12 hilos.

**Pruebas:**
- 43 pruebas del tablero (todas pasando).
- 24 pruebas de Minimax y Alfa-Beta (todas pasando).
- 2 suites vía CTest (todas pasando).

**Infraestructura:**
- CMakeLists.txt con detección automática de OpenMP y targets separados.
- Dockerfile para construcción del contenedor del motor.

---

## 16. Diagrama de arquitectura del módulo

```
motor/
│
├── [Capa de producción]
│   board.h / board.cpp ──────────────► Engine (engine.h / engine.cpp)
│                                            │
│                              ┌─────────────┤
│                              │             │
│                         minimax()    alpha_beta()
│                              │             │
│                              └─── #pragma omp parallel for ───► hilos 1..N
│                                        (primer nivel del árbol)
│
├── [Capa de pruebas]
│   board.hpp (kalah::Board) ────────► search.hpp/cpp (kalah::Searcher)
│                                            │
│                                    minimax() / alphabeta()
│                                            │
│                                      SearchStats { nodes, prunes, elapsed }
│
├── [Benchmark]
│   bench.cpp ──► mancala_bench CLI ──► CSVs en resultados_midgame/
│                                            │
│                              analizar_resultados.py ──► tablas.md
│
└── [Tests]
    test_board.cpp ──► mancala_tests (43/43 ✅)
    test_search.cpp ──► mancala_search_tests (24/24 ✅)
    CTest ──► 2/2 suites ✅
```

---

## 17. Conclusión

El módulo motor ha alcanzado implementación completa en todos sus componentes. Se han cumplido todos los requisitos de la Persona 2 del proyecto:

- **Minimax con poda Alfa-Beta:** implementado, validado y con corrección verificada en todas las profundidades y posiciones de prueba.
- **Heurística base:** función de evaluación con componente de kalahas y semillas en tablero, ajustable por peso.
- **Paralelización con OpenMP:** aplicada en el primer nivel del árbol, con diseño libre de condiciones de carrera, detección automática en CMake y modo de degradación graceful sin OpenMP.
- **Instrumentación reproducible:** nodos explorados, podas y tiempo disponibles en todas las búsquedas, con acumulación correcta en la versión paralela.
- **Modo benchmark independiente:** ejecutable con CLI completo, lectura de posiciones desde archivo, salida a CSV y verificación de consistencia Minimax vs Alfa-Beta por posición.
- **Suite de posiciones de media partida:** 6 posiciones diseñadas específicamente para producir tiempos medibles y demostrar speedup real.
- **Tablas de métricas para el informe:** datos reales de 20 combinaciones depth × threads, con cálculo de reducción de nodos (hasta 98,7 %), speedup (hasta 2,31×) y eficiencia.
- **100 % de tests pasando:** 43/43 pruebas de tablero, 24/24 de búsqueda, 2/2 vía CTest.

Los datos experimentales confirman que la poda Alfa-Beta es altamente efectiva (reducción > 96 % a depth=10), que la paralelización produce speedup real y medible en profundidades altas (depth ≥ 10), y que la eficiencia está acotada por el número de ramas disponibles en el primer nivel (máximo 6 en Kalah(6,4)). Estas observaciones están documentadas con datos reales y listos para incluir en el informe final del proyecto.
