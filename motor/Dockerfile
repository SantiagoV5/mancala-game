# motor/Dockerfile
#
# Contenedor INDEPENDIENTE del motor C++/OpenMP con servidor HTTP.
# Expone puerto 9001 para comunicación con el backend.
# El motor NO está incrustado en el backend; es un servicio separado.

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 1: compilación
# ─────────────────────────────────────────────────────────────────────────────
FROM gcc:13-bookworm AS builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       cmake \
       curl \
       git \
       libssl-dev \
       libbrotli-dev \
       zlib1g-dev \
       pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/motor

# Copiar fuentes
COPY motor/CMakeLists.txt ./
COPY motor/src/           ./src/
COPY motor/bench/         ./bench/
COPY motor/tests/         ./tests/

# Instalar dependencias de desarrollo (nlohmann_json, cpp-httplib)
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

# Descargar cpp-httplib (header-only)
RUN mkdir -p /opt/motor/include/httplib \
     && curl -fsSL https://github.com/yhirose/cpp-httplib/releases/download/v0.11.5/httplib.h \
         -o /opt/motor/include/httplib.h \
     || curl -fsSL https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h \
         -o /opt/motor/include/httplib.h

# Compilar - forzando enlace con SSL, Brotli y Zlib
RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_PREFIX_PATH=/usr/include \
        -DCMAKE_EXE_LINKER_FLAGS="-lssl -lcrypto -lbrotlidec -lbrotlienc -lz" \
    && cmake --build build -j"$(nproc)"

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 2: imagen de ejecución
# ─────────────────────────────────────────────────────────────────────────────
FROM gcc:13-bookworm

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       libgomp1 \
       libssl3 \
       libbrotli1 \
       zlib1g \
    && rm -rf /var/lib/apt/lists/*

# Usuario no-root
RUN useradd -r -u 1001 -m motor

# Copiar binarios compilados desde el builder
COPY --from=builder /opt/motor/build/mancala_motor_http /usr/local/bin/mancala_motor_http
COPY --from=builder /opt/motor/build/mancala_engine /usr/local/bin/mancala_engine
COPY --from=builder /opt/motor/build/mancala_bench  /usr/local/bin/mancala_bench

RUN chmod +x /usr/local/bin/mancala_motor_http \
             /usr/local/bin/mancala_engine \
             /usr/local/bin/mancala_bench

# Cambiar a usuario no-root
USER motor:motor

# Puerto del servidor HTTP
EXPOSE 9001

# Comando por defecto: servidor HTTP
CMD ["/usr/local/bin/mancala_motor_http"]

# ─────────────────────────────────────────────────────────────────────────────
# Labels
# ─────────────────────────────────────────────────────────────────────────────
LABEL org.opencontainers.image.title="Mancala Motor HTTP"
LABEL org.opencontainers.image.description="C++ motor for Kalah(6,4) with OpenMP parallelization and HTTP server"
LABEL org.opencontainers.image.version="1.0.0"