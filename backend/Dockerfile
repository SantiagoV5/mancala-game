# backend/Dockerfile
# Imagen de producción del wrapper HTTP (FastAPI + uvicorn).
#
# Variables de entorno relevantes:
#   MOTOR_URL      URL base del servicio HTTP del motor dentro del clúster.
#                  Por defecto apunta a http://motor:9000.
#   CORS_ORIGINS   Orígenes permitidos separados por coma.
#                  Ejemplo: http://localhost:8080,https://mancala.midominio.cloud
#   DEFAULT_DEPTH  Profundidad de búsqueda por defecto (default: 8).
#   MOTOR_TIMEOUT  Segundos máximos de espera al motor (default: 30).

FROM python:3.11-slim

# ---- Metadatos ----
LABEL maintainer="grupo-mancala"
LABEL description="Backend FastAPI para el motor Mancala Kalah(6,4)"

# ---- Directorio de trabajo ----
WORKDIR /opt/backend

# ---- Dependencias del sistema ----
# curl: usado por los healthchecks de Docker/Kubernetes.
RUN apt-get update \
    && apt-get install -y --no-install-recommends curl \
    && rm -rf /var/lib/apt/lists/*

# ---- Dependencias Python ----
# Se instalan antes de copiar el código para aprovechar la caché de capas.
COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt

# ---- Código de la aplicación ----
COPY app/ ./app/

# ---- Usuario no-root (buena práctica de seguridad) ----
RUN useradd -r -u 1001 -s /sbin/nologin api \
    && chown -R api:api /opt/backend
USER api

# ---- Puerto público del backend ----
EXPOSE 8000

# ---- Variables de entorno con valores por defecto ----
ENV MOTOR_URL=http://motor:9000 \
    DEFAULT_DEPTH=8 \
    MOTOR_TIMEOUT=30 \
    PYTHONUNBUFFERED=1

# ---- Healthcheck interno de Docker ----
HEALTHCHECK --interval=15s --timeout=5s --start-period=10s --retries=3 \
    CMD curl -fsS http://localhost:8000/healthz || exit 1

# ---- Arranque ----
CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8000"]