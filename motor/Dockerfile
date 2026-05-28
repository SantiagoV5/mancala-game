# TODO: imagen del motor C++/OpenMP.
#
# Stub mínimo. El grupo debe:
#   - Escoger una imagen base con compilador C++ y soporte OpenMP.
#   - Instalar dependencias del motor (libomp, libcurl, etc.).
#   - Compilar el motor con flags de optimización (`-O2 -fopenmp`).
#   - Definir un usuario no-root.
#   - Declarar EXPOSE del puerto interno del motor.
#   - Definir CMD para arrancar el motor HTTP/gRPC.
#
# La imagen final debe poder correrse tanto en modo servidor como en modo
# benchmark (variable de entorno o argumento de CLI).

FROM gcc:13
WORKDIR /opt/motor

# TODO: copiar src/, tests/, bench/ y compilar con CMake
# COPY src/ ./src/
# COPY CMakeLists.txt ./
# RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j

# TODO: usuario no-root
# RUN useradd -r -u 1001 motor && chown -R motor:motor /opt/motor
# USER motor

EXPOSE 9000
CMD ["echo", "TODO: implementar el motor"]
