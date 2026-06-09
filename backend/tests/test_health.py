"""
backend/tests/test_health.py

Suite de pruebas del backend con pytest + TestClient de FastAPI (httpx).

Casos cubiertos:
  1.  GET /healthz  → siempre 200 con {"status": "ok"}
    2.  GET /readyz   → 503 cuando el motor no responde por red
    3.  GET /readyz   → 200 cuando el motor responde /healthz (mock)
  4.  GET /metrics  → 200 con texto plano en formato Prometheus
  5.  POST /move    → 422 cuando el body está vacío
  6.  POST /move    → 422 cuando board tiene menos de 14 elementos
  7.  POST /move    → 422 cuando board tiene más de 14 elementos
  8.  POST /move    → 422 cuando side está fuera de rango
  9.  POST /move    → 422 cuando depth está fuera de rango
  10. POST /move    → 422 cuando threads está fuera de rango
  11. POST /move    → 422 cuando el tablero tiene valores negativos
  12. POST /move    → 422 cuando el tablero tiene 0 semillas totales
  13. POST /move    → 200 con respuesta válida (motor simulado)
    14. POST /move    → 503 cuando el motor no responde por red
  15. Preflight OPTIONS /move → 200 con headers CORS correctos
"""

import sys
from pathlib import Path
from unittest.mock import MagicMock, patch

import httpx
import pytest
from fastapi.testclient import TestClient

# ---------------------------------------------------------------------------
# Asegurarse de que el módulo app sea importable sin importar desde dónde
# se invoque pytest.
# ---------------------------------------------------------------------------
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from app.main import app, _metrics  # noqa: E402

# ---------------------------------------------------------------------------
# Cliente de pruebas
# ---------------------------------------------------------------------------
client = TestClient(app, raise_server_exceptions=False)

# Tablero inicial estándar de Kalah(6,4).
BOARD_INITIAL = [4, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 4, 4, 0]

# Respuesta JSON simulada que devolvería el motor C++.
# El motor HTTP (http_server.cpp) anida nodes y prunes bajo "stats":
#   response["stats"]["nodes"] = result.nodes_visited;
#   response["stats"]["prunes"] = result.prunes;
MOTOR_JSON_RESPONSE = {
    "move": 2,
    "evaluation": 1.0,
    "elapsed_ms": 42,
    "stats": {
        "nodes": 12345,
        "prunes": 678,
    },
    "threads_used": 1,
}

# ---------------------------------------------------------------------------
# Fixtures de respuesta mock del servicio HTTP del motor.
# ---------------------------------------------------------------------------

@pytest.fixture()
def mock_motor_ok():
    """Simula una respuesta 200 válida del endpoint HTTP del motor."""
    mock_response = MagicMock()
    mock_response.status_code = 200
    mock_response.json.return_value = MOTOR_JSON_RESPONSE
    with patch("app.main.httpx.post", return_value=mock_response) as mock_post:
        yield mock_post


@pytest.fixture()
def mock_ready_ok():
    """Simula que el endpoint /healthz del motor responde 200."""
    mock_response = MagicMock()
    mock_response.status_code = 200
    with patch("app.main.httpx.get", return_value=mock_response) as mock_get:
        yield mock_get


# ===========================================================================
# 1. Liveness probe
# ===========================================================================

def test_healthz_returns_200():
    r = client.get("/healthz")
    assert r.status_code == 200


def test_healthz_body():
    r = client.get("/healthz")
    assert r.json() == {"status": "ok"}


# ===========================================================================
# 2-3. Readiness probe
# ===========================================================================

def test_readyz_503_when_motor_missing():
    req = httpx.Request("GET", "http://motor:9000/healthz")
    with patch("app.main.httpx.get", side_effect=httpx.ConnectError("down", request=req)):
        r = client.get("/readyz")
    assert r.status_code == 503


def test_readyz_200_when_motor_exists(mock_ready_ok):
    r = client.get("/readyz")
    assert r.status_code == 200
    assert r.json()["status"] == "ready"


# ===========================================================================
# 4. Métricas
# ===========================================================================

def test_metrics_returns_200():
    r = client.get("/metrics")
    assert r.status_code == 200


def test_metrics_content_type_plain():
    r = client.get("/metrics")
    assert "text/plain" in r.headers["content-type"]


def test_metrics_contains_expected_keys():
    r = client.get("/metrics")
    text = r.text
    assert "mancala_requests_total" in text
    assert "mancala_nodes_total" in text
    assert "mancala_prunes_total" in text


# ===========================================================================
# 5-12. Validación del esquema en POST /move
# ===========================================================================

def test_move_422_empty_body():
    r = client.post("/move", json={})
    assert r.status_code == 422


