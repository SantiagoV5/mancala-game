"""
Backend — wrapper HTTP que expone el motor Mancala/Kalah(6,4) al frontend.

Arquitectura de integración (SEPARACIÓN A NIVEL DE CONTENEDOR):
    - El motor C++/OpenMP corre en un CONTENEDOR SEPARADO como servidor HTTP.
    - El backend invoca el motor a través de HTTP (peticiones POST a :9001/move).
    - El backend valida y retransmite la respuesta JSON al cliente.
    - La comunicación es POR RED DEL CLÚSTER, no por subprocess.

Endpoints:
  POST /move     → invoca el motor HTTP y retorna la jugada con métricas
  GET  /healthz  → liveness probe  (siempre 200 si el proceso vive)
  GET  /readyz   → readiness probe (200 solo si el motor HTTP es accesible)
  GET  /metrics  → métricas agregadas en texto plano (formato Prometheus)
"""

import httpx
import json
import os
import time
from typing import List

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field, field_validator

# ---------------------------------------------------------------------------
# Configuración del motor remoto
# ---------------------------------------------------------------------------

# URL del servidor HTTP del motor (en Kubernetes: http://motor-svc:9001)
MOTOR_URL: str = os.environ.get("MOTOR_URL", "http://localhost:9001")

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
        "Wrapper HTTP que recibe solicitudes de movimiento, las delega al motor HTTP "
        "(C++/OpenMP en contenedor separado) y devuelve la jugada óptima "
        "junto con métricas de rendimiento."
    ),
    version="1.0.0",
)

# ---------------------------------------------------------------------------
# CORS
# ---------------------------------------------------------------------------

_raw_origins: str = os.environ.get("CORS_ORIGINS", "")
ALLOWED_ORIGINS: List[str] = (
    [o.strip() for o in _raw_origins.split(",") if o.strip()]
    if _raw_origins
    else []
)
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
        if sum(v) == 0:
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
# Función auxiliar: invocar el motor remoto por HTTP
# ---------------------------------------------------------------------------

def _invoke_motor(req: MoveRequest) -> dict:
    """
    Invoca el servidor HTTP del motor (contenedor separado) y retorna el JSON.

    Endpoint remoto:
        POST http://motor-svc:9001/move
        Content-Type: application/json

    Cuerpo esperado:
        {
            "board": [4,4,4,4,4,4,0,4,4,4,4,4,4,0],
            "side": 0,
            "depth": 8,
            "threads": 4
        }

    Respuesta exitosa (200 OK):
        {
            "move": 3,
            "evaluation": 7.0,
            "elapsed_ms": 124,
            "stats": {"nodes": 1845210, "prunes": 312088},
            "threads_used": 4
        }

    Respuesta de error (400/422/500):
        {"error": "mensaje descriptivo"}
    """
    payload = {
        "board": req.board,
        "side": req.side,
        "depth": req.depth,
        "threads": req.threads,
    }

    try:
        with httpx.Client(timeout=MOTOR_TIMEOUT) as client:
            response = client.post(
                f"{MOTOR_URL}/move",
                json=payload,
                headers={"Content-Type": "application/json"},
            )
    except httpx.TimeoutException:
        _metrics.record_failure()
        raise HTTPException(
            status_code=503,
            detail=f"El motor remoto no respondió en {MOTOR_TIMEOUT} segundos. "
                   f"URL: {MOTOR_URL}",
        )
    except httpx.ConnectError as exc:
        _metrics.record_failure()
        raise HTTPException(
            status_code=503,
            detail=f"No se puede conectar al motor remoto en {MOTOR_URL}: {exc}",
        )
    except Exception as exc:
        _metrics.record_failure()
        raise HTTPException(
            status_code=503,
            detail=f"Error comunicando con el motor: {exc}",
        )

    if response.status_code not in (200, 400, 422, 500):
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"Motor remoto respondió con status {response.status_code}. "
                   f"Cuerpo: {response.text[:300]}",
        )

    if response.status_code != 200:
        _metrics.record_failure()
        try:
            error_data = response.json()
            if "error" in error_data:
                detail = error_data["error"]
            else:
                detail = f"Motor retornó {response.status_code}"
        except:
            detail = f"Motor retornó {response.status_code}: {response.text[:200]}"

        raise HTTPException(
            status_code=response.status_code,
            detail=detail,
        )

    try:
        data = response.json()
    except ValueError as exc:
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"Respuesta del motor no es JSON válido: {exc}. "
                   f"Recibido: {response.text[:200]}",
        )

    required_keys = {"move", "evaluation", "elapsed_ms", "stats", "threads_used"}
    missing = sorted(required_keys - set(data.keys()))
    if missing:
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail=f"Respuesta incompleta del motor. Faltan campos: {', '.join(missing)}.",
        )

    if "nodes" not in data.get("stats", {}) or "prunes" not in data.get("stats", {}):
        _metrics.record_failure()
        raise HTTPException(
            status_code=502,
            detail="Estadísticas incompletas en la respuesta del motor.",
        )

    return data


