# 04 — Despliegue local

## Dockerfiles por componente

### `motor/Dockerfile`

El motor se construye con una imagen multi-etapa. La etapa de build usa `gcc:13-bookworm`, instala `cmake` y compila `mancala_engine` y `mancala_bench`. La etapa final corre sobre `debian:bookworm-slim`, instala sólo `libgomp1`, copia los binarios compilados y ejecuta el proceso como el usuario no-root `motor`.

Este Dockerfile está pensado para pruebas aisladas del motor, benchmarks y smoke tests. En producción el motor no se expone como servicio HTTP independiente: el backend lo invoca como subproceso local.

### `backend/Dockerfile`

El backend también usa multi-etapa. Primero compila el motor dentro de la misma imagen con `gcc:13-bookworm`, `cmake` y flags estáticos para `libstdc++` y `libgcc`, de modo que la imagen final no dependa de una versión concreta de `GLIBCXX`. Luego pasa a `python:3.11-slim-bookworm`, instala `libgomp1`, copia la API FastAPI y arranca `uvicorn` en el puerto 8000.

La imagen define `MOTOR_BIN`, `DEFAULT_DEPTH` y `MOTOR_TIMEOUT` como variables de entorno, crea el usuario no-root `backend` y deja el motor empaquetado en `/usr/local/bin/mancala_engine`.

### `frontend/Dockerfile`

El frontend es estático, así que no necesita una etapa de build con Node. La imagen usa `nginx:alpine` y copia directamente `index.html`, `styles.css` y `app.js` al directorio servido por Nginx. Es una solución mínima, adecuada para una SPA simple que sólo consume la API del backend.

## `deploy/local/docker-compose.yml`

El despliegue local real sólo necesita dos servicios: `backend` y `frontend`. El backend se construye desde la raíz del repositorio para que su Dockerfile multi-etapa pueda acceder tanto a `motor/` como a `backend/`; el frontend se construye desde `frontend/`.

```yaml
services:
  backend:
    build:
      context: ../..
      dockerfile: backend/Dockerfile
    ports:
      - "8000:8000"
    environment:
      MOTOR_BIN: "/usr/local/bin/mancala_engine"
      DEFAULT_DEPTH: "8"
      MOTOR_TIMEOUT: "30"
      CORS_ORIGINS: "http://localhost:8080"
    healthcheck:
      test:
        - CMD
        - python
        - -c
        - import urllib.request; urllib.request.urlopen('http://localhost:8000/healthz')
      interval: 10s
      timeout: 5s
      retries: 3
      start_period: 15s

  frontend:
    build:
      context: ../../frontend
    ports:
      - "8080:80"
    depends_on:
      backend:
        condition: service_healthy
```

El contenedor de frontend depende de que el backend esté sano, así que no se expone una interfaz rota mientras el motor todavía está arrancando.

## Flujo de contenedores

```mermaid
flowchart LR
    user[Usuario navegador] --> front[frontend:80]
    front -.archivos estáticos.-> user
    user -->|fetch JSON| api[backend:8000]
    api -->|subproceso local| motor[mancala_engine]
```

El flujo real no incluye un servicio `motor` separado en Docker Compose: el binario se ejecuta dentro del contenedor del backend. Eso reduce la complejidad de red y evita un salto HTTP adicional entre backend y motor.

## Kubernetes local (kind / minikube / k3d)

La carpeta `deploy/local/k8s/` actualmente versiona el manifiesto base del backend en `backend.yaml`. Ese archivo declara un `ConfigMap`, un `Deployment` con 3 réplicas, `readinessProbe` y `livenessProbe` sobre `/readyz` y `/healthz`, además de `requests` y `limits` de CPU y memoria.

En el estado actual del repositorio, el frontend sigue cubierto por Docker Compose y no existe todavía un manifiesto separado para él dentro de `deploy/local/k8s/`. Si se migra toda la pila a Kubernetes local, el siguiente paso natural sería añadir el `Deployment` y `Service` del frontend y, si hace falta, un `Ingress`.

## Comandos para reproducir el despliegue desde cero

```bash
# Docker Compose
docker compose -f deploy/local/docker-compose.yml up --build

# Kubernetes local con kind
kind create cluster --name mancala
kubectl apply -f deploy/local/k8s/
kubectl get pods,svc -n default
```

Estos comandos reproducen el despliegue de desarrollo sin depender de credenciales ni de recursos externos.
