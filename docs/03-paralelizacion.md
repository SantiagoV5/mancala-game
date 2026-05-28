# 03 — Paralelización con OpenMP

## Estrategia de paralelización

<!--
Describan la estrategia elegida (al menos una de root parallelism, YBWC o PVS)
y justifiquen la elección frente a las otras dos. Indiquen qué pragmas de
OpenMP usaron y dónde.
-->

## Costo de sincronización de las cotas α y β

<!--
Discutan cómo se comparten (o no) las cotas α y β entre hilos, qué pérdida
de podas implica respecto al algoritmo secuencial y qué hicieron para
mitigarla.
-->

## Equivalencia secuencial ↔ paralelo

<!--
Mostrar que la versión paralela produce el mismo movimiento óptimo que la
versión secuencial sobre las mismas posiciones de prueba. Tabla con una
columna por implementación.
-->

## Instrumentación local: metodología

<!--
Describan: máquina usada, núcleos físicos vs. lógicos, frecuencia, RAM,
flags de compilación, OMP_NUM_THREADS, OMP_PROC_BIND, profundidades
estudiadas, número de repeticiones por punto, política de descarte de
outliers.
-->

## Resultados

### Tablas de T(p), S(p), E(p)

| p | T(p) [s] | S(p) | E(p) |
|---|----------|------|------|
| 1 |          | 1.00 | 1.00 |
| 2 |          |      |      |
| 4 |          |      |      |
| 8 |          |      |      |

<!-- Una tabla por profundidad (al menos dos, p. ej. depth=8 y depth=12). -->

### Gráfica de speedup

<!--
Inserten una gráfica de speedup vs. número de hilos. Si la generan con
Matplotlib, guarden la imagen como `imagenes/speedup-depth12.png` y
referénciela aquí con ruta relativa. La gráfica es evidencia experimental,
no diagrama.
-->

### Métricas específicas de Alfa--Beta

<!--
Por cada par (profundidad, hilos) reporten número de nodos explorados y
número de podas efectuadas. Comparen contra la versión secuencial.
-->

## Herramientas de profiling

<!--
Documenten el uso de al menos dos herramientas (`perf`, `htop`, `time -v`,
`valgrind --tool=callgrind`). Incluir capturas o salidas de consola
representativas y un breve análisis: dónde está el cuello de botella,
qué decisiones de optimización tomaron a partir de los resultados.
-->
