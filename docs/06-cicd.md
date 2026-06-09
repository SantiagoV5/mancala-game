# 06 — CI/CD y calidad de código

## Workflows en `.github/workflows/`

| Archivo | Disparadores | Qué hace |
| --- | --- | --- |
| `classroom.yml` | `push`, `workflow_dispatch` | Autograding de Classroom. Es un workflow del curso y no debe tocarse. |
| `ci.yml` | `push`, `pull_request` | Pipeline del grupo para compilar, probar y preparar artefactos. |
| `sonarqube.yml` | pendiente | Integración declarativa con SonarQube/SonarCloud. |

En el repositorio actual sólo hay dos workflows versionados: `classroom.yml` y un `ci.yml` todavía esqueleto. El informe deja documentado el flujo deseado y distingue claramente entre el autograding del curso y el pipeline propio del grupo.

## Diagrama del pipeline

```mermaid
flowchart LR
    push[push a main] --> compile[Compilar motor]
    compile --> unit[Pruebas unitarias]
    unit --> build[Build imágenes Docker]
    build --> registry[Publicar al registro]
    push --> sonar[SonarQube scan]
    sonar --> gate{Quality Gate}
    gate -->|OK| ok[Pipeline verde]
    gate -->|Fail| fail[Pipeline rojo]
```

El pipeline separa validación, empaquetado y calidad. Primero se garantiza que el motor y el backend siguen funcionando; después se construyen y publican las imágenes con tags inmutables; por último se ejecuta el análisis estático para controlar deuda técnica.

## Construcción y publicación de imágenes

El patrón recomendado para la publicación usa tags inmutables como `github.sha` y credenciales guardadas como secrets del repositorio. El backend es el artefacto más importante porque ya incluye el motor compilado en su imagen.

```yaml
- name: Login a GHCR
  uses: docker/login-action@v3
  with:
    registry: ghcr.io
    username: ${{ github.actor }}
    password: ${{ secrets.GITHUB_TOKEN }}

- name: Build and push backend
  uses: docker/build-push-action@v6
  with:
    context: ./backend
    push: true
    tags: ghcr.io/${{ github.repository }}/backend:${{ github.sha }}
```

Si más adelante el frontend se publica como imagen independiente, el mismo patrón se replica con un segundo `build-push-action` y otra etiqueta inmutable.

## Integración con SonarQube declarada en YAML

```yaml
- name: SonarQube Scan
  uses: sonarsource/sonarqube-scan-action@v2
  env:
    SONAR_TOKEN: ${{ secrets.SONAR_TOKEN }}
    SONAR_HOST_URL: ${{ secrets.SONAR_HOST_URL }}
```

La integración debe quedarse en YAML versionado para que sea reproducible y auditable. En este proyecto, la calidad de código se entiende como parte del pipeline, no como un paso manual fuera de GitHub Actions.

## Evidencia de ejecuciones

La evidencia final esperada son corridas verdes recientes en la pestaña `Actions` para `ci.yml` y el resumen del `Quality Gate` de SonarQube o SonarCloud. En el estado actual del repositorio, esa evidencia no está embebida en el árbol de archivos, así que el capítulo deja documentado el objetivo y el formato de verificación.
