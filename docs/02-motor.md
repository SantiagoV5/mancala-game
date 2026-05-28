# 02 — Motor de Mancala

## Reglas de Kalah(6,4) implementadas

<!--
Describan las reglas exactas que implementa su motor: tablero de dos filas
de seis hoyos, cuatro semillas iniciales en cada hoyo, kalaha por jugador,
sentido antihorario, turno extra cuando la última semilla cae en kalaha
propio, captura cuando la última semilla cae en hoyo propio vacío y el
opuesto del rival contiene semillas, fin de juego cuando uno de los lados
queda vacío.
-->

## Función de evaluación heurística

<!--
Documenten la heurística usada. La heurística mínima exigida es:

$$
h(\text{estado}) = (\text{kalaha\_propio} - \text{kalaha\_rival})
                 + \alpha \cdot (\text{semillas\_lado\_propio} - \text{semillas\_lado\_rival})
$$

con $\alpha \in [0, 1]$ definido por el grupo. Justifiquen el valor escogido.
-->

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

<!-- Adapten el pseudocódigo a la implementación real y comenten desviaciones. -->

## Suite de pruebas unitarias

<!--
Describan las pruebas unitarias (en `motor/tests/`): casos cubiertos,
cómo se ejecutan, cobertura. Mostrar el comando que lanza la suite y
una captura o registro del resultado.
-->

## Equivalencia Alfa--Beta vs. Minimax

<!--
Evidencia de que Alfa--Beta produce el mismo movimiento óptimo que Minimax
a igual profundidad sobre el conjunto de posiciones de prueba. Tabla con
una columna por estrategia y una fila por posición.
-->
