"""Pruebas del backend.

Casos mínimos que la suite debe cubrir:

- ``GET /healthz`` responde 200 con ``{"status": "ok"}``.
- ``GET /readyz`` responde 200 cuando el motor está accesible y 503 cuando
  no responde.
- ``POST /move`` con un cuerpo válido responde 200 y devuelve un movimiento.
- ``POST /move`` con un cuerpo inválido responde 422 (schema) o 400 (lógica).
- Una petición OPTIONS desde el origen del frontend recibe los headers CORS
  esperados (preflight).

El grupo agrega las pruebas reales cuando defina la app.
"""

# TODO: importar la app y usar TestClient / FlaskClient cuando esté
# implementada en app/main.py.
#
# from fastapi.testclient import TestClient
# from app.main import app
#
# client = TestClient(app)
#
# def test_healthz_ok():
#     r = client.get("/healthz")
#     assert r.status_code == 200
#     assert r.json() == {"status": "ok"}


def test_placeholder():
    # TODO: reemplazar por pruebas reales del backend.
    assert True, "TODO: implementar pruebas del backend"
