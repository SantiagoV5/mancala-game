# 08 — Conclusiones

## Limitaciones encontradas

El proyecto cierra con una arquitectura funcional, pero todavía deja dos límites claros. El primero es la falta de una capa de análisis comparativo en nube con mediciones versionadas en el repositorio; el segundo es que el despliegue cloud sigue parcialmente concentrado en el backend, sin separar aún frontend y backend en manifiestos independientes.

También se asumió que la validación del tablero era suficiente con descartar valores negativos y tableros vacíos. Eso simplifica la integración con el motor, pero no cubre todas las invariantes posibles del estado del juego.

## Retos durante el desarrollo

Uno de los retos principales fue mantener la equivalencia entre la versión secuencial y la paralela del motor. Se resolvió limitando la paralelización al primer nivel del árbol y dejando la ruta secuencial intacta cuando no hay suficiente trabajo.

Otro reto fue empaquetar correctamente el motor dentro del backend sin romper dependencias del sistema base. Eso se resolvió con una imagen multi-etapa, binarios estáticos y `libgomp1` en la etapa final.

También hubo trabajo importante en CORS y en la integración frontend-backend. El navegador obliga a tratar el origen de la SPA como un caso explícito, así que la configuración por entorno terminó siendo parte del diseño, no un detalle menor.

## Lecciones aprendidas

La primera lección es que paralelizar no equivale automáticamente a acelerar. En este tipo de motor, la poda Alfa-Beta y la sincronización entre hilos pesan tanto como el número de hilos disponibles.

La segunda es que la contenedorización funciona mejor cuando cada capa tiene una responsabilidad clara. El motor calcula, el backend valida y orquesta, y el frontend sólo presenta la interfaz.

La tercera es que la documentación técnica vale tanto como el código cuando el proyecto tiene varias piezas. Tener el informe alineado con Docker, Kubernetes y CI/CD reduce ambigüedades y hace mucho más fácil revisar el sistema completo.

## Recomendaciones de mejora futura

Con más tiempo, la mejora más valiosa para el motor sería añadir una tabla de transposición y búsqueda iterativa con profundidad creciente. Eso permitiría reducir trabajo repetido y mejorar la calidad de la poda.

En infraestructura, el siguiente paso natural sería separar completamente frontend y backend en la nube, añadir HPA y automatizar escalado según CPU o latencia. En observabilidad, convendría integrar métricas con Prometheus y trazas con OpenTelemetry.

En seguridad, el proyecto también ganaría con autenticación explícita para el backend expuesto y con comunicación interna más controlada entre pods si la arquitectura sigue creciendo.
