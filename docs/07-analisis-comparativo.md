# 07 — Análisis comparativo local vs. nube

## Configuración del experimento

### Entorno local

<!--
Una sola instancia del backend ejecutándose en una máquina física o VM.
Documenten: CPU (modelo, núcleos físicos, frecuencia), RAM, sistema
operativo, versión del kernel, versión de Docker. Variarán
`OMP_NUM_THREADS` ∈ {1, 2, 4, 8} a profundidad fija.
-->

### Entorno en la nube

<!--
Mismo backend en Kubernetes con dos configuraciones de réplicas, r ∈ {1, 3}.
Fijar `OMP_NUM_THREADS` en un valor moderado (por ejemplo 2). Documenten
el tipo de instancia del nodo, región, CPU asignada por pod
(`requests`/`limits`).
-->

### Carga sintética

<!--
Herramienta usada (`wrk`, `k6`, `ab`, JMeter), número de clientes
concurrentes, duración del experimento, contenido del cuerpo de cada
petición (mismo tablero y misma profundidad en ambos entornos).
-->

```bash
# Ejemplo con wrk
wrk -t4 -c16 -d60s -s post-move.lua http://<host>:8000/move
```

## Métricas a reportar

### Latencia (p50, p95)

| Entorno          | Configuración       | p50 [ms] | p95 [ms] |
| ---------------- | ------------------- | -------- | -------- |
| Local            | `OMP_NUM_THREADS=1` |          |          |
| Local            | `OMP_NUM_THREADS=2` |          |          |
| Local            | `OMP_NUM_THREADS=4` |          |          |
| Local            | `OMP_NUM_THREADS=8` |          |          |
| Nube             | `r=1`, `OMP=2`      |          |          |
| Nube             | `r=3`, `OMP=2`      |          |          |

### Throughput sostenido

| Entorno          | Configuración       | Req/s |
| ---------------- | ------------------- | ----- |
| Local            | `OMP_NUM_THREADS=1` |       |
| Local            | `OMP_NUM_THREADS=4` |       |
| Local            | `OMP_NUM_THREADS=8` |       |
| Nube             | `r=1`               |       |
| Nube             | `r=3`               |       |

## Cierre cualitativo

<!--
Observación de una o dos frases sobre cuándo conviene escalar verticalmente
(más hilos por pod) y cuándo horizontalmente (más réplicas), anclada en los
números obtenidos arriba. Mencionen el costo de sincronización de α y β y
el costo de red entre pods.
-->
