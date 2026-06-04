"""
Backend — wrapper HTTP que expone el motor Mancala/Kalah(6,4) al frontend.

Estrategia de integración con el motor (separación por contenedor):
    - El backend llama al servicio HTTP del motor por red de clúster.
    - El motor devuelve JSON estructurado.
    - El backend valida y retransmite ese JSON al cliente.

Endpoints:
  POST /move     → delega al motor y retorna la jugada con métricas
  GET  /healthz  → liveness probe (siempre 200 si el proceso vive)
  GET  /readyz   → readiness probe (200 solo si el motor responde)
  GET  /metrics  → métricas agregadas del motor en texto plano
"""

import os
import time
from typing import List

import httpx
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field, field_validator

# ---------------------------------------------------------------------------
# Configuración del motor
# ---------------------------------------------------------------------------

# URL base del servicio del motor dentro de la red del clúster/compose.
MOTOR_URL: str = os.environ.get("MOTOR_URL", "http://motor:9000").rstrip("/")

# Profundidad por defecto si el cliente no la especifica.
DEFAULT_DEPTH: int = int(os.environ.get("DEFAULT_DEPTH", "8"))

# Tiempo máximo (segundos) que se espera al motor antes de abortar.
MOTOR_TIMEOUT: int = int(os.environ.get("MOTOR_TIMEOUT", "30"))

# ---------------------------------------------------------------------------
# Aplicación FastAPI
# ---------------------------------------------------------------------------

app = FastAPI(
    title="Mancala Kalah(6,4) — Backend API",
    description=(
        "Wrapper HTTP que recibe solicitudes de movimiento, las delega al motor "
        "C++/OpenMP y devuelve la jugada óptima junto con métricas de rendimiento."
    ),
    version="1.0.0",
)

# ---------------------------------------------------------------------------
# CORS
# ---------------------------------------------------------------------------
# Los orígenes se leen de la variable de entorno CORS_ORIGINS (separados por
# coma) para no tener que recompilar la imagen al cambiar el dominio de la nube.
# En local se añade siempre http://localhost:8080 (frontend de desarrollo).

_raw_origins: str = os.environ.get("CORS_ORIGINS", "")
ALLOWED_ORIGINS: List[str] = (
    [o.strip() for o in _raw_origins.split(",") if o.strip()]
    if _raw_origins
    else []
)
# Siempre incluir el frontend local para desarrollo.
if "http://localhost:8080" not in ALLOWED_ORIGINS:
    ALLOWED_ORIGINS.append("http://localhost:8080")

app.add_middleware(
    CORSMiddleware,
    allow_origins=ALLOWED_ORIGINS,
    allow_methods=["GET", "POST", "OPTIONS"],
    allow_headers=["Content-Type"],
)

# ---------------------------------------------------------------------------
# Modelos Pydantic
# ---------------------------------------------------------------------------

class MoveRequest(BaseModel):
    """Cuerpo de la petición POST /move."""

    board: List[int] = Field(
        ...,
        min_length=14,
        max_length=14,
        description=(
            "Estado del tablero: 14 enteros en orden canónico. "
            "Hoyos 0-5 = Jugador 1, índice 6 = kalaha J1, "
            "hoyos 7-12 = Jugador 2, índice 13 = kalaha J2."
        ),
        examples=[[4, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 4, 4, 0]],
    )
    side: int = Field(
        ...,
        ge=0,
        le=1,
        description="Jugador que mueve: 0 = Jugador 1, 1 = Jugador 2.",
    )
    depth: int = Field(
        default=DEFAULT_DEPTH,
        ge=1,
        le=20,
        description="Profundidad de búsqueda del árbol Minimax.",
    )
    threads: int = Field(
        default=1,
        ge=1,
        le=64,
        description="Número de hilos OpenMP para la búsqueda paralela.",
    )

    @field_validator("board")
    @classmethod
    def board_values_non_negative(cls, v: List[int]) -> List[int]:
        if any(x < 0 for x in v):
            raise ValueError("Todos los valores del tablero deben ser >= 0.")
        return v

    @field_validator("board")
    @classmethod
    def board_total_seeds(cls, v: List[int]) -> List[int]:
        total = sum(v)
        if total == 0:
            raise ValueError("El tablero no puede tener 0 semillas en total.")
        return v