# ---------------------------------------------------------------------------
# Endpoints
# ---------------------------------------------------------------------------

@app.post("/move", response_model=MoveResponse, summary="Calcular la jugada óptima")
def move(req: MoveRequest) -> MoveResponse:
    """
    Recibe el estado actual del tablero y devuelve la jugada óptima calculada
    por el motor C++/OpenMP (en contenedor separado) junto con métricas de rendimiento.

    - **board**: array de 14 enteros (12 hoyos + 2 kalahas).
    - **side**: 0 para Jugador 1, 1 para Jugador 2.
    - **depth**: profundidad de búsqueda (1–20).
    - **threads**: hilos OpenMP (1–64).
    """
    data = _invoke_motor(req)

    elapsed_ms: int = data["elapsed_ms"]
    nodes: int      = data["stats"]["nodes"]
    prunes: int     = data["stats"]["prunes"]

    _metrics.record(nodes, prunes, elapsed_ms)

    return MoveResponse(
        move=data["move"],
        evaluation=float(data["evaluation"]),
        elapsed_ms=elapsed_ms,
        stats=MoveStats(nodes=nodes, prunes=prunes),
        threads_used=data["threads_used"],
    )


@app.get("/healthz", summary="Liveness probe")
def healthz() -> dict:
    """
    Liveness probe para Kubernetes.
    Responde 200 mientras el proceso del backend esté vivo.
    """
    return {"status": "ok"}


@app.get("/readyz", summary="Readiness probe")
def readyz() -> dict:
    """
    Readiness probe para Kubernetes.
    Verifica que el motor remoto es accesible en la red.
    Retorna 503 si el motor no está disponible.
    """
    try:
        with httpx.Client(timeout=5) as client:
            response = client.get(f"{MOTOR_URL}/healthz")
            if response.status_code != 200:
                raise HTTPException(
                    status_code=503,
                    detail=f"Motor remoto respondió con {response.status_code}.",
                )
    except httpx.ConnectError:
        raise HTTPException(
            status_code=503,
            detail=f"No se puede conectar al motor remoto en {MOTOR_URL}.",
        )
    except httpx.TimeoutException:
        raise HTTPException(
            status_code=503,
            detail=f"Motor remoto no responde a /healthz (timeout).",
        )
    except Exception as exc:
        raise HTTPException(
            status_code=503,
            detail=f"Error comunicando con el motor: {exc}",
        )

    return {"status": "ready", "motor_url": MOTOR_URL}


@app.get("/metrics", summary="Métricas agregadas del motor")
def metrics():
    """
    Métricas agregadas en formato compatible con Prometheus (texto plano).
    Incluye: total de peticiones, nodos explorados, podas y tiempo acumulado.
    """
    from fastapi.responses import PlainTextResponse
    return PlainTextResponse(_metrics.as_prometheus_text(), media_type="text/plain")
