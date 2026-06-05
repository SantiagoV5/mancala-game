# =============================================================================
# backend/Dockerfile  —  versión corregida
# =============================================================================

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 1: compilar el motor C++/OpenMP
# ─────────────────────────────────────────────────────────────────────────────
FROM gcc:13-bookworm AS engine-builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

COPY motor/CMakeLists.txt ./CMakeLists.txt
COPY motor/src/            ./src/
COPY motor/bench/          ./bench/
COPY motor/tests/          ./tests/

# -static-libstdc++ y -static-libgcc evitan la dependencia de GLIBCXX_3.4.32
# en la imagen final, que solo trae la versión de GCC 12.
RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
    && cmake --build build --target mancala_engine -j"$(nproc)"

# ─────────────────────────────────────────────────────────────────────────────
# Etapa 2: imagen Python de producción
# ─────────────────────────────────────────────────────────────────────────────
FROM python:3.11-slim-bookworm

# libgomp1 → runtime OpenMP (libgomp.so.1); libgcc y libstdc++ van estáticos
RUN apt-get update \
    && apt-get install -y --no-install-recommends libgomp1 \
    && rm -rf /var/lib/apt/lists/*

# Usuario no-root creado ANTES de copiar archivos
RUN useradd -r -u 1001 -m backend

COPY --from=engine-builder /build/build/mancala_engine /usr/local/bin/mancala_engine
RUN chmod +x /usr/local/bin/mancala_engine

WORKDIR /app

COPY backend/requirements.txt ./requirements.txt
RUN pip install --no-cache-dir -r requirements.txt

COPY backend/app/ ./app/
# Asignar propietario al usuario que ejecutará el proceso
RUN chown -R backend:backend /app

ENV MOTOR_BIN="/usr/local/bin/mancala_engine" \
    DEFAULT_DEPTH="8" \
    MOTOR_TIMEOUT="30"

EXPOSE 8000

USER backend

CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8000"]
