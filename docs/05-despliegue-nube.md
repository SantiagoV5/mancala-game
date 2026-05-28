# 05 — Despliegue en la nube

## Proveedor escogido

<!--
Indiquen el proveedor de Kubernetes gestionado (AWS EKS, Azure AKS, GCP GKE,
DigitalOcean DOKS, etc.) y por qué lo eligieron. La elección es libre, pero
toda la configuración del clúster debe quedar declarada en archivos YAML
versionados; no se acepta configurar el despliegue exclusivamente desde la
consola web.
-->

## Manifiestos versionados

Todos los manifiestos viven en `deploy/cloud/`. Listen aquí los archivos
del directorio y describan brevemente cada uno.

```text
deploy/cloud/
├── backend-deployment.yaml
├── backend-service.yaml
├── frontend-deployment.yaml
├── frontend-service.yaml
├── ingress.yaml
└── configmap.yaml
```

<!-- Ajusten la lista a su despliegue real. Si usan Helm o Kustomize, indiquen también la fuente de verdad. -->

## Construcción y publicación de imágenes

```bash
# Etiqueta inmutable, no usar 'latest' en producción
TAG=v1.0.0
REGISTRY=ghcr.io/<organizacion>/mancala

docker build -t $REGISTRY/motor:$TAG ./motor
docker build -t $REGISTRY/backend:$TAG ./backend
docker build -t $REGISTRY/frontend:$TAG ./frontend

docker push $REGISTRY/motor:$TAG
docker push $REGISTRY/backend:$TAG
docker push $REGISTRY/frontend:$TAG
```

<!-- Sustituyan registry y tags por los reales. Adjunten captura del registro. -->

## Despliegue en el clúster

```bash
kubectl apply -f deploy/cloud/
kubectl rollout status deployment/backend
kubectl get pods,svc,deploy
```

Adjunten la evidencia de la salida de `kubectl get pods,svc,deploy` con al
menos tres réplicas del backend en estado `Running`.

## Recursos declarados (`requests` y `limits`)

| Componente | `requests.cpu` | `requests.memory` | `limits.cpu` | `limits.memory` |
| ---------- | -------------- | ----------------- | ------------ | --------------- |
| motor      |                |                   |              |                 |
| backend    |                |                   |              |                 |
| frontend   |                |                   |              |                 |

<!--
Justifiquen los valores escogidos. Esta tabla es indispensable para que el
análisis comparativo del archivo 07 sea honesto: sin requests/limits
declarados los números de la nube dependen de circunstancias ajenas al
proyecto.
-->

## Diagrama del despliegue en la nube

```mermaid
flowchart TB
    user[Usuario] --> ingress[Ingress / LoadBalancer]
    ingress --> front[frontend Service]
    ingress --> api[backend Service]
    api --> motor[motor Service]
    subgraph cluster[Cluster Kubernetes gestionado]
      front
      api
      motor
    end
```

<!-- Reemplacen por un diagrama que refleje su despliegue real (réplicas, namespaces, secrets). -->
