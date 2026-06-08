# 07 — Análisis comparativo local vs. nube

## Configuración del experimento

### Entorno local

La comparación local se hace con una sola instancia del backend ejecutándose en la misma máquina donde se lanza la carga. La profundidad de búsqueda debe fijarse para que el experimento sea comparable entre entornos y sólo variar `OMP_NUM_THREADS ∈ {1, 2, 4, 8}`.

Para que el resultado sea reproducible, el informe debe registrar CPU, RAM, sistema operativo, versión del kernel y versión de Docker del equipo local utilizado en la corrida final.

### Entorno en la nube

La versión en nube replica el mismo backend dentro de Kubernetes, con dos configuraciones de réplicas: `r = 1` y `r = 3`. En el repositorio actual el manifiesto disponible es `deploy/cloud/backend.yaml`, que ya declara 3 réplicas, `requests`/`limits` y un `Service` de tipo `LoadBalancer`.

En este entorno conviene fijar `OMP_NUM_THREADS=2` para no mezclar demasiado el efecto de paralelizar dentro del pod con el de escalar horizontalmente por réplicas. También hay que documentar la región, el tipo de nodo y la asignación de CPU y memoria por pod.

### Carga sintética

La herramienta recomendada es `wrk`, porque permite sostener peticiones concurrentes sobre un endpoint POST y reportar percentiles de latencia con facilidad. El cuerpo de cada petición debe ser exactamente el mismo tablero y la misma profundidad en ambos entornos.

```bash
wrk -t4 -c16 -d60s -s post-move.lua http://<host>:8000/move
```

El repositorio no conserva todavía una corrida de carga versionada, así que este capítulo deja la metodología lista y marca los campos numéricos como pendientes de medición real.

## Métricas a reportar

### Latencia (p50, p95)

| Entorno | Configuración | p50 [ms] | p95 [ms] |
| --- | --- | --- | --- |
| Local | `OMP_NUM_THREADS=1` | N/D | N/D |
| Local | `OMP_NUM_THREADS=2` | N/D | N/D |
| Local | `OMP_NUM_THREADS=4` | N/D | N/D |
| Local | `OMP_NUM_THREADS=8` | N/D | N/D |
| Nube | `r=1`, `OMP=2` | N/D | N/D |
| Nube | `r=3`, `OMP=2` | N/D | N/D |

### Throughput sostenido

| Entorno | Configuración | Req/s |
| --- | --- | --- |
| Local | `OMP_NUM_THREADS=1` | N/D |
| Local | `OMP_NUM_THREADS=4` | N/D |
| Local | `OMP_NUM_THREADS=8` | N/D |
| Nube | `r=1` | N/D |
| Nube | `r=3` | N/D |

## Cierre cualitativo

La decisión entre escalar verticalmente y escalar horizontalmente depende del balance entre cómputo y sincronización. Cuando `OMP_NUM_THREADS` todavía reduce la latencia de forma clara, conviene empujar más hilos por pod; cuando la ganancia se aplana y empieza a dominar la pérdida de poda cruzada o el costo de red entre pods, entonces tiene más sentido aumentar réplicas.

En este proyecto el punto importante es que el backend no calcula nada aislado: invoca al motor como subproceso y además puede servir bajo Kubernetes. Por eso la comparación local vs. nube debe interpretarse junto con el costo de sincronización de `alpha` y `beta`, no sólo con el número bruto de peticiones por segundo.
