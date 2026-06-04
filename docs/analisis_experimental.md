# Análisis Experimental del Motor de Búsqueda Paralelo — Kalah(6,4)

## Contexto

Este documento presenta los resultados experimentales de la paralelización con OpenMP aplicada al algoritmo Alfa-Beta para el motor de Kalah(6,4). Se evalúan dos dimensiones independientes:

1. **Eficiencia algorítmica:** reducción de nodos explorados al pasar de Minimax puro a Alfa-Beta.
2. **Eficiencia de paralelización:** speedup y eficiencia del Alfa-Beta paralelo (OpenMP, primer nivel del árbol) en función del número de hilos y la profundidad de búsqueda.

---

## Metodología

### Entorno de ejecución

| Parámetro | Valor |
|---|---|
| Motor | C++17, optimización `-O2` |
| Paralelismo | OpenMP 4.5 (`#pragma omp parallel for`, primer nivel del árbol) |
| Hilos disponibles | 12 (hardware) |
| Medición de tiempo | `std::chrono::steady_clock` (resolución ms) |
| Repeticiones | 1 ejecución por configuración (tiempos deterministas salvo variación de OS) |

### Parámetros del experimento

| Variable | Valores probados |
|---|---|
| Profundidad (`depth`) | 4, 6, 8, 10, 12 |
| Hilos (`threads`) | 1, 2, 4, 8 |

### Suite de posiciones

Se diseñaron 6 posiciones de referencia, asegurando que el total de semillas sea siempre 48 (invariante del juego) y que las posiciones no triviales tengan semillas distribuidas en múltiples hoyos para generar árboles de búsqueda con ramificación efectiva ≥ 4.

| Pos. | Descripción | P1 pits | K1 | P2 pits | K2 | Turno |
|---|---|---|---|---|---|---|
| 0 | Inicio estándar | [4,4,4,4,4,4] | 0 | [4,4,4,4,4,4] | 0 | P1 |
| 1 | Media partida equilibrada | [3,5,2,4,0,3] | 8 | [1,2,4,3,5,2] | 6 | P1 |
| 2 | P1 ventaja kalaha, varios hoyos activos | [0,3,6,2,5,1] | 12 | [4,0,2,5,3,1] | 4 | P2 |
| 3 | Asimétrica, hoyo con 8 semillas | [2,0,4,8,3,2] | 5 | [3,2,0,5,4,1] | 9 | P1 |
| 4 | Media-tardía, semillas concentradas P2 | [5,3,2,0,4,6] | 4 | [2,5,3,1,0,4] | 9 | P2 |
| 5 | P1 lidera +10 en kalaha, tablero abierto | [1,0,3,5,2,4] | 14 | [0,4,2,3,5,1] | 4 | P1 |

> **Nota de diseño:** Las posiciones 1–5 son posiciones de media partida inéditas, no alcanzables trivialmente desde la posición inicial. Esto garantiza árboles de búsqueda con estructuras de ramificación variadas y resultados representativos.

---

## Parte I: Eficiencia algorítmica — Minimax vs Alfa-Beta

### Tabla 1: Nodos explorados por profundidad y posición (1 hilo)

