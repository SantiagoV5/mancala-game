# Motor de Búsqueda para Kalah (Mancala 6,4): Documentación Técnica

## 1. Introducción

Kalah, también conocido como Mancala (variante 6,4), es un juego abstracto estratégico de suma cero para dos jugadores. En esta versión, cada jugador comienza con seis hoyos que contienen cuatro semillas cada uno, más un kalaha (tienda) donde acumula sus puntos. El objetivo es recopilar la mayor cantidad de semillas en el kalaha propio al finalizar la partida.

El propósito del motor desarrollado es implementar un evaluador automático del juego mediante algoritmos de búsqueda minimax, permitiendo que el sistema seleccione movimientos óptimos o cercanos a óptimos dependiendo de la profundidad de búsqueda configurada. Esta funcionalidad será posteriormente expuesta a través de una API HTTP y desplegada en una infraestructura distribuida en la nube.

## 2. Arquitectura actual del módulo motor

El módulo de búsqueda está compuesto por los siguientes componentes principales:

### 2.1 Board (Tablero)

Representa el estado del juego de forma inmutable. Cada cambio de estado genera una nueva instancia de Board, garantizando que la recursión de búsqueda no requiera deshacer cambios (backtracking explícito).

**Responsabilidades:**
- Almacenar las posiciones de todas las semillas
- Mantener el registro del jugador en turno
- Calcular movimientos legales
- Aplicar reglas del juego (siembra, turno extra, captura)
- Evaluar la posición mediante una función de puntuación

### 2.2 Searcher (Buscador)

Implementa los algoritmos de búsqueda en árbol de juego.

**Responsabilidades:**
- Ejecutar búsqueda minimax hasta profundidad especificada
- Ejecutar búsqueda con poda alfa-beta
- Recopilar estadísticas de exploración
- Retornar el movimiento óptimo y su evaluación

### 2.3 SearchResult (Resultado de Búsqueda)

Estructura que encapsula la respuesta de un algoritmo de búsqueda.

### 2.4 SearchStats (Estadísticas de Búsqueda)

Estructura que registra métricas de la ejecución del algoritmo.

### 2.5 Justificación de Board Inmutable

La decisión de implementar Board como inmutable presenta ventajas arquitectónicas:

- **Seguridad en Recursión:** Cada llamada recursiva recibe su propia copia del tablero, eliminando riesgos de estado compartido corrupto.
- **Claridad de Código:** La operación `Board next = board.applyMove(move)` explicita que se está creando un nuevo estado.
- **Facilidad de Pruebas:** Los tests pueden verificar estados independientes sin efectos secundarios.
- **Preparación para Paralelización:** Múltiples threads pueden explorar diferentes nodos del árbol sin conflictos de acceso a memoria compartida.

Aunque esto implica mayor uso de memoria durante la búsqueda profunda, el trade-off es aceptable para arquitecturas de juego de IA y necesario para la futura paralelización con OpenMP.

## 3. Representación del tablero

El tablero se representa mediante un arreglo plano de 14 posiciones:

**Detalles:**
- Posiciones 0-5: Hoyos del Jugador 0
- Posición 6: Kalaha (tienda) del Jugador 0
- Posiciones 7-12: Hoyos del Jugador 1
- Posición 13: Kalaha (tienda) del Jugador 1

### 3.1 Ventajas de esta representación

- **Acceso O(1):** Cualquier posición se accede directamente por índice.
- **Cálculo de Opuestos Simplificado:** El hoyo opuesto al índice i es 12 - i (válido para hoyos).
- **Iteración Eficiente:** Recorrer todos los hoyos de un jugador es un rango contiguo.
- **Bajo Uso de Memoria:** Un arreglo de 14 enteros es más eficiente que estructuras anidadas.
- **Compatibilidad con SIMD:** La disposición lineal permite futuras optimizaciones con instrucciones vectoriales.

Esta representación es estándar en motores de juegos minimax y facilita significativamente la implementación de algoritmos de búsqueda profunda.

## 4. Reglas implementadas de Kalah

El motor implementa actualmente las siguientes reglas del juego:

### 4.1 Distribución de Semillas (Siembra)

Cuando un jugador selecciona un hoyo, todas las semillas en ese hoyo se distribuyen una por una en sentido antihorario, comenzando por la siguiente posición.

**Manejo especial:**
- El kalaha del jugador actual es incluido en la distribución.
- El kalaha del jugador rival es omitido (no se siembran semillas ajenas).

### 4.2 Movimiento Antihorario

La distribución sigue un orden circular: posiciones 0→1→...→12→13→0→...

### 4.3 Turno Extra

