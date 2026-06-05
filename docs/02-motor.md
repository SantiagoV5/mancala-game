# Motor de Búsqueda para Kalah (Mancala 6,4): Documentación Técnica

## 1. Introducción

Este módulo contiene la implementación oficial del motor de Mancala/Kalah (6,4) del proyecto. El objetivo del motor es evaluar posiciones, seleccionar jugadas y medir el rendimiento de la búsqueda mediante Minimax y Alfa-Beta con paralelización OpenMP.

La arquitectura actual está centrada en una sola implementación de producción. El backend Python invoca el binario `mancala_engine` como subproceso local, el benchmark `mancala_bench` reutiliza exactamente el mismo núcleo de reglas y búsqueda, y los tests oficiales validan las reglas del tablero con `tests/test_board.cpp`.

---

## 2. Arquitectura actual del módulo motor

La organización efectiva del módulo es la siguiente:

```text
motor/
├── src/
│   ├── board.h        # API oficial del tablero
│   ├── board.cpp      # Implementación de reglas y estado
│   ├── engine.h      # API del motor de búsqueda
│   ├── engine.cpp    # Minimax, Alfa-Beta y métricas
│   └── main.cpp     # Entrada principal del binario mancala_engine
├── bench/
│   └── bench.cpp     # Benchmark del motor oficial
├── tests/
│   └── test_board.cpp  # Pruebas oficiales de reglas
├── CMakeLists.txt    # Targets: mancala_engine, mancala_bench, mancala_tests
├── run_experiments.sh
├── analizar_resultados.py
└── Dockerfile
```

La idea central es que existe una única fuente de verdad para las reglas del juego y para la búsqueda:

- `board.h / board.cpp` definen el tablero, su estado y las operaciones válidas.
- `engine.h / engine.cpp` implementan la exploración del árbol de juego.
- `main.cpp` expone el binario `mancala_engine` que consume el backend.
- `bench/bench.cpp` ejecuta experimentos de rendimiento sobre el mismo motor.
- `tests/test_board.cpp` verifica el comportamiento funcional del tablero.

---

## 3. Componentes del motor oficial

### 3.1 `Board`

`Board` representa una posición de Kalah(6,4) con 14 casillas en orden canónico. La clase ofrece operaciones para:

- listar movimientos legales con `legal_moves()`,
- aplicar movimientos con `apply_move()`,
- consultar si la posición es terminal con `is_terminal()`,
- leer semillas de cada kalaha con `store()`,
- contar semillas en cada lado con `pit_count()`.

### 3.2 `Engine`

`Engine` encapsula la búsqueda Minimax y Alfa-Beta. El motor devuelve el movimiento recomendado y métricas como:

- evaluación final,
- nodos visitados,
- podas Alfa-Beta,
- tiempo de ejecución,
- hilos utilizados cuando corresponde.

La paralelización se aplica con OpenMP en el nivel superior de la búsqueda para comparar versiones secuenciales y paralelas en el benchmark.

### 3.3 `main.cpp`

`main.cpp` es la entrada oficial del ejecutable `mancala_engine`. Soporta:

- un modo CLI usado por el backend para recibir tablero, lado, profundidad e hilos;
- un modo demostración para inspección manual.

El binario imprime un JSON con la decisión del motor y sus métricas, de forma que el backend pueda consumirlo directamente.

### 3.4 `bench/bench.cpp`

`mancala_bench` reutiliza el mismo tablero y el mismo motor para medir:

- nodos explorados,
- podas,
- tiempos,
- speedup,
- eficiencia por configuración de profundidad e hilos.

No existe una segunda implementación del motor: el benchmark usa exactamente la misma base de producción.

### 3.5 `tests/test_board.cpp`

La suite oficial de tests cubre las reglas principales del tablero:

- estado inicial,
- movimientos legales,
- siembra de semillas,
- omisión de la kalaha rival,
- detección de terminalidad,
- turno extra,
- captura,
- constructor desde estado personalizado.

---

## 4. Flujo de ejecución del sistema

El sistema completo sigue este flujo:

```text
Frontend
   ↓ HTTP
Backend FastAPI
   ↓ subprocess.run(...)
mancala_engine
```

El frontend no habla con el motor directamente. El backend recibe la solicitud, prepara los argumentos del binario y devuelve la respuesta JSON generada por el motor.

El benchmark sigue un flujo independiente para experimentación local:

```text
mancala_bench
   ↓
mismo núcleo Board + Engine
```

---

## 5. Construcción y despliegue

### 5.1 Targets de CMake

El proyecto del motor expone tres binarios activos:

- `mancala_engine`
- `mancala_bench`
- `mancala_tests`

### 5.2 Integración con backend y Docker

El backend ejecuta el binario local mediante `subprocess`, lo que permite mantener una integración simple y estable. Docker empaqueta el binario oficial junto con el backend sin necesidad de levantar un servicio HTTP adicional para el motor.

---

## 6. Resultado de la unificación

La situación final del proyecto es una sola línea de implementación para el motor:

- una sola API de tablero,
- una sola API de búsqueda,
- un solo binario oficial,
- un benchmark que reutiliza la misma lógica,
- una suite de tests centrada en la API oficial.

Esto simplifica mantenimiento, pruebas y despliegue sin cambiar el comportamiento funcional del sistema.
