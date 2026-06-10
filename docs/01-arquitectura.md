# 01 — Arquitectura

## Visión general del sistema

El sistema implementa un motor de Mancala/Kalah(6,4) con separación modular por
contenedor. La arquitectura tiene tres componentes principales: frontend web,
backend HTTP (FastAPI) y motor de búsqueda (C++/OpenMP).

La comunicación entre backend y motor se realiza por red de clúster mediante
HTTP interno (`MOTOR_URL`), sin acoplar el motor al backend en el mismo proceso.
Esta decisión permite escalar backend y motor de forma independiente y respeta
la restricción de separación de componentes del proyecto.

## Diagrama de orquestación

```mermaid
flowchart LR
    user[Usuario] --> front[Frontend nginx]
        user -->|fetch JSON + CORS| api[Backend FastAPI]
        api -->|POST /move, GET /healthz| motor[Motor C++/OpenMP]
```

## Componentes

### Motor (C++ / OpenMP)

Componente de cómputo intensivo. Calcula la jugada óptima con Minimax + poda
Alfa-Beta y expone endpoints HTTP internos consumidos por el backend.

### Backend (Python + FastAPI o Flask)

Wrapper HTTP público del sistema. Responsabilidades principales:

- Validar request/response con `pydantic`.
- Exponer el contrato API del proyecto (`/move`, `/healthz`, `/readyz`, `/metrics`).
- Delegar el cálculo al motor por red de clúster (`MOTOR_URL`).
- Aplicar política CORS explícita para frontend local y nube.
- Normalizar códigos de error HTTP (`422`, `502`, `503`).
- Agregar métricas en memoria en formato Prometheus.

### Frontend (HTML/JS o React)

Cliente web servido por `nginx`. Consume el backend por HTTP con payload JSON,
sin acceso directo al servicio interno del motor.

### Base de datos (opcional)

No aplica en esta versión del proyecto.

## Contrato del API REST

| Endpoint    | Método | Entrada                           | Salida |
| ----------- | ------ | --------------------------------- | ------ |
| `/move`     | POST   | `{ board, side, depth, threads }` | `{ move, evaluation, elapsed_ms, stats: { nodes, prunes }, threads_used }` |
| `/healthz`  | GET    | —                                 | `{ "status": "ok" }` |
| `/readyz`   | GET    | —                                 | `{ "status": "ready", "motor_url": "..." }` cuando el motor responde `200` en su `/healthz` |
| `/metrics`  | GET    | —                                 | Texto plano Prometheus con contadores agregados |

### Payload de entrada (`POST /move`)

```json
{
    "board": [4,4,4,4,4,4,0,4,4,4,4,4,4,0],
    "side": 0,
    "depth": 8,
    "threads": 4
}
```

Restricciones de validación:

- `board`: exactamente 14 enteros, sin negativos, suma total mayor a 0.
- `side`: `0` o `1`.
- `depth`: rango `1..20`.
- `threads`: rango `1..64`.

### Códigos HTTP relevantes

- `200`: solicitud exitosa.
- `422`: error de validación del schema JSON de entrada.
- `502`: el motor respondió con payload inválido o con error HTTP.
- `503`: backend sin conectividad con el motor o timeout.

## Política de CORS

La política CORS se declara con `CORSMiddleware` en el backend:

- Orígenes permitidos explícitos por variable `CORS_ORIGINS` (separados por coma).
- Se incluye siempre `http://localhost:8080` para desarrollo local.
- En nube debe incluirse el dominio público del frontend (por ejemplo
    `https://mancala.midominio.cloud`).
- No se utiliza `*` en producción.
- Métodos permitidos: `GET`, `POST`, `OPTIONS`.
- Headers permitidos: `Content-Type`.
- Se soporta preflight `OPTIONS` para `POST` JSON.

Esta configuración cumple el requisito de Same-Origin Policy del navegador y
evita abrir el API a orígenes no autorizados.
## Componentes y sus responsabilidades

| Componente | Tecnología | Puerto | Responsabilidad |
|------------|------------|--------|-----------------|
| Frontend | HTML/CSS/JS | 80 (producción) | Interfaz de usuario, dibujo del tablero, manejo de clics |
| Backend | Python/FastAPI | 8000 | API REST, comunicación con motor, lógica de juego |
| Motor | C++/OpenMP | 9001 | Algoritmo Minimax con poda Alfa-Beta, evaluación de movimientos |

## Flujo de datos

1. Usuario hace clic en una casilla del tablero
2. Frontend envía POST a `/api/move` en el backend
3. Backend consulta al motor en `POST /move` (puerto 9001)
4. Motor ejecuta Minimax y retorna la mejor jugada
5. Backend actualiza el estado del juego y responde al frontend
6. Frontend redibuja el tablero con el nuevo estado