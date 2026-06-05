# motor/Dockerfile
#
# Imagen STANDALONE del motor C++/OpenMP.
# Útil para pruebas del motor de forma aislada (benchmark, CLI, smoke tests).
# En producción el motor NO se ejecuta como servicio HTTP separado; el backend
# lo incluye y lo invoca directamente (ver backend/Dockerfile).
#
# Uso standalone:
#   docker build -t mancala-motor .
#   docker run --rm mancala-motor                             # modo demo
#   docker run --rm mancala-motor mancala_engine \
#       --board 4 4 4 4 4 4 0 4 4 4 4 4 4 0 --side 0 --depth 8 --threads 4
#   docker run --rm mancala-motor mancala_bench \
#       --depth 10 --positions /opt/motor/tests/suite_midgame.txt --threads 4

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 1: compilación
# ─────────────────────────────────────────────────────────────────────────────
FROM gcc:13-bookworm AS builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/motor

COPY CMakeLists.txt ./
COPY src/           ./src/
COPY bench/         ./bench/
COPY tests/         ./tests/

RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 2: imagen de ejecución mínima
# ─────────────────────────────────────────────────────────────────────────────
FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libgomp1 \
    && rm -rf /var/lib/apt/lists/*

# Binarios compilados
COPY --from=builder /opt/motor/build/mancala_engine /usr/local/bin/mancala_engine
COPY --from=builder /opt/motor/build/mancala_bench  /usr/local/bin/mancala_bench
RUN chmod +x /usr/local/bin/mancala_engine /usr/local/bin/mancala_bench

# Suites de posiciones para benchmark
COPY tests/ /opt/motor/tests/

# Usuario no-root
RUN useradd -r -u 1001 motor
USER motor

# Por defecto: modo demo del motor
CMD ["mancala_engine"]