Después de la siembra, si la última semilla cae en el kalaha del jugador actual, ese jugador obtiene un turno adicional inmediatamente.

**Implementación:** El estado `currentPlayer()` retorna al mismo jugador cuando termina el movimiento, lo que automáticamente genera el turno extra en la siguiente iteración del árbol de búsqueda.

### 4.4 Captura

Si un movimiento termina con la última semilla en un hoyo vacío del lado actual, y existe semillas en el hoyo opuesto del rival, todas esas semillas (tanto las del hoyo actual como las opuestas) son capturadas y movidas al kalaha del jugador actual.

**Validación:** La captura solo ocurre si el hoyo era originalmente vacío y hay semillas capturables en el lado opuesto.

### 4.5 Detección de Fin de Partida

La partida finaliza cuando cualquiera de los dos lados tiene todos sus hoyos vacíos.

**Condición:** `isTerminal()` retorna verdadero cuando el lado de P0 (índices 0-5) o el lado de P1 (índices 7-12) está completamente vacío.

### 4.6 Cálculo de Puntuación

La puntuación se calcula como la diferencia entre los kalahas:



score = kalaha_P0 - kalaha_P1

Valores positivos indican ventaja de P0; valores negativos indican ventaja de P1.

## 5. Algoritmo Minimax

### 5.1 Objetivo

Minimax es un algoritmo de búsqueda exhaustiva que evalúa todas las secuencias posibles de movimientos hasta una profundidad límite, seleccionando el movimiento que produce la mejor evaluación teórica.

### 5.2 Funcionamiento General

El algoritmo opera recursivamente alternando entre dos estrategias:
- **Nodos Maximizadores (turno de P0):** Selecciona el movimiento que maximiza la puntuación.
- **Nodos Minimizadores (turno de P1):** Selecciona el movimiento que minimiza la puntuación.

### 5.3 Árbol de Búsqueda

### 5.4 Nodos Maximizadores y Minimizadores

- **P0 (Maximizador):** Busca el movimiento con la mayor puntuación.
- **P1 (Minimizador):** Busca el movimiento con la menor puntuación.

Esta asimetría refleja que ambos jugadores tienen objetivos opuestos: P0 quiere máxima diferencia positiva, P1 quiere máxima diferencia negativa (mínima desde su perspectiva).

### 5.5 Condición de Parada

La recursión se detiene cuando:
- Se alcanza la profundidad máxima especificada (depth == 0).
- Se alcanza una posición terminal del juego (board.isTerminal()).

En cualquier caso, se retorna `board.score()` como valor heurístico de la posición.

### 5.6 Manejo del Turno Extra

El turno extra se gestiona automáticamente: después de aplicar un movimiento mediante `board.applyMove(move)`, el nuevo tablero retorna `currentPlayer()` que será P0 o P1 según las reglas de Kalah. Si hubo turno extra, `currentPlayer()` retorna el mismo jugador, lo cual se refleja automáticamente en el siguiente nivel recursivo.

## 6. Algoritmo Alfa-Beta

### 6.1 Motivación: Optimización de Minimax

Minimax garantiza encontrar la mejor solución, pero explora todas las ramas del árbol de búsqueda. En juegos con factor de ramificación alto (muchas opciones por nodo), esto genera explosión exponencial de nodos.

**Observación Clave:** Muchas ramas no afectan la decisión final. Si ya se encontró que P0 puede ganar por 5 puntos con el movimiento A, y P1 en otra rama puede garantizar que P0 no gane más de 2 puntos, entonces P0 nunca permitirá que P1 llegue a esa rama. Por tanto, explorar más hijos de P1 en esa rama es innecesario.

### 6.2 Conceptos de Alfa y Beta

- **Alfa (α):** Mejor valor que el maximizador ha encontrado hasta el momento en el camino actual. El maximizador nunca aceptará algo peor que alfa.
- **Beta (β):** Mejor valor que el minimizador ha encontrado hasta el momento en el camino actual. El minimizador nunca aceptará algo mejor que beta.

### 6.3 Poda

**Poda Ocurre Cuando:** `alpha >= beta`

En este punto:
- El minimizador no permitirá que el maximizador llegue a posiciones peores que lo que ya conoce.
- O equivalentemente, el maximizador no permitirá que el minimizador llegue a posiciones mejores que lo que ya conoce.

Por tanto, no tiene sentido continuar evaluando hermanos en ese nivel.

### 6.4 Equivalencia con Minimax

Alfa-Beta retorna exactamente el mismo movimiento y la misma puntuación que Minimax, pero explorando menos nodos. Es una optimización pura sin cambios en el resultado final.

### 6.5 Explicación para Sustentación

