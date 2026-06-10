# TODO: imagen del frontend.
#
# Recomendación: multi-stage build.
#   1. Etapa de build: nodos, dependencias y producción (`npm run build`)
#      si usan React/Vite/Next; si usan HTML/JS plano se puede saltar.
#   2. Etapa final: nginx servidor los archivos estáticos.

# ------- Etapa 1: build (sólo si el frontend usa Node) -------
# FROM node:20-alpine AS build
# WORKDIR /app
# COPY package*.json ./
# RUN npm ci
# COPY . ./
# RUN npm run build

# ------- Etapa 2: nginx -------
# FROM nginx:1.27-alpine

# # TODO: copiar los artefactos estáticos al directorio servido por nginx
# # COPY --from=build /app/dist /usr/share/nginx/html
# # COPY index.html /usr/share/nginx/html/index.html

# # TODO: incluir nginx.conf propio si necesitan rewrites o CORS.
# # COPY nginx.conf /etc/nginx/conf.d/default.conf

# EXPOSE 80

FROM nginx:alpine
 
# Copiar los archivos del frontend al directorio de nginx
COPY frontend/index.html /usr/share/nginx/html/
COPY frontend/styles.css /usr/share/nginx/html/
COPY frontend/app.js /usr/share/nginx/html/
# Exponer el puerto 80
EXPOSE 80
 
CMD ["nginx", "-g", "daemon off;"]