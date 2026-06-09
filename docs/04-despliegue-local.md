Despliegue Local (Contenedores y Orquestación)
Este documento detalla la configuración utilizada para contenerizar la aplicación Mancala y desplegarla en un entorno de desarrollo local utilizando Docker Compose y un clúster local de Kubernetes mediante Kind (Kubernetes in Docker).
---
1. Diagrama de Arquitectura y Flujo de Contenedores
El siguiente diagrama ilustra cómo interactúan los componentes dentro del clúster local. El usuario accede al Frontend a través de un puerto expuesto (`NodePort` o `Port-Forward`), el cual se comunica internamente con el Backend (`ClusterIP`), que a su vez delega el cómputo pesado al Motor C++ compilado dentro del mismo contenedor.
```mermaid
graph TD
    Usuario((Usuario / Navegador))
    
    subgraph "Kubernetes (Kind Cluster)"
        subgraph "Frontend Pods"
            UI[Frontend Nginx]
        end
        
        subgraph "Backend Pods"
            API[Backend Python FastAPI]
            Motor[Motor C++ OpenMP]
            API -- "Llama ejecutable / FFI" --> Motor
        end
        
        SvcFront[Service: frontend-svc <br> NodePort: 8080]
        SvcBack[Service: backend <br> ClusterIP: 8000]
        
        UI -- "Peticiones HTTP" --> SvcBack
        SvcBack --> API
    end
    
    Usuario -- "http://localhost:8080" --> SvcFront
    SvcFront --> UI

```
---
2. Dockerfiles de los Componentes
2.1 Backend (Motor C++ + API Python)
Dado que el backend depende de un motor escrito en C++ con OpenMP, se utiliza un modelo multi-stage build para compilar primero el binario y luego inyectarlo en una imagen ligera de Python. Nota importante: Este Dockerfile se ejecuta desde el contexto raíz (`.`) para tener acceso a ambas carpetas.
```dockerfile
# ---------------------------------------
# Stage 1: Compilación del motor C++
# ---------------------------------------
FROM gcc:13-bookworm AS engine-builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

# Se copia el código del motor desde el contexto raíz
COPY motor/CMakeLists.txt ./CMakeLists.txt
COPY motor/src/ ./src/
COPY motor/bench/ ./bench/
COPY motor/tests/ ./tests/

# Compilación con dependencias estáticas
RUN cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" \
    && cmake --build build -j$(nproc)

# ---------------------------------------
# Stage 2: Construcción de la API Python
# ---------------------------------------
FROM python:3.11-slim-bookworm

RUN apt-get update \
    && apt-get install -y --no-install-recommends libgomp1 \
    && rm -rf /var/lib/apt/lists/*

RUN useradd -r -u 1001 -m backend

# Copiar el binario del motor desde el stage anterior
COPY --from=engine-builder /build/build/mancala_engine /usr/local/bin/mancala_engine
RUN chmod +x /usr/local/bin/mancala_engine

WORKDIR /app

# Copiar e instalar dependencias de Python
COPY backend/requirements.txt ./requirements.txt
RUN pip install --no-cache-dir -r requirements.txt

# Copiar el código de la API
COPY backend/app/ ./app/

RUN chown -R backend:backend /app
USER backend

CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8000"]

```
2.2 Frontend
El frontend se construye utilizando Node.js y se sirve mediante un servidor Nginx ligero y estático.
```dockerfile
# Stage 1: Build de la aplicación (React/Vue/Vanilla)
FROM node:18-alpine AS builder
WORKDIR /app
COPY frontend/package*.json ./
RUN npm install
COPY frontend/ .
RUN npm run build

# Stage 2: Servidor Nginx
FROM nginx:alpine
COPY --from=builder /app/dist /usr/share/nginx/html
EXPOSE 80
CMD ["nginx", "-g", "daemon off;"]

```
---
3. Docker Compose (Entorno de Desarrollo)
Este archivo `docker-compose.yml` se diseñó para levantar el entorno completo con un solo comando, facilitando el desarrollo local antes de pasar a Kubernetes.
```yaml
version: '3.8'

services:
  # Servicio de la interfaz de usuario
  frontend:
    build:
      context: ./frontend
      dockerfile: Dockerfile
    ports:
      - "8080:80" # Expone el puerto 80 del contenedor al 8080 del host
    depends_on:
      - motor-backend # Garantiza que el backend inicie primero

  # Servicio de lógica de negocio y cálculo
  motor-backend:
    build:
      context: . # ¡Importante! El contexto es la raíz del proyecto para ver C++ y Python
      dockerfile: backend/Dockerfile
    ports:
      - "8000:8000"
    environment:
      - OMP_NUM_THREADS=4 # Configuración de hilos para el motor C++ (OpenMP)
      - CORS_ORIGINS=http://localhost:8080 # Permitir peticiones desde el frontend

```
---
4. Manifiestos YAML para Kubernetes Local (Kind)
Para orquestar la aplicación localmente simulando un entorno de producción, se tradujo el Docker Compose en recursos nativos de Kubernetes.
4.1 Backend Deployment, ConfigMap y Service (`backend.yaml`)
```yaml
apiVersion: v1
kind: ConfigMap
metadata:
  name: backend-config
data:
  MOTOR_URL: "http://motor:9000"
  CORS_ORIGINS: "http://localhost:8080"
  DEFAULT_DEPTH: "8"
  OMP_NUM_THREADS: "4" # Requerido para pruebas de rendimiento
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: backend
  labels:
    app: backend
spec:
  replicas: 3
  selector:
    matchLabels:
      app: backend
  template:
    metadata:
      labels:
        app: backend
    spec:
      containers:
        - name: backend
          image: motor-backend:local
          imagePullPolicy: Never # Crucial para usar la imagen local cargada en kind
          ports:
            - containerPort: 8000
          envFrom:
            - configMapRef:
                name: backend-config
          # Sondas de salud apuntando a /healthz
          readinessProbe:
            httpGet:
              path: /healthz
              port: 8000
            initialDelaySeconds: 5
            periodSeconds: 10
          livenessProbe:
            httpGet:
              path: /healthz
              port: 8000
            initialDelaySeconds: 15
            periodSeconds: 20
          resources:
            requests:
              cpu: "200m"
              memory: "256Mi"
            limits:
              cpu: "1000m"
              memory: "512Mi"
---
apiVersion: v1
kind: Service
metadata:
  name: backend
spec:
  selector:
    app: backend
  ports:
    - port: 8000
      targetPort: 8000
  type: ClusterIP # Uso interno exclusivo

```
4.2 Frontend Deployment y Service (`frontend.yaml`)
```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: frontend
  labels:
    app: frontend
spec:
  replicas: 2
  selector:
    matchLabels:
      app: frontend
  template:
    metadata:
      labels:
        app: frontend
    spec:
      containers:
        - name: frontend
          image: frontend:local
          imagePullPolicy: Never
          ports:
            - containerPort: 80
---
apiVersion: v1
kind: Service
metadata:
  name: frontend-svc
spec:
  selector:
    app: frontend
  ports:
    - port: 80
      targetPort: 80
      nodePort: 30080 # Puerto expuesto en el nodo físico
  type: NodePort

```
---
5. Comandos para Reproducir el Despliegue desde Cero
Para levantar todo este ecosistema en una máquina limpia (asumiendo que `Docker`, `kubectl` y `kind` ya están instalados), se deben ejecutar los siguientes comandos desde la raíz del proyecto:
1. Construir las imágenes localmente:
```bash
docker build -t motor-backend:local -f backend/Dockerfile .
docker build -t frontend:local -f frontend/Dockerfile ./frontend

```
2. Crear el clúster de Kubernetes con Kind:
```bash
kind create cluster --name proyecto-cluster

```
3. Cargar las imágenes al registro interno del clúster:
```bash
kind load docker-image motor-backend:local --name proyecto-cluster
kind load docker-image frontend:local --name proyecto-cluster

```
4. Aplicar los manifiestos de Kubernetes:
```bash
kubectl apply -f deploy/local/k8s/

```
5. Verificar el estado de los recursos:
```bash
kubectl get pods -w
kubectl get svc

```
6. Acceder a la aplicación (Port-Forwarding):
Una vez que los pods estén en estado `Running`, crea un túnel para acceder desde tu navegador:
```bash
kubectl port-forward svc/frontend-svc 8080:80

```
La aplicación estará disponible en `http://localhost:8080`.