FROM ubuntu:22.04
# Instalar dependencias
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    libssl-dev \
    nlohmann-json3-dev \
    git \
    && rm -rf /var/lib/apt/lists/*
# Directorio de trabajo
WORKDIR /app
# Copiar código fuente
COPY src/ /app/src/
COPY CMakeLists.txt /app/
# Mostrar el contenido del archivo CMakeLists.txt para depuración
RUN cat CMakeLists.txt
# Compilar
RUN mkdir -p build && \
    cd build && \
    cmake -DCMAKE_VERBOSE_MAKEFILE=ON .. && \
    make VERBOSE=1
# Exponer puerto
EXPOSE 9001
ENV NAMENODE_PORT=9001
# Comando para ejecutar
CMD ["sh", "-c", "./build/namenode --port $NAMENODE_PORT"]