class MoveStats(BaseModel):
    """Estadísticas internas del motor para una búsqueda."""

    nodes: int = Field(..., description="Nodos del árbol de juego explorados.")
    prunes: int = Field(..., description="Podas Alfa-Beta efectuadas.")


class MoveResponse(BaseModel):
    """Respuesta del endpoint POST /move."""

    move: int = Field(..., description="Índice del hoyo correspondiente a la jugada óptima.")
    evaluation: float = Field(..., description="Puntuación heurística de la posición resultante.")
    elapsed_ms: int = Field(..., description="Tiempo total de búsqueda en milisegundos.")
    stats: MoveStats
    threads_used: int = Field(..., description="Hilos OpenMP realmente utilizados.")


# ---------------------------------------------------------------------------
# Métricas en memoria (agregado simple)
# ---------------------------------------------------------------------------

class _AggregatedMetrics:
    """Contador en memoria de las métricas del motor a lo largo del ciclo de vida."""

    def __init__(self) -> None:
        self.total_requests: int = 0
        self.total_nodes: int = 0
        self.total_prunes: int = 0
        self.total_elapsed_ms: int = 0
        self.failed_requests: int = 0

    def record(self, nodes: int, prunes: int, elapsed_ms: int) -> None:
        self.total_requests += 1
        self.total_nodes += nodes
        self.total_prunes += prunes
        self.total_elapsed_ms += elapsed_ms

    def record_failure(self) -> None:
        self.total_requests += 1
        self.failed_requests += 1

    def as_prometheus_text(self) -> str:
        lines = [
            "# HELP mancala_requests_total Total de peticiones /move recibidas.",
            "# TYPE mancala_requests_total counter",
            f"mancala_requests_total {self.total_requests}",
            "# HELP mancala_failed_requests_total Peticiones que fallaron.",
            "# TYPE mancala_failed_requests_total counter",
            f"mancala_failed_requests_total {self.failed_requests}",
            "# HELP mancala_nodes_total Nodos explorados acumulados.",
            "# TYPE mancala_nodes_total counter",
            f"mancala_nodes_total {self.total_nodes}",
            "# HELP mancala_prunes_total Podas Alfa-Beta acumuladas.",
            "# TYPE mancala_prunes_total counter",
            f"mancala_prunes_total {self.total_prunes}",
            "# HELP mancala_elapsed_ms_total Tiempo de búsqueda acumulado (ms).",
            "# TYPE mancala_elapsed_ms_total counter",
            f"mancala_elapsed_ms_total {self.total_elapsed_ms}",
        ]
        return "\n".join(lines) + "\n"


_metrics = _AggregatedMetrics()

# ---------------------------------------------------------------------------
# Función auxiliar: invocar el motor
# ---------------------------------------------------------------------------