def test_move_422_board_too_short():
    r = client.post("/move", json={"board": [4] * 13, "side": 0, "depth": 4, "threads": 1})
    assert r.status_code == 422


def test_move_422_board_too_long():
    r = client.post("/move", json={"board": [4] * 15, "side": 0, "depth": 4, "threads": 1})
    assert r.status_code == 422


def test_move_422_side_out_of_range_negative():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": -1, "depth": 4, "threads": 1})
    assert r.status_code == 422


def test_move_422_side_out_of_range_high():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": 2, "depth": 4, "threads": 1})
    assert r.status_code == 422


def test_move_422_depth_zero():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": 0, "depth": 0, "threads": 1})
    assert r.status_code == 422


def test_move_422_depth_too_high():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": 0, "depth": 21, "threads": 1})
    assert r.status_code == 422


def test_move_422_threads_zero():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 0})
    assert r.status_code == 422


def test_move_422_threads_too_high():
    r = client.post("/move", json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 65})
    assert r.status_code == 422


def test_move_422_negative_board_value():
    bad_board = BOARD_INITIAL[:]
    bad_board[0] = -1
    r = client.post("/move", json={"board": bad_board, "side": 0, "depth": 4, "threads": 1})
    assert r.status_code == 422


def test_move_422_all_zeros_board():
    r = client.post("/move", json={"board": [0] * 14, "side": 0, "depth": 4, "threads": 1})
    assert r.status_code == 422


# ===========================================================================
# 13. Respuesta exitosa con motor simulado
# ===========================================================================

def test_move_200_valid_request(mock_motor_ok):
    r = client.post(
        "/move",
        json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
    )
    assert r.status_code == 200
    body = r.json()
    assert "move" in body
    assert "evaluation" in body
    assert "elapsed_ms" in body
    assert "stats" in body
    assert "nodes" in body["stats"]
    assert "prunes" in body["stats"]
    assert "threads_used" in body


def test_move_response_values(mock_motor_ok):
    r = client.post(
        "/move",
        json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
    )
    body = r.json()
    assert body["move"] == MOTOR_JSON_RESPONSE["move"]
    assert body["stats"]["nodes"] == MOTOR_JSON_RESPONSE["stats"]["nodes"]
    assert body["stats"]["prunes"] == MOTOR_JSON_RESPONSE["stats"]["prunes"]
    assert body["threads_used"] == MOTOR_JSON_RESPONSE["threads_used"]


# ===========================================================================
# 14. Motor no disponible por red
# ===========================================================================

def test_move_503_motor_missing():
    req = httpx.Request("POST", "http://motor:9000/move")
    with patch("app.main.httpx.post", side_effect=httpx.ConnectError("down", request=req)):
        r = client.post(
            "/move",
            json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        )
    assert r.status_code == 503


def test_move_503_motor_timeout():
    req = httpx.Request("POST", "http://motor:9000/move")
    with patch("app.main.httpx.post", side_effect=httpx.ReadTimeout("timeout", request=req)):
        r = client.post(
            "/move",
            json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        )
    assert r.status_code == 503


def test_move_502_motor_bad_json():
    mock_response = MagicMock()
    mock_response.status_code = 200
    mock_response.json.side_effect = ValueError("bad json")
    with patch("app.main.httpx.post", return_value=mock_response):
        r = client.post(
            "/move",
            json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        )
    assert r.status_code == 502


def test_move_502_motor_non_200_response():
    mock_response = MagicMock()
    mock_response.status_code = 500
    with patch("app.main.httpx.post", return_value=mock_response):
        r = client.post(
            "/move",
            json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        )
    assert r.status_code == 502


def test_move_502_motor_incomplete_payload():
    mock_response = MagicMock()
    mock_response.status_code = 200
    mock_response.json.return_value = {"move": 1, "evaluation": 0.0}
    with patch("app.main.httpx.post", return_value=mock_response):
        r = client.post(
            "/move",
            json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        )
    assert r.status_code == 502


# ===========================================================================
# 15. Preflight CORS
# ===========================================================================

def test_cors_preflight_options():
    r = client.options(
        "/move",
        headers={
            "Origin": "http://localhost:8080",
            "Access-Control-Request-Method": "POST",
            "Access-Control-Request-Headers": "Content-Type",
        },
    )
    # FastAPI responde 200 al preflight cuando el origen está permitido.
    assert r.status_code == 200
    assert "access-control-allow-origin" in r.headers


def test_cors_header_present_in_post(mock_motor_ok):
    r = client.post(
        "/move",
        json={"board": BOARD_INITIAL, "side": 0, "depth": 4, "threads": 1},
        headers={"Origin": "http://localhost:8080"},
    )
    assert "access-control-allow-origin" in r.headers