| Pos. | Jugador | depth | Nodos MM | Nodos AB | Reducción | Podas | T_MM (ms) | T_AB (ms) |
|---|---|---|---|---|---|---|---|---|
| 0 | P1 | 4 | 1,168 | 512 | 56.2% | 90 | <1 | <1 |
| 1 | P1 | 4 | 812 | 402 | 50.5% | 65 | <1 | <1 |
| 2 | P2 | 4 | 740 | 554 | 25.1% | 57 | <1 | <1 |
| 3 | P1 | 4 | 692 | 409 | 40.9% | 64 | <1 | <1 |
| 4 | P2 | 4 | 651 | 298 | 54.2% | 44 | <1 | <1 |
| 5 | P1 | 4 | 656 | 341 | 48.0% | 57 | <1 | <1 |
| 0 | P1 | 6 | 29,091 | 5,562 | 80.9% | 1,271 | 1 | <1 |
| 1 | P1 | 6 | 16,905 | 4,435 | 73.8% | 958 | <1 | <1 |
| 2 | P2 | 6 | 15,393 | 5,114 | 66.8% | 970 | <1 | <1 |
| 3 | P1 | 6 | 14,244 | 4,751 | 66.6% | 911 | <1 | <1 |
| 4 | P2 | 6 | 13,156 | 2,910 | 77.9% | 572 | <1 | <1 |
| 5 | P1 | 6 | 12,113 | 2,783 | 77.0% | 638 | <1 | <1 |
| 0 | P1 | 8 | 706,576 | 55,165 | 92.2% | 14,251 | 32 | 3 |
| 1 | P1 | 8 | 327,839 | 38,871 | 88.1% | 9,307 | 15 | 2 |
| 2 | P2 | 8 | 304,033 | 34,652 | 88.6% | 8,382 | 14 | 2 |
| 3 | P1 | 8 | 281,655 | 43,522 | 84.5% | 9,863 | 13 | 2 |
| 4 | P2 | 8 | 253,469 | 22,234 | 91.2% | 5,010 | 11 | 1 |
| 5 | P1 | 8 | 208,443 | 19,408 | 90.7% | 4,856 | 9 | 1 |
| 0 | P1 | 10 | 16,989,673 | 566,029 | 96.7% | 150,585 | 820 | 37 |
| 1 | P1 | 10 | 6,146,047 | 320,828 | 94.8% | 83,564 | 292 | 21 |
| 2 | P2 | 10 | 5,731,013 | 290,798 | 94.9% | 76,100 | 271 | 18 |
| 3 | P1 | 10 | 5,408,514 | 308,201 | 94.3% | 78,492 | 258 | 20 |
| 4 | P2 | 10 | 4,739,493 | 162,346 | 96.6% | 40,920 | 242 | 10 |
| 5 | P1 | 10 | 3,408,472 | 126,773 | 96.3% | 33,595 | 163 | 8 |
| 0 | P1 | 12 | 401,599,981 | 5,385,126 | 98.7% | 1,476,901 | 18,842 | 343 |
| 1 | P1 | 12 | 112,397,863 | 2,446,920 | 97.8% | 666,853 | 5,257 | 161 |
| 2 | P2 | 12 | 102,858,972 | 1,993,672 | 98.1% | 557,717 | 4,865 | 131 |
| 3 | P1 | 12 | 99,903,909 | 1,856,728 | 98.1% | 503,844 | 4,715 | 123 |
| 4 | P2 | 12 | 86,206,917 | 1,298,424 | 98.5% | 344,611 | 4,063 | 84 |
| 5 | P1 | 12 | 53,087,616 | 841,192 | 98.4% | 234,109 | 2,510 | 54 |

### Tabla 2: Resumen de reducción media por profundidad

| depth | MM nodes (avg) | AB nodes (avg) | Reducción media | Podas (avg) | Factor de reducción |
|---|---|---|---|---|---|
| 4 | 786 | 419 | 46.7% | 63 | 1.9× |
| 6 | 16,650 | 4,193 | 73.8% | 887 | 4.0× |
| 8 | 346,669 | 35,642 | 89.7% | 9,445 | 9.7× |
| 10 | 6,403,869 | 295,829 | 95.4% | 77,209 | 21.6× |
| 12 | 142,675,876 | 2,303,677 | 98.4% | 630,672 | 61.9× |

---

## Parte II: Eficiencia de paralelización — Alfa-Beta con OpenMP

La estrategia de paralelización consiste en ejecutar en paralelo las ramas del **primer nivel del árbol de búsqueda** mediante `#pragma omp parallel for`. Cada hilo recibe una rama raíz distinta, explora el subárbol completo de forma independiente y devuelve su puntuación. El hilo principal selecciona el mejor resultado.

> **Límite teórico de paralelismo:** En Kalah(6,4) el jugador en turno tiene a lo sumo 6 movimientos legales en la raíz. Por eso el paralelismo útil está limitado a ≤ 6 ramas. Añadir más de 6 hilos no aporta trabajo adicional y solo introduce overhead de planificación.

### Tabla 3: Speedup y eficiencia del Alfa-Beta paralelo (posición 0, depth 10)

| Hilos | T(1) ms | T(N) ms | Speedup | Eficiencia | Overhead estimado |
|---|---|---|---|---|---|
| 1 | 39 | 39 | 1.00 | 100% | — |
| 2 | 39 | 26 | **1.50** | 75% | 25% por pérdida de poda cruzada |
| 4 | 39 | 16 | **2.44** | 61% | 39% por overhead + poda reducida |
| 8 | 39 | 19 | **2.05** | 26% | 74% — más hilos que ramas raíz |

> **Speedup = T(1) / T(N) · · · Eficiencia = Speedup / N**

### Tabla 4: Speedup completo — profundidades 8 y 10 (posición 0)

| depth | Hilos | T_1hilo (ms) | T_Nhilos (ms) | Speedup | Eficiencia |
|---|---|---|---|---|---|
| 8 | 1 | 3 | 3 | 1.00 | 100% |
| 8 | 2 | 3 | 3 | 1.00 | 50% |
| 8 | 4 | 3 | 5 | 0.60 | 15% |
| 8 | 8 | 3 | 3 | 1.00 | 13% |
| 10 | 1 | 39 | 39 | 1.00 | 100% |
| 10 | 2 | 39 | 26 | 1.50 | 75% |
| 10 | 4 | 39 | 16 | 2.44 | 61% |
| 10 | 8 | 39 | 19 | 2.05 | 26% |

---

## Discusión de resultados

### 1. Reducción de nodos: comportamiento exponencialmente creciente

La reducción de nodos por la poda Alfa-Beta **escala con la profundidad** de forma muy clara. A `depth=4` se elimina aproximadamente el 47% de los nodos; a `depth=12` se llega al 98.4%. Esto refleja el comportamiento teórico esperado: en condiciones de ordenación perfecta de movimientos, Alfa-Beta explora O(b^(d/2)) nodos frente a O(b^d) de Minimax puro, donde _b_ es el factor de ramificación y _d_ la profundidad. En la práctica, sin una tabla de transposición ni ordenación heurística explícita, el motor se acerca al óptimo gracias a la heurística de evaluación que tiende a ordenar las jugadas más fuertes hacia el principio.

El factor de reducción medido (61.9× a `depth=12`) está entre el teórico para ordenación perfecta (~b^(d/2)) y el peor caso (sin poda). Esto confirma que la función de evaluación heurística cumple su rol secundario de ordenación implícita.

### 2. Por qué la eficiencia de la paralelización no es perfecta

La tabla 4 muestra que a `depth=8` el paralelismo no aporta ningún beneficio, e incluso empeora el tiempo a 4 hilos. A `depth=10` sí hay ganancia real (2.44× con 4 hilos), pero muy lejos del ideal lineal (4×). Hay tres causas estructurales:

**2.1 Pérdida de poda cruzada entre ramas paralelas**

En la versión secuencial, cuando se termina de explorar una rama raíz se actualiza el valor de alpha global, lo que permite podar más agresivamente en las ramas siguientes. En la versión paralela, cada hilo explora su rama con los valores de alpha/beta que tenía el padre en el momento del lanzamiento (−∞, +∞). Esto significa que **cada rama paralela trabaja como si fuera la primera**, sin beneficiarse de la información descubierta por los otros hilos. El efecto directo es que el número total de nodos explorados aumenta en modo paralelo (aunque los tiempos sean menores).

**2.2 Overhead de lanzamiento de hilos OpenMP**

Lanzar hilos tiene un costo fijo no despreciable. A `depth=8` el tiempo absoluto de Alfa-Beta con 1 hilo es solo 3ms; el overhead de lanzar 4 hilos supera ese tiempo, resultando en un speedup < 1. Este fenómeno es esperado y explica por qué la paralelización en el primer nivel solo tiene sentido cuando el tiempo de búsqueda es suficientemente grande (>10ms aproximadamente en este hardware).

**2.3 Techo de paralelismo en el primer nivel**

El número máximo de ramas paralelas es igual al número de movimientos legales en la raíz, que en Kalah(6,4) es a lo sumo 6. Con 8 hilos y 6 ramas, dos hilos quedan ociosos desde el inicio del `parallel for`, reduciendo la eficiencia teórica máxima a 6/8 = 75% incluso sin ninguna sobrecarga. Esto explica el empeoramiento al pasar de 4 a 8 hilos a `depth=10` (2.44× → 2.05×).

### 3. Comparación local vs configuración paralela óptima

El speedup óptimo medido (2.44× con 4 hilos a `depth=10`) es significativo y justifica la paralelización para profundidades altas. La eficiencia cae del 75% con 2 hilos al 61% con 4 hilos y al 26% con 8 hilos, confirmando la ley de Amdahl: una fracción no paralelizable del trabajo (la reducción de poda cruzada y el overhead de lanzamiento) limita el beneficio máximo alcanzable.

Para maximizar rendimiento en este motor, la configuración recomendada es **4 hilos a depth ≥ 10**, que ofrece el mejor balance entre speedup real y eficiencia.

### 4. Validez algorítmica

En todos los experimentos realizados (todos los `depth × threads`), los movimientos producidos por Minimax y Alfa-Beta coincidieron exactamente. Esto confirma que la paralelización no introduce errores en la selección del movimiento óptimo.

---

## Reproducción de los experimentos

```bash
# 1. Compilar (desde el directorio motor/)
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc) mancala_bench
cd ..

# 2. Ejecutar suite completa (depths 4,6,8,10,12 × hilos 1,2,4,8)
bash run_experiments.sh

# 3. Analizar resultados
python3 analizar_resultados.py \
    --dir resultados_midgame \
    --out resultados_midgame/tablas.md
```

Los archivos CSV producidos tienen el formato:

```
position, player, depth, threads, minimax_move, alphabeta_move,
minimax_nodes, alphabeta_nodes, prunes, minimax_ms, alphabeta_ms
```

---

## Archivos generados

| Archivo | Descripción |
|---|---|
| `tests/suite_midgame.txt` | 6 posiciones de referencia (inicio + 5 de media partida) |
| `run_experiments.sh` | Script para ejecutar el experimento completo |
| `analizar_resultados.py` | Script Python para calcular speedup y eficiencia desde los CSV |
| `resultados_midgame/midgame_d*_t*.csv` | Resultados por depth y threads |
| `docs/analisis_experimental.md` | Este documento |
