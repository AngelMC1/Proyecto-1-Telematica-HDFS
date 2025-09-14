FROM maven:3.8-openjdk-11 AS builder
# Directorio de trabajo
WORKDIR /app
# Copiar archivos de proyecto
COPY pom.xml /app/
COPY src/ /app/src/
# Compilar
RUN mvn package
# Imagen final
FROM openjdk:11-jre-slim
WORKDIR /app
# Copiar el JAR compilado
COPY --from=builder /app/target/datanode-1.0-SNAPSHOT-jar-with-dependencies.jar /app/datanode.jar
# Crear directorio de almacenamiento
RUN mkdir -p /app/storage
# Exponer puerto (se configurará en tiempo de ejecución)
EXPOSE 50000-50010
# Variable de entorno para puerto
ENV PORT=50000
ENV NAMENODE_HOST=localhost
ENV NAMENODE_PORT=9001
ENV STORAGE_DIR=/app/storage
ENV HOST=localhost
# Comando para ejecutar
CMD ["sh", "-c", "java -jar datanode.jar --port $PORT --namenode-host $NAMENODE_HOST --namenode-port $NAMENODE_PORT --storage $STORAGE_DIR --host $HOST"]