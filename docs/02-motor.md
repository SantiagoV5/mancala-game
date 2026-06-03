# 02 — Motor de Mancala

## Reglas de Kalah(6,4) implementadas

El motor implementa Kalah(6,4) sobre un tablero de 14 posiciones:

- 6 hoyos por lado y 1 kalaha por jugador.
- Estado inicial con 4 semillas en cada hoyo y 0 en ambos kalahas.
- Numeración interna de izquierda a derecha para cada lado:
    - Jugador 1: hoyos 0 a 5, kalaha 6.
    - Jugador 2: hoyos 7 a 12, kalaha 13.
- El movimiento siembra una semilla por casilla en sentido antihorario y salta el kalaha rival.
- Si la última semilla cae en el kalaha propio, el jugador conserva el turno.
- Si la última semilla cae en un hoyo propio vacío y el hoyo opuesto tiene semillas, se realiza captura y ambas pilas pasan al kalaha propio.
- El juego termina cuando uno de los lados queda vacío; en ese caso, las semillas restantes del lado contrario se trasladan a su kalaha.

La implementación vive en [motor/src/board.cpp](/home/fillhx/Escritorio/proyecto-final-infraestructuras-2026-i-lucho-diaz/motor/src/board.cpp) y los casos clave están en `apply_move`, `is_terminal` y `collect_remaining_seeds`.

## Función de evaluación heurística

La heurística actual sigue la forma mínima exigida:

$$
h(\text{estado}) = (\text{kalaha\_propio} - \text{kalaha\_rival})
                                 + \alpha \cdot (\text{semillas\_lado\_propio} - \text{semillas\_lado\_rival})
$$

En la implementación actual, $\alpha = 0.1$; es decir, el kalaha pesa mucho más que las semillas restantes en los hoyos. Esa elección favorece posiciones materialmente ganadas y evita que la búsqueda sobrevalore acumulaciones temporales de semillas que no se traducen en ventaja real.

La función está en [motor/src/engine.cpp](/home/fillhx/Escritorio/proyecto-final-infraestructuras-2026-i-lucho-diaz/motor/src/engine.cpp) dentro de `Engine::evaluate`.

## Pseudocódigo de Minimax con poda Alfa--Beta

```text
function alphabeta(estado, depth, alpha, beta, jugador):
    if depth == 0 or es_terminal(estado):
        return h(estado)
    if jugador == MAX:
        valor = -infinito
        for hijo in movimientos_legales(estado):
            valor = max(valor, alphabeta(hijo, depth - 1, alpha, beta, MIN))
            alpha = max(alpha, valor)
            if alpha >= beta: break       # poda
        return valor
    else:
        valor = +infinito
        for hijo in movimientos_legales(estado):
            valor = min(valor, alphabeta(hijo, depth - 1, alpha, beta, MAX))
            beta = min(beta, valor)
            if alpha >= beta: break       # poda
        return valor
```

La implementación real conserva esa estructura general, con dos diferencias importantes:

- El motor evalúa siempre desde la perspectiva del jugador raíz, no alternando signos en cada nivel.
- Si una jugada concede turno extra, el siguiente nivel usa el mismo jugador y no invierte MAX/MIN.

Además, `alpha_beta` paraleliza únicamente la expansión de las jugadas raíz con OpenMP. Cada rama calcula su subárbol de forma independiente y luego se consolidan los resultados para escoger la mejor jugada. La versión secuencial equivalente está en `Engine::minimax`.

## Suite de pruebas unitarias

En este momento la suite de pruebas todavía no está terminada. El archivo [motor/tests/test_board.cpp](/home/fillhx/Escritorio/proyecto-final-infraestructuras-2026-i-lucho-diaz/motor/tests/test_board.cpp) sigue siendo un stub que retorna error intencionalmente, así que aún no hay cobertura automatizada real para las reglas del tablero ni para la búsqueda.

Lo que sí está disponible es el benchmark funcional en [motor/bench/bench.cpp](/home/fillhx/Escritorio/proyecto-final-infraestructuras-2026-i-lucho-diaz/motor/bench/bench.cpp). El comando que hoy compila y ejecuta el motor es:

```bash
cmake -S motor -B motor/build
cmake --build motor/build --target mancala_bench -j2
./motor/build/mancala_bench --depth 2 --positions motor/tests/suite.txt
```

Resultado observado con `depth=2` sobre `motor/tests/suite.txt`:

```text
idx   pl  min_move    ab_move     min_nodes     ab_nodes      prunes      min_ms        ab_ms         ok
0     P1  2           2           47            47            0           0             0             yes
1     P1  0           0           32            32            0           0             0             yes
2     P1  1           1           24            24            0           0             0             yes
3     P1  4           4           8             8             0           0             0             yes
4     P1  2           2           6             6             0           0             0             yes
```

## Equivalencia Alfa--Beta vs. Minimax

Con la implementación actual, Alfa--Beta y Minimax devuelven la misma jugada óptima sobre el conjunto de prueba incluido en `motor/tests/suite.txt` a profundidad 2.

| Posición | Minimax | Alfa--Beta | ¿Coinciden? |
| --- | --- | --- | --- |
| 0 | 2 | 2 | Sí |
| 1 | 0 | 0 | Sí |
| 2 | 1 | 1 | Sí |
| 3 | 4 | 4 | Sí |
| 4 | 2 | 2 | Sí |

Si más adelante agregan una suite formal en `motor/tests/`, esta sección debería actualizarse con resultados de esa suite y con profundidades adicionales.