def _invoke_motor(req: MoveRequest) -> dict:
    """
        Llama al endpoint HTTP del motor y retorna el JSON parseado.

        El motor debe exponer:
            POST {MOTOR_URL}/move

        con payload JSON:
            {
                "board": [14 enteros],
                "side": 0|1,
                "depth": N,
                "threads": N
            }

        y respuesta JSON de la forma:
        {
          "move": 3,
          "evaluation": 7.0,
          "elapsed_ms": 124,
          "nodes": 1845210,
          "prunes": 312088,
          "threads_used": 4
        }
    """
    url = f"{MOTOR_URL}/move"
    payload = req.model_dump()

    try:
        response = httpx.post(url, json=payload, timeout=MOTOR_TIMEOUT)
    except httpx.TimeoutException:
        _metrics.record_failure()
        raise HTTPException(
            status_code=503,
            detail=f"El motor no respondió en {MOTOR_TIMEOUT} segundos.",
        )
    except httpx.HTTPError as exc:
        _metrics.record_failure()
        raise HTTPException(
            status_code=503,
            detail=f"No fue posible conectar con el motor en '{url}': {exc}",
        )

    if response.status_code != 200:
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"El motor respondió con HTTP {response.status_code}.",
        )

    try:
        data = response.json()
    except ValueError as exc:
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"La respuesta del motor no es JSON válido: {exc}.",
        )

    required_keys = {"move", "evaluation", "elapsed_ms", "nodes", "prunes", "threads_used"}
    missing = sorted(required_keys - set(data.keys()))
    if missing:
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"Respuesta incompleta del motor. Faltan campos: {', '.join(missing)}.",
        )

    return data


# ---------------------------------------------------------------------------
# Endpoints
# ---------------------------------------------------------------------------

@app.post("/move", response_model=MoveResponse, summary="Calcular la jugada óptima")
def move(req: MoveRequest) -> MoveResponse:
    """
    Recibe el estado actual del tablero y devuelve la jugada óptima calculada
    por el motor C++/OpenMP junto con métricas de rendimiento.

    - **board**: array de 14 enteros (12 hoyos + 2 kalahas).
    - **side**: 0 para Jugador 1, 1 para Jugador 2.
    - **depth**: profundidad de búsqueda (1–20).
    - **threads**: hilos OpenMP (1–64).
    """
    t_start = time.monotonic()
    data = _invoke_motor(req)
    t_end = time.monotonic()

    # El elapsed_ms reportado viene del propio motor (más preciso), pero si
    # por alguna razón el motor no lo incluye, usamos el tiempo de pared.
    elapsed_ms: int = data.get("elapsed_ms", int((t_end - t_start) * 1000))
    nodes: int = data.get("nodes", 0)
    prunes: int = data.get("prunes", 0)

    _metrics.record(nodes, prunes, elapsed_ms)

    return MoveResponse(
        move=data["move"],
        evaluation=float(data.get("evaluation", 0.0)),
        elapsed_ms=elapsed_ms,
        stats=MoveStats(nodes=nodes, prunes=prunes),
        threads_used=data.get("threads_used", req.threads),
    )


@app.get("/healthz", summary="Liveness probe")
def healthz() -> dict:
    """
    Liveness probe para Kubernetes.
    Responde 200 mientras el proceso esté vivo, independientemente del
    estado del motor.
    """
    return {"status": "ok"}


@app.get("/readyz", summary="Readiness probe")
def readyz() -> dict:
    """
    Readiness probe para Kubernetes.
    Responde 200 solo si el servicio HTTP del motor responde correctamente.
    Retorna 503 si el motor no está disponible por red.
    """
    url = f"{MOTOR_URL}/healthz"

    try:
        response = httpx.get(url, timeout=min(MOTOR_TIMEOUT, 5))
    except httpx.HTTPError as exc:
        raise HTTPException(
            status_code=503,
            detail=f"Motor no disponible en '{url}': {exc}",
        )

    if response.status_code != 200:
        raise HTTPException(
            status_code=503,
            detail=f"Motor no listo: '{url}' respondió HTTP {response.status_code}.",
        )
    return {"status": "ready", "motor_url": MOTOR_URL}


@app.get("/metrics", summary="Métricas agregadas del motor")
def metrics() -> str:
    """
    Métricas agregadas en formato compatible con Prometheus (texto plano).
    Incluye: total de peticiones, nodos explorados, podas y tiempo acumulado.
    """
    from fastapi.responses import PlainTextResponse
    return PlainTextResponse(_metrics.as_prometheus_text(), media_type="text/plain")