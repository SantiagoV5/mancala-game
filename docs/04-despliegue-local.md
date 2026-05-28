# 04 — Despliegue local

## Dockerfiles por componente

### `motor/Dockerfile`

<!--
Imagen base, dependencias, comando de build (compilador, flags),
usuario no-root, healthcheck, EXPOSE. Comenten cualquier optimización
de capas y caches.
-->

### `backend/Dockerfile`

<!--
Imagen base de Python, instalación de dependencias, copia de la app,
usuario no-root, comando de arranque (uvicorn/gunicorn), variable
`OMP_NUM_THREADS` cuando aplique.
-->

### `frontend/Dockerfile`

<!-- Build estática y servicio con nginx (multi-stage si aplica). -->

## `deploy/local/docker-compose.yml`

<!--
Peguen aquí su archivo compose comentado. No incluyan credenciales reales.
Mostrar cómo se conectan los servicios por nombre, los puertos expuestos
y la red interna que crea Compose.
-->

```yaml
# Versión simplificada del docker-compose.yml
services:
  motor:
    build: ../../motor
    environment:
      OMP_NUM_THREADS: "4"
  backend:
    build: ../../backend
    ports: ["8000:8000"]
    depends_on: [motor]
  frontend:
    build: ../../frontend
    ports: ["8080:80"]
    depends_on: [backend]
```

## Flujo de contenedores

```mermaid
flowchart LR
    user[Usuario navegador] --> front[frontend:80]
    front -.archivos estaticos.-> user
    user -->|fetch JSON| api[backend:8000]
    api -->|HTTP interna| motor[motor:9000]
```

## Kubernetes local (kind / minikube / k3d)

<!--
Manifiestos YAML que levantan la aplicación en un clúster local:

- Deployment del backend con >= 3 réplicas
- Service ClusterIP interno y NodePort/LoadBalancer para exposición
- Deployment y Service del frontend
- ConfigMap para variables del motor (OMP_NUM_THREADS, profundidad)
- Probes liveness y readiness en /healthz y /readyz

Indiquen rutas relativas (p. ej. `deploy/local/k8s/backend.yaml`).
-->

## Comandos para reproducir el despliegue desde cero

```bash
# Docker Compose
docker compose -f deploy/local/docker-compose.yml up --build

# Kubernetes local con kind
kind create cluster --name mancala
kubectl apply -f deploy/local/k8s/
kubectl get pods,svc -n default
```

<!-- Ajusten los comandos a su entorno real. -->
