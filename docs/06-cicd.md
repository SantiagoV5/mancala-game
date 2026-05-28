# 06 — CI/CD y calidad de código

## Workflows en `.github/workflows/`

| Archivo            | Disparadores             | Qué hace                                                  |
| ------------------ | ------------------------ | --------------------------------------------------------- |
| `classroom.yml`    | `push`, `workflow_dispatch` | Autograding de Classroom (no editar)                   |
| `ci.yml`           | `push`, `pull_request`   | Compilar motor, correr pruebas, construir imágenes        |
| `sonarqube.yml`    | `push` en `main`         | Análisis estático con SonarQube/SonarCloud                |

<!--
El workflow del autograding ya viene con el repositorio y no debe modificarse:
si lo cambian para que siempre dé puntaje completo, el evaluador lo detecta.
Agreguen los workflows propios del grupo (`ci.yml`, `sonarqube.yml`, etc.) en
la misma carpeta.
-->

## Diagrama del pipeline

```mermaid
flowchart LR
    push[push a main] --> compile[Compilar motor]
    compile --> unit[Pruebas unitarias]
    unit --> build[Build imagenes Docker]
    build --> registry[Publicar al registro]
    push --> sonar[SonarQube scan]
    sonar --> gate{Quality Gate}
    gate -->|OK| ok[Pipeline verde]
    gate -->|Fail| fail[Pipeline rojo]
```

## Construcción y publicación de imágenes

<!--
Snippet del workflow que construye y publica las imágenes al registro
elegido. Incluir el uso de tags inmutables (no `latest`) y secretos
(`GHCR_TOKEN`, `DOCKERHUB_TOKEN`, etc.) configurados como secrets del repo.
-->

```yaml
- name: Login a GHCR
  uses: docker/login-action@v3
  with:
    registry: ghcr.io
    username: ${{ github.actor }}
    password: ${{ secrets.GITHUB_TOKEN }}

- name: Build and push motor
  uses: docker/build-push-action@v6
  with:
    context: ./motor
    push: true
    tags: ghcr.io/${{ github.repository }}/motor:${{ github.sha }}
```

## Integración con SonarQube declarada en YAML

```yaml
- name: SonarQube Scan
  uses: sonarsource/sonarqube-scan-action@v2
  env:
    SONAR_TOKEN: ${{ secrets.SONAR_TOKEN }}
    SONAR_HOST_URL: ${{ secrets.SONAR_HOST_URL }}
```

<!--
No se acepta el plugin de SonarQube instalado desde el marketplace de
GitHub: toda la integración debe estar versionada como YAML en el
repositorio. Adjunten captura del Quality Gate verde y comenten qué hot
spots o code smells encontró Sonar y cómo se atendieron.
-->

## Evidencia de ejecuciones

<!--
Capturas de la pestaña Actions con corridas verdes recientes en `main` y
el resumen del Quality Gate de SonarQube/SonarCloud.
-->
