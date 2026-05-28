# 01 — Arquitectura

## Visión general del sistema

<!--
Describan la arquitectura del sistema en una o dos páginas: qué problema resuelve,
qué componentes lo conforman y cómo se comunican entre ellos. Cada componente
debe estar en su propio contenedor; no se acepta acoplar el motor al backend
en el mismo proceso (`pybind11`, `ctypes`).
-->

## Diagrama de orquestación

```mermaid
flowchart LR
    user[Usuario] --> front[Frontend nginx]
    user -->|fetch JSON + CORS| api[Backend FastAPI/Flask]
    api -->|HTTP/gRPC| motor[Motor C++/OpenMP]
    api --> db[(Base de Datos opcional)]
```

<!--
Reemplacen el diagrama por uno propio que refleje el sistema real, incluyendo
réplicas, Services de Kubernetes y, si aplica, la base de datos.
-->

## Componentes

### Motor (C++ / OpenMP)

<!-- Responsabilidades, endpoint interno, dependencias, cómo se construye y prueba. -->

### Backend (Python + FastAPI o Flask)

<!-- Endpoints públicos, validación con pydantic/marshmallow, política de CORS. -->

### Frontend (HTML/JS o React)

<!-- Servidor web, cómo consume la API pública, dónde se sirve. -->

### Base de datos (opcional)

<!-- Si se incluye, motor de base de datos, esquema, inicialización, volumen. -->

## Contrato del API REST

| Endpoint    | Método | Entrada                                  | Salida                                       |
| ----------- | ------ | ---------------------------------------- | -------------------------------------------- |
| `/move`     | POST   | `{ board, side, depth, threads }`        | `{ move, evaluation, elapsed_ms, stats }`    |
| `/healthz`  | GET    | —                                        | `200` si el proceso está vivo                |
| `/readyz`   | GET    | —                                        | `200` si el motor responde                   |
| `/metrics`  | GET    | —                                        | métricas agregadas del motor                 |

<!-- Documenten cualquier endpoint adicional y los códigos de estado HTTP que devuelve cada uno. -->

## Política de CORS

<!--
Especifiquen los orígenes permitidos en local y en la nube, los métodos
habilitados (GET, POST, OPTIONS), el manejo del preflight y por qué eligieron
esos orígenes. No se acepta el comodín "*".
-->
