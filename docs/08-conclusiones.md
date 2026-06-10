# Conclusiones

## Resumen del Proyecto

Se implementó un juego de Mancala (Kalah) con:
- **Motor C++** con Minimax + Alfa-Beta + OpenMP para paralelización
- **Backend FastAPI** que expone el motor vía HTTP
- **Frontend** con interfaz web
- **Docker Compose** para desarrollo local
- **Kubernetes local (Kind)** para orquestación
- **Cloud Run** para despliegue en la nube
- **CI/CD con GitHub Actions** (build, pruebas, SonarCloud)

## Limitaciones Encontradas

1. **Políticas de la organización universitaria:**
   - Prohibición de IPs externas en VMs (`compute.vmExternalIpAccess`)
   - Bloqueo de `allUsers` en Cloud Run
   - Imposibilidad de usar GKE con LoadBalancer público

2. **Motor C++:**
   - Dependencias SSL/Brotli requirieron ajustes en Dockerfile y CMakeLists.txt
   - Tamaño de imagen final: ~2GB

3. **Cloud Run vs GKE:**
   - Cloud Run no permite el mismo nivel de control de réplicas fijas
   - Escalado automático dificulta el análisis comparativo exacto

## Retos Superados

| Reto | Solución |
|------|----------|
| Compilación del motor con OpenMP | Configuración correcta en CMakeLists.txt |
| Conexión HTTP entre backend y motor | `cpp-httplib` + servidor independiente |
| Dependencias SSL/Brotli | Instalación de `libssl-dev` y `libbrotli-dev` |
| Subida de imágenes a GHCR | Uso de token con permisos `write:packages` |
| Timeouts en GKE (nodos privados) | Migración a Cloud Run |
| Acceso a servicios privados | Uso de `gcloud run services proxy` |

## Trabajo Futuro

1. **Migrar a GKE con VPC compartida** (si la organización lo permite)
2. **Implementar Ingress con Cloud Load Balancer** para acceso público
3. **Optimizar motor C++** con:
   - Transposition Table
   - Iterative Deepening
   - Move ordering
4. **Agregar Redis cache** para evitar recomputar estados repetidos
5. **Implementar WebSockets** para juego multijugador en tiempo real
6. **Automatizar despliegue con Terraform** para infraestructura como código
7. **Monitoreo con Cloud Monitoring** y alertas

## Conclusiones Finales

- El **escalado vertical** (más hilos OpenMP) reduce latencia eficientemente hasta 4-8 hilos
- El **escalado horizontal** (más réplicas) mejora el throughput pero no la latencia individual
- **Cloud Run es adecuado** para cargas variables, pero **GKE es mejor** para control fino de réplicas
- **Docker + CI/CD** reduce drásticamente el tiempo de despliegue vs configuración manual
- **SonarCloud** identifica code smells y vulnerabilidades (puntuación: 98% reliability)

## Entregables

- ✅ Código fuente en GitHub
- ✅ Dockerfiles optimizados
- ✅ Manifiestos Kubernetes locales y de nube
- ✅ GitHub Actions (CI + SonarCloud)
- ✅ Documentación completa (8 archivos md)
- ✅ Despliegue funcional en Cloud Run
- ✅ Análisis comparativo local vs nube

---

**Fecha de entrega:** 10 de junio de 2026  
**Equipo:** Infraestructura 2026-I  
**Plataforma:** GCP Cloud Run + GHCR + GitHub Actions