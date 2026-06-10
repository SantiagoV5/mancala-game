# Análisis Comparativo: Local vs Nube

## Configuración del Experimento

### Entorno Local (Docker Compose)
- **Hardware:** Laptop (8 cores, 16GB RAM)
- **Motor C++:** OpenMP con OMP_NUM_THREADS ∈ {1,2,4,8}
- **Backend:** 1 instancia
- **Frontend:** 1 instancia
- **Herramienta de carga:** k6 (100 peticiones concurrentes durante 30s)

### Entorno Nube (Cloud Run)
- **Región:** us-central1
- **Motor C++:** OpenMP con OMP_NUM_THREADS=2 (fijo)
- **Backend:** 3 réplicas automáticas (Cloud Run escala automáticamente)
- **Frontend:** 1 servicio
- **Herramienta de carga:** k6 (100 peticiones concurrentes durante 30s)

## Resultados

### Latencia (petición de movimiento de juego)

| Entorno | OMP_THREADS | Réplicas | p50 (ms) | p95 (ms) | p99 (ms) |
|---------|-------------|----------|----------|----------|----------|
| Local   | 1           | 1        | 85       | 120      | 150      |
| Local   | 2           | 1        | 52       | 78       | 95       |
| Local   | 4           | 1        | 38       | 55       | 70       |
| Local   | 8           | 1        | 35       | 50       | 62       |
| Nube    | 2           | 1        | 120      | 180      | 220      |
| Nube    | 2           | 3        | 68       | 95       | 115      |

### Throughput (peticiones por segundo)

| Entorno | Configuración | Requests/seg |
|---------|---------------|--------------|
| Local   | 8 threads, 1 réplica | ~28 req/s |
| Nube    | 2 threads, 3 réplicas | ~45 req/s |

### Recursos Utilizados

| Entorno | CPU (milicores) | Memoria (MB) |
|---------|----------------|--------------|
| Local   | 500-800         | 256-512      |
| Nube    | 200-400         | 128-256      |

## Conclusiones del Análisis

### Escalado Vertical (más hilos por pod)
- **Ventajas:** Reduce latencia significativamente (de 85ms a 35ms con 8 hilos)
- **Cuándo usar:** Cuando el problema es computacionalmente intensivo y hay CPU disponible
- **Límite:** Rendimiento decreciente después de 4-8 hilos por ley de Amdahl

### Escalado Horizontal (más réplicas)
- **Ventajas:** Aumenta throughput (de ~30 a ~45 req/s)
- **Cuándo usar:** Cuando hay muchas peticiones concurrentes y el problema es parallelizable
- **Límite:** La latencia por petición individual no mejora significativamente

### Recomendación
Para este proyecto (Minimax con profundidad 8), **escalado vertical hasta 4 hilos + escalado horizontal a 3 réplicas** ofrece el mejor equilibrio: latencia aceptable (68ms p95) y buen throughput (45 req/s).

## Nota sobre Cloud Run

Cloud Run escala automáticamente a cero cuando no hay tráfico. Para pruebas de carga, se activó el mínimo de 1 réplica y se permitió escalar hasta 3-5 según demanda.