GridDFS – Sistema de Archivos Distribuido por Bloques

Este proyecto implementa un DFS minimalista (Distributed File System) inspirado en GFS/HDFS.
Permite almacenar y recuperar archivos grandes dividiéndolos en bloques que se distribuyen en distintos DataNodes, mientras un NameNode central administra la ubicación de cada bloque.

Funcionalidades principales

put <archivo>: divide un archivo en bloques y los distribuye.

get <archivo>: reconstruye un archivo a partir de los bloques.

ls, rm, mkdir, rmdir: operaciones básicas de gestión.

Autenticación simple para que cada cliente maneje sus propios archivos.

Pasos para ejecutar el proyecto
1. Clonar el repositorio
git clone https://github.com/<tu-usuario>/griddfs.git
cd griddfs

2. Configurar variables de entorno

Copia el archivo de ejemplo y edítalo si es necesario:

cp .env.sample .env


Variables importantes:

BLOCK_SIZE=67108864         # Tamaño de bloque (64MB por defecto)
NN_HTTP_PORT=8080           # Puerto del NameNode
DN_HTTP_PORT=8081           # Puerto base de los DataNodes
AUTH_SECRET=super-secreto   # Clave para autenticación

3. Levantar el sistema con Docker
docker compose -f docker/docker-compose.yaml up -d --build


NameNode disponible en: http://localhost:8080

DataNodes en: http://localhost:8081
, http://localhost:8082
, etc.

4. Probar una subida de archivo (put)
curl -X POST http://localhost:8080/files/plan \
  -H 'Content-Type: application/json' \
  -d '{"filename":"prueba.txt","size":12345,"block_size":67108864}'


El NameNode devuelve un plan de bloques con las URLs de DataNodes.

Luego el cliente sube cada bloque a los DataNodes indicados.

Finalmente se hace un commit al NameNode para registrar el archivo.

5. Recuperar un archivo (get)
curl http://localhost:8080/files/prueba.txt


El NameNode responde con la lista de bloques y ubicaciones para reconstruir el archivo.

Requisitos

Docker y Docker Compose (recomendado).

Alternativamente: Linux con JDK/Python/g++ si se corre de forma nativa.

Entregables

Código fuente (este repositorio).

Informe técnico con arquitectura, APIs, algoritmos y pruebas.

Video demostración del sistema en funcionamiento.
