"""Stub del wrapper HTTP que expone el motor al frontend.

El grupo decide entre FastAPI o Flask; este archivo deja el esqueleto
para FastAPI. Endpoints mínimos:

- ``POST /move``      delega al motor por la red del clúster
- ``GET  /healthz``   liveness probe
- ``GET  /readyz``    readiness probe (verifica que el motor responde)
- ``GET  /metrics``   métricas agregadas
"""

# TODO: descomentar y completar cuando se instalen las dependencias.
#
# from fastapi import FastAPI, HTTPException
# from fastapi.middleware.cors import CORSMiddleware
# from pydantic import BaseModel, Field, conlist
#
# app = FastAPI()
#
# # TODO: orígenes explícitos (no usar "*")
# app.add_middleware(
#     CORSMiddleware,
#     allow_origins=[
#         "http://localhost:8080",
#         # "https://mancala.midominio.cloud",
#     ],
#     allow_methods=["GET", "POST", "OPTIONS"],
#     allow_headers=["Content-Type"],
# )
#
# class MoveRequest(BaseModel):
#     board: conlist(int, min_length=14, max_length=14)
#     side: int = Field(ge=0, le=1)
#     depth: int = Field(ge=1, le=20)
#     threads: int = Field(ge=1, le=64)
#
# class MoveStats(BaseModel):
#     nodes: int
#     prunes: int
#
# class MoveResponse(BaseModel):
#     move: int
#     evaluation: int
#     elapsed_ms: int
#     stats: MoveStats
#     threads_used: int
#
# @app.get("/healthz")
# def healthz() -> dict:
#     return {"status": "ok"}
#
# @app.get("/readyz")
# def readyz() -> dict:
#     # TODO: verificar que el motor está accesible por la red interna.
#     raise HTTPException(status_code=503, detail="motor no implementado")
#
# @app.get("/metrics")
# def metrics() -> str:
#     # TODO: reenviar las métricas del motor (Prometheus o texto plano).
#     return "# TODO: métricas del motor\n"
#
# @app.post("/move", response_model=MoveResponse)
# def move(req: MoveRequest) -> MoveResponse:
#     # TODO: invocar al motor por HTTP/gRPC y traducir la respuesta.
#     raise HTTPException(status_code=503, detail="motor no implementado")

raise NotImplementedError("TODO: implementar el wrapper del backend")