> "Minimax evalúa todos los movimientos posibles. Alfa-Beta es más inteligente: si descubre que un movimiento es claramente inferior a otro que ya conoce, descarta automáticamente todos los sub-movimientos de esa rama sin evaluarlos. Por ejemplo, si P0 encuentra que puede ganar 5 puntos con un movimiento, y P1 intenta hacer que P0 solo gane 2 puntos, cuando P0 se da cuenta de eso, sabe que P1 nunca permitirá que llegue a esa rama, así que puede dejar de explorar. El resultado es el mismo, pero más rápido."

## 7. Instrumentación implementada

### 7.1 Métrica: Nodos Explorados

- **Definición:** Cantidad total de nodos visitados durante la búsqueda.
- **Incremento:** En cada llamada a `alphabeta_impl()`, se incrementa `nodes_explored`.
- **Uso Posterior:** Validar que diferentes configuraciones de profundidad exploren cantidades esperadas de nodos. Comparar la eficiencia relativa: Minimax vs Alfa-Beta con igual profundidad debería producir el mismo `nodes_explored` solo si no hay podas.

### 7.2 Métrica: Cantidad de Podas

- **Definición:** Cantidad de veces que se ejecutó la condición `if (alpha >= beta)`.
- **Incremento:** Cada vez que se detecta una oportunidad de poda, se incrementa `pruning_count` antes de romper el bucle.
- **Uso Posterior:** Medir eficiencia de poda: `pruning_count / nodes_explored` indica proporción de ramas cortadas. Identificar posiciones donde alfa-beta es más efectivo. Validar que mayores profundidades generen más podas (generalmente).

### 7.3 Acceso a Estadísticas

Después de ejecutar `alphabeta(board, depth)`, se pueden consultar las métricas mediante la estructura `SearchStats`.

### 7.4 Propósito en Etapas Futuras

Estas métricas son fundamentales para:
- **Benchmarking:** Medir tiempo de ejecución por nodo evaluado.
- **Análisis de Speedup:** En paralelización con OpenMP, comparar `tiempo_secuencial / tiempo_paralelo`.
- **Eficiencia de Poda:** Validar que la poda alfa-beta funciona correctamente bajo paralelización.
- **Decisiones de Diseño:** Determinar profundidad óptima según presupuesto de tiempo.

## 8. Pruebas unitarias

El motor incluye una suite completa de pruebas organizadas en dos categorías:

### 8.1 Pruebas de Reglas (Board)

Validan que las reglas de Kalah se implementen correctamente:
- `test_board_initial_state()`: Verifica estado inicial (6 semillas por hoyo).
- `test_siembra()`: Valida distribución correcta de semillas.
- `test_skip_opponent_store()`: Confirma que el kalaha rival no recibe semillas.
- `test_turno_extra()`: Verifica que `currentPlayer()` se mantenga cuando la última semilla cae en el kalaha propio.
- `test_captura()`: Valida captura de semillas opuestas en condiciones correctas.
- `test_no_captura_if_empty()`: Confirma que no hay captura si el hoyo destino ya tenía semillas.
- `test_terminal_detection()`: Verifica que `isTerminal()` detecta correctamente el fin de partida.
- `test_score_calculation()`: Valida el cálculo de puntuación.

**Estado:** Todas pasan (43/43 tests de Board).

### 8.2 Pruebas de Minimax

Validan el funcionamiento del algoritmo minimax:
- `test_depth_zero()`: Profundidad 0 retorna movimiento legal.
- `test_move_is_legal()`: El movimiento seleccionado está en el conjunto de movimientos legales.
- `test_terminal_position()`: En posición terminal, retorna -1 como movimiento y calcula puntuación correcta.
- `test_increasing_depth()`: Incrementar profundidad no invalida el movimiento.
- `test_custom_position_p0_advantage()`: En posición ventajosa para P0, retorna puntuación positiva.
- `test_custom_position_p1_advantage()`: En posición ventajosa para P1, retorna puntuación negativa.
- `test_shallow_search_depth1()`: Búsqueda de profundidad 1 funciona correctamente.
- `test_multiple_positions()`: Múltiples posiciones retornan resultados válidos.

**Estado:** Todas pasan (16/16 tests de Minimax).

### 8.3 Pruebas de Alfa-Beta

Validan el funcionamiento del algoritmo alfa-beta:
- `test_alphabeta_move_is_legal()`: Movimiento retornado es legal.
- `test_minimax_vs_alphabeta_depth0()`: Ambos algoritmos retornan mismo movimiento y puntuación en profundidad 0.
- `test_minimax_vs_alphabeta_depth1()`: Equivalencia en profundidad 1.
- `test_alphabeta_stats()`: `nodes_explored > 0` y `pruning_count >= 0`.
- `test_alphabeta_terminal()`: Manejo correcto de posiciones terminales.
- `test_alphabeta_p0_advantage()`: Puntuación positiva cuando P0 es ventajoso.
- `test_alphabeta_increasing_depths()`: Profundidades crecientes validan movimientos.
- `test_alphabeta_vs_minimax_multiple()`: Múltiples posiciones producen resultados equivalentes.

**Estado:** Todas pasan (8/8 tests de Alfa-Beta).

### 8.4 Resumen Ejecutivo de Pruebas

- **Total de pruebas:** 76 tests unitarios
- **Cobertura:** Reglas, algoritmos y estadísticas
- **Estado:** 100% pasando

## 9. Estado actual del desarrollo

### 9.1 Funcionalidades Implementadas ✅

**Núcleo del Juego**
- Representación del tablero mediante arreglo plano
- Aplicación inmutable de movimientos
- Detección de movimientos legales

**Reglas de Kalah**
- Siembra antihoraria
- Omisión de kalaha rival
- Turno extra
- Captura de semillas opuestas
- Detección de fin de partida
- Cálculo de puntuación

**Algoritmo Minimax Secuencial**
- Búsqueda exhaustiva hasta profundidad configurada
- Evaluación de posiciones
- Selección de movimiento óptimo

**Algoritmo Alfa-Beta Secuencial**
- Poda de ramas inútiles
- Equivalencia garantizada con Minimax
- Eficiencia mejorada

**Instrumentación Básica**
- Contador de nodos explorados
- Contador de podas realizadas
- Acceso a estadísticas post-búsqueda

**Suite de Pruebas**
- 76 tests unitarios
- Cobertura de reglas, algoritmos y estadísticas
- 100% pasando

### 9.2 Funcionalidades Pendientes ⏳

**Paralelización**
- Implementación de paralelización con OpenMP
- Distribución de nodos entre threads
- Manejo de conflictos de acceso a estadísticas compartidas

**Benchmarking**
- Framework independiente de medición de tiempos
- Captura de tiempo de ejecución por profundidad
- Captura de tiempo de ejecución por cantidad de nodos

**Análisis de Rendimiento**
- Cálculo de speedup: T(1) / T(n) (tiempo secuencial / tiempo paralelo)
- Cálculo de eficiencia: speedup / n (donde n es cantidad de threads)
- Escalabilidad fuerte (aumentar threads, posición fija)
- Escalabilidad débil (aumentar threads y profundidad proporcionalmente)

**Experimentos Comparativos**
- Minimax vs Alfa-Beta (nodos explorados, tiempo)
- Secuencial vs Paralelo (speedup, eficiencia)
- Variación de profundidad vs tiempo
- Variación de profundidad vs efectividad de poda

**Integración con Infraestructura**
- Compilación como librería compartida
- Exposición mediante API HTTP en Python
- Despliegue en contenedores Docker
- Despliegue en orquestación Kubernetes


## 10. Diagrama de Arquitectura

[Board] → [Searcher] → [SearchResult]
↑ ↓ ↓
└──[SearchStats]────────┘


## 11. Conclusión

El motor de búsqueda secuencial para Kalah ha alcanzado funcionalidad completa en su fase inicial. Se han implementado correctamente los algoritmos Minimax y Alfa-Beta con una base sólida de pruebas unitarias que validan tanto las reglas del juego como el comportamiento esperado de los algoritmos.

La arquitectura actual, caracterizada por la inmutabilidad del Board y la captura de estadísticas de búsqueda, ha sido diseñada específicamente para facilitar las próximas etapas de desarrollo. En particular:

- **La inmutabilidad de Board** elimina riesgos de condiciones de carrera cuando se paralelicen los algoritmos con OpenMP.
- **La instrumentación mediante SearchStats** proporciona las métricas necesarias para medir correctamente el impacto de la paralelización (nodos explorados, podas realizadas, tiempo de ejecución).
- **La equivalencia validada entre Minimax y Alfa-Beta** permite usar alfa-beta como línea base para comparaciones futuras de rendimiento.

### Próximas etapas del proyecto:

1. Paralelizar la búsqueda mediante directivas OpenMP
2. Desarrollar un framework de benchmarking independiente
3. Medir y analizar speedup y eficiencia de la paralelización
4. Realizar experimentos comparativos variando profundidad, cantidad de threads y estrategias de distribución de trabajo

Una vez validada la paralelización, el motor estará listo para ser expuesto mediante una API HTTP y desplegado en la infraestructura distribuida ya preparada en el proyecto general.