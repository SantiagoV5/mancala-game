# =============================================================================
# backend/Dockerfile  —  Python wrapper para comunicarse con motor remoto
# =============================================================================
# Esta imagen SOLO contiene el backend Python.
# El motor C++/OpenMP corre en un contenedor separado.
# Comunicación entre ellos: HTTP en la red del clúster.

FROM python:3.11-slim-bookworm

# Usuario no-root
RUN useradd -r -u 1001 -m backend

WORKDIR /app

# Instalar curl para healthchecks y utilidades básicas
RUN apt-get update \
    && apt-get install -y --no-install-recommends curl \
    && rm -rf /var/lib/apt/lists/*

# Instalar dependencias
COPY backend/requirements.txt ./requirements.txt
RUN pip install --no-cache-dir -r requirements.txt

# Copiar código del backend
COPY backend/app/ ./app/

# Cambiar propietario
RUN chown -R backend:backend /app

# Cambiar a usuario no-root
USER backend:backend

# Puerto del backend
EXPOSE 8000

# Comando por defecto: servidor uvicorn
CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8000"]

# =============================================================================
# Labels
# =============================================================================
LABEL org.opencontainers.image.title="Mancala Backend API"
LABEL org.opencontainers.image.description="FastAPI wrapper that communicates with Mancala Motor via HTTP"
LABEL org.opencontainers.image.version="1.0.0"

RUN chown -R backend:backend /app

ENV MOTOR_BIN="/usr/local/bin/mancala_engine" \
    DEFAULT_DEPTH="8" \
    MOTOR_TIMEOUT="30"

EXPOSE 8000

USER backend

CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8000"]
