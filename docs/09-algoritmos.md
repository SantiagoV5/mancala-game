# Algoritmos utilizados en el proyecto

Este documento explica cómo funciona el juego Kalah(6,4) en este repositorio y dónde está implementada cada parte del código. La idea es que te sirva para exponer: primero se entiende el flujo general, luego el motor C++, después el backend Python, y por último la parte de medición de rendimiento.

## Índice

1. [Mapa del código](#mapa-del-código)
2. [Reglas del juego y modelo del tablero](#reglas-del-juego-y-modelo-del-tablero)
3. [Búsqueda Minimax](#búsqueda-minimax)
4. [Poda Alfa-Beta](#poda-alfa-beta)
5. [Función de evaluación heurística](#función-de-evaluación-heurística)
6. [Paralelización con OpenMP](#paralelización-con-openmp)
7. [Backend Python](#backend-python)
8. [Punto de entrada del motor](#punto-de-entrada-del-motor)
9. [Benchmark y medición](#benchmark-y-medición)
10. [Resumen para exponer](#resumen-para-exponer)

---

## Mapa del código

La aplicación se divide en cuatro capas principales:

- [motor/src/board.h](../motor/src/board.h#L9): define el tablero, sus constantes y la API para mover fichas.
- [motor/src/board.cpp](../motor/src/board.cpp#L30): implementa las reglas del juego, captura, turno extra y fin de partida.
- [motor/src/engine.h](../motor/src/engine.h#L9): define la estructura `Engine::Result` y las funciones de búsqueda.
- [motor/src/engine.cpp](../motor/src/engine.cpp#L25): implementa Minimax, Alfa-Beta, evaluación y paralelización.
- [motor/src/main.cpp](../motor/src/main.cpp#L136): recibe argumentos por CLI, ejecuta el motor y serializa JSON.
- [backend/app/main.py](../backend/app/main.py#L84): valida peticiones HTTP, llama al motor como subproceso y devuelve la respuesta.

Si quieres contar el flujo en una sola frase, es este: frontend -> backend -> motor -> búsqueda del árbol -> respuesta JSON.

---

## Reglas del juego y modelo del tablero

### Cómo se representa el tablero

El tablero se guarda como un arreglo de 14 enteros. Las constantes principales están en [motor/src/board.h](../motor/src/board.h#L9):

- índices 0 a 5: hoyos del Jugador 1
- índice 6: kalaha del Jugador 1
- índices 7 a 12: hoyos del Jugador 2
- índice 13: kalaha del Jugador 2

La posición inicial se crea en [Board::Board()](../motor/src/board.cpp#L6), donde cada hoyo empieza con 4 semillas y ambas kalahas empiezan en 0.

### Qué hace cada función importante

- [Board::legal_moves](../motor/src/board.cpp#L30) recorre los 6 hoyos del jugador actual y devuelve solo los que no están vacíos.
- [Board::apply_move](../motor/src/board.cpp#L42) aplica una jugada completa: quita semillas, las distribuye una por una, salta la kalaha rival, maneja captura y detecta turno extra.
- [Board::is_terminal](../motor/src/board.cpp#L84) termina la partida cuando uno de los dos lados se queda sin semillas en sus hoyos.
- [Board::collect_remaining_seeds](../motor/src/board.cpp#L90) recoge lo que queda en el tablero cuando el juego termina y lo suma a las kalahas.

### Lógica real de una jugada

El flujo que sigue el motor es el mismo que verías jugando manualmente:

1. Se valida que el hoyo pertenece al jugador y no está vacío.
2. Se toman todas las semillas del hoyo elegido.
3. Se siembran en los índices siguientes del tablero, uno por uno.
4. Si la última semilla cae en la kalaha propia, el jugador conserva el turno.
5. Si la última semilla cae en un hoyo propio vacío y el opuesto tiene semillas, se captura todo hacia la kalaha.
6. Si uno de los lados queda vacío, la partida termina y las semillas restantes se recogen.

### Detalle importante para exponer

En [Board::apply_move](../motor/src/board.cpp#L42) hay tres decisiones clave que conviene explicar en voz alta:

- El rival no recibe semillas en su kalaha, porque el código la salta con `if (current == opponent_store) { current = next_index(current); }`.
- La captura solo ocurre si la última semilla cae en un hoyo propio que quedó con exactamente una semilla.
- El juego no se deja “a medias”: si la posición es terminal, el tablero se cierra con [collect_remaining_seeds](../motor/src/board.cpp#L90).

---

## Búsqueda Minimax

### Idea general

Minimax es el algoritmo clásico para juegos de suma cero. La idea es sencilla: el jugador de turno intenta maximizar su ventaja y el rival intenta reducirla.

En este proyecto, la interfaz pública está declarada en [motor/src/engine.h](../motor/src/engine.h#L16):

- [Engine::minimax](../motor/src/engine.h#L18)
- [Engine::alpha_beta](../motor/src/engine.h#L19)

El resultado de ambas búsquedas se guarda en [Engine::Result](../motor/src/engine.h#L9), que devuelve:

- `best_move`: la mejor jugada encontrada
- `evaluation`: la valoración heurística de esa posición
- `nodes_visited`: cuántos nodos del árbol se exploraron
- `prunes`: cuántas ramas se podaron

### Qué hace el código

La función pública [Engine::minimax](../motor/src/engine.cpp#L25) recorre todos los movimientos legales de la raíz. Para cada uno:

1. aplica la jugada sobre una copia del tablero,
2. calcula qué jugador mueve después, respetando el turno extra,
3. llama recursivamente a [minimax_search](../motor/src/engine.cpp#L147),
4. compara la puntuación obtenida y conserva la mejor.

La parte recursiva está en [Engine::minimax_search](../motor/src/engine.cpp#L147). Esa función:

- cuenta el nodo actual,
- corta cuando llega a profundidad 0 o a una posición terminal,
- usa [evaluate](../motor/src/engine.cpp#L138) como caso base,
- alterna entre maximizar y minimizar según [is_maximizing](../motor/src/engine.cpp#L233).

### Cómo explicarlo en clase

La frase más clara es esta: Minimax recorre el árbol de juego suponiendo que ambos jugadores juegan perfectamente. Si la posición es favorable para el jugador actual, el algoritmo intenta conservar o mejorar esa ventaja; si no, busca la menos mala.

### Complejidad

- temporal: $O(b^d)$, donde $b$ es el número medio de movimientos legales y $d$ la profundidad
- espacial: $O(d)$ por la recursión

En Kalah el árbol crece rápido, así que Minimax puro sirve para entender el problema, pero no es la versión más práctica para profundidades grandes.

---

## Poda Alfa-Beta

### Idea general

La poda Alfa-Beta mejora Minimax evitando ramas que ya no pueden cambiar el resultado. No cambia la respuesta final, solo reduce trabajo.

- `alpha` es la mejor cota que ya tiene el maximizador.
- `beta` es la mejor cota que ya tiene el minimizador.
- Si en algún punto `alpha >= beta`, la rama completa se puede cortar.

### Dónde está implementada

La función pública está en [Engine::alpha_beta](../motor/src/engine.cpp#L57) y la recursión en [Engine::alpha_beta_search](../motor/src/engine.cpp#L179).

### Qué hace el código exactamente

En la raíz, [alpha_beta](../motor/src/engine.cpp#L57) genera todos los movimientos legales. Si solo hay un hilo o una sola jugada posible, ejecuta una versión secuencial. Si hay varios hilos, reparte las ramas con OpenMP.

Dentro de [alpha_beta_search](../motor/src/engine.cpp#L179):

1. si se llega a profundidad 0 o a una posición terminal, devuelve `evaluate`;
2. si el nodo es maximizador, actualiza `alpha` con el mejor valor encontrado;
3. si el nodo es minimizador, actualiza `beta` con el mejor valor para el rival;
4. cuando `alpha >= beta`, incrementa `prunes` y deja de explorar esa rama.

### Qué conviene decir al exponer

Alfa-Beta no “adivina” nada. Simplemente ordena mejor la exploración y evita calcular ramas que ya sabemos que no van a influir en la decisión final.

### Complejidad

- mejor caso: $O(b^{d/2})$
- peor caso: $O(b^d)$
- en la práctica: suele explorar muchas menos posiciones que Minimax puro

La diferencia entre ambos algoritmos es una de las ideas centrales del proyecto.

---

## Función de evaluación heurística

### Por qué hace falta

Como el árbol no se explora hasta el final en todas las partidas, el motor necesita una manera de estimar si una posición intermedia es buena o mala.

### Fórmula

La heurística implementada en [Engine::evaluate](../motor/src/engine.cpp#L138) es:

$$
	ext{Eval}(board, player) = (store_{player} - store_{opponent}) + w \cdot (pits_{player} - pits_{opponent})
$$

Donde `w` es `heuristic_weight_`, cuyo valor por defecto es 0.1 según [Engine::Engine](../motor/src/engine.cpp#L21) y [motor/src/engine.h](../motor/src/engine.h#L16).

### Interpretación práctica

- si el valor es positivo, la posición favorece al jugador evaluado
- si es negativo, favorece al oponente
- la diferencia de kalahas pesa más que la cantidad de semillas en los hoyos

### Cómo lo explicaría en una exposición

La tienda propia representa puntos ya asegurados. Las semillas en los hoyos todavía no son puntos cerrados, así que se les da menos peso. Por eso el algoritmo valora primero lo que ya está ganado y luego el potencial del tablero.

---

## Paralelización con OpenMP

### Estrategia usada

La paralelización está hecha solo en la raíz del árbol, no en todos los niveles. Eso significa que cada movimiento legal inicial se le asigna a un hilo distinto, y después cada hilo hace su búsqueda Alfa-Beta de forma secuencial dentro de su propia rama.

### Dónde se ve en el código

La implementación está en [Engine::alpha_beta](../motor/src/engine.cpp#L57). El patrón clave es este:

- se crea un vector `branch_results` para guardar resultados por rama,
- se usa `#pragma omp parallel for num_threads(threads) schedule(static)`,
- cada hilo evalúa una jugada inicial independiente,
- luego se hace una reducción secuencial para elegir la mejor rama.

### Por qué esta estrategia tiene sentido

Es una forma sencilla y bastante segura de paralelizar un árbol de juego:

- no necesita sincronización compleja entre hilos,
- evita que varios hilos escriban sobre la misma estructura de búsqueda,
- aprovecha bien el paralelismo cuando hay varias jugadas en la raíz.

### Limitación importante

La poda Alfa-Beta pierde parte de su potencia cuando cada rama inicial se calcula aislada. Por eso esta técnica escala bien en la primera capa del árbol, pero no convierte automáticamente todo el algoritmo en linealmente más rápido.

---

## Backend Python

### Qué hace el backend

El backend no calcula el movimiento por sí mismo. Su tarea es:

1. recibir una petición HTTP,
2. validar que el tablero y los parámetros sean correctos,
3. lanzar el motor C++ como subproceso,
4. leer el JSON que el motor imprime por stdout,
5. devolver esa respuesta al frontend.

### Validación de entrada

La clase [MoveRequest](../backend/app/main.py#L84) define el esquema esperado por el endpoint `/move`.

- `board` debe tener 14 enteros
- `side` solo puede ser 0 o 1
- `depth` va de 1 a 20
- `threads` va de 1 a 64

Además, el backend comprueba que los valores del tablero no sean negativos y que no sea un tablero vacío. Esto está hecho en los validadores `board_values_non_negative` y `board_total_seeds`.

### CORS

La configuración CORS está en [app.add_middleware](../backend/app/main.py#L73). Su objetivo es permitir que el frontend consuma la API, especialmente durante el desarrollo local con `http://localhost:8080`.

### Invocación del motor

La función clave es [_invoke_motor](../backend/app/main.py#L200).

Ese método:

- construye la llamada de consola con `MOTOR_BIN`, `--side`, `--depth`, `--threads` y `--board`,
- usa `subprocess.run(..., timeout=MOTOR_TIMEOUT)` para evitar bloqueos,
- captura `stdout` y `stderr`,
- valida que la salida sea JSON,
- comprueba que el JSON incluya `move`, `evaluation`, `elapsed_ms`, `nodes`, `prunes` y `threads_used`.

### Endpoints

- [POST /move](../backend/app/main.py#L294): calcula la mejor jugada y devuelve métricas de búsqueda.
- [GET /healthz](../backend/app/main.py#L322): liveness probe; solo verifica que el proceso siga vivo.
- [GET /readyz](../backend/app/main.py#L331): readiness probe; verifica que el binario del motor exista y sea ejecutable.
- [GET /metrics](../backend/app/main.py#L351): expone métricas acumuladas en texto plano compatible con Prometheus.

### Punto importante para la exposición

Aquí hay una diferencia conceptual útil: el backend es un traductor entre HTTP y CLI. No implementa la inteligencia del juego; solo valida, llama al motor y empaqueta el resultado.

---

## Punto de entrada del motor

### Archivo principal

El binario oficial del motor está en [motor/src/main.cpp](../motor/src/main.cpp#L231). Ese archivo tiene dos modos:

- modo demo, sin argumentos, para mostrar el tablero y una ejecución de ejemplo;
- modo CLI/servicio, que es el que usa el backend.

### Parseo de argumentos

La función [parse_cli](../motor/src/main.cpp#L136) interpreta la línea de comandos.

Espera estas opciones:

- `--board` seguido de 14 enteros
- `--side` con valor 0 o 1
- `--depth` opcional
- `--threads` opcional

Si falta `--board` o `--side`, el programa devuelve error. Después, en `main`, los valores se sanitizan para que `depth` y `threads` no bajen de 1.

### Serialización JSON

La función [print_json](../motor/src/main.cpp#L205) imprime una sola línea JSON por stdout. Eso es importante porque el backend lee esa salida directamente.

La respuesta contiene:

- la jugada elegida,
- la evaluación heurística,
- el tiempo total en milisegundos,
- nodos visitados,
- podas realizadas,
- hilos usados realmente.

### Qué conviene remarcar

El motor no expone una API HTTP. Habla por argumentos y stdout. Esa decisión simplifica la integración con el backend y hace que el proceso sea fácil de contenedorar.

---

## Benchmark y medición

### Objetivo

La parte de benchmark sirve para medir si la paralelización realmente acelera la búsqueda y en qué condiciones deja de ser rentable.

### Qué se mide

Normalmente se comparan:

- tiempo total de búsqueda,
- número de nodos explorados,
- número de podas,
- speedup al aumentar hilos,
- eficiencia por hilo.

Las fórmulas más útiles son:

$$
Speedup(p) = \frac{Tiempo(1\ hilo)}{Tiempo(p\ hilos)}
$$

$$
Eficiencia(p) = \frac{Speedup(p)}{p} \times 100\%
$$

### Dónde está el soporte

El proyecto incluye:

- `motor/bench/bench.cpp`: ejecuta pruebas y genera CSV,
- `motor/run_experiments.sh`: automatiza las corridas con varias profundidades y varios hilos,
- `motor/bench/resultados_midgame/`: ejemplos de resultados ya generados.

### Cómo contarlo

El benchmark no es solo una tabla de tiempos. Sirve para demostrar una idea de ingeniería: no basta con paralelizar, también hay que medir si la paralelización compensa el costo adicional.

---

## Resumen para exponer

Si tienes que explicarlo rápido, puedes usar este guion:

1. El tablero se representa con 14 posiciones y la lógica real está en [motor/src/board.cpp](../motor/src/board.cpp#L30).
2. El motor busca jugadas con Minimax y lo optimiza con Alfa-Beta en [motor/src/engine.cpp](../motor/src/engine.cpp#L25).
3. Cuando la búsqueda no llega al final, usa una evaluación heurística basada en kalahas y semillas restantes.
4. La paralelización con OpenMP se hace en la raíz del árbol, no en toda la recursión.
5. El backend Python solo valida la entrada y llama al motor C++ como subproceso.

### Idea central del proyecto

El valor del trabajo no está solo en “hacer que juegue”, sino en combinar:

- reglas correctas del juego,
- búsqueda inteligente del árbol,
- poda para reducir trabajo,
- paralelización para acelerar,
- backend para exponerlo como servicio.

### Referencias técnicas

- Russell, S. J., & Norvig, P. *Artificial Intelligence: A Modern Approach*. Capítulos de búsqueda adversaria.
- OpenMP Architecture Review Board. *OpenMP Application Program Interface*.
- Código fuente del proyecto en `motor/` y `backend/`.

