# Componentes
## Name Node
El Name Node es el servicio que se encarga de administrar los Data Nodes y gestionar la metadata del file system, como la información
de las carpetas y los archivos, pero no los archivos como tal que se encuentran particionados en los data nodes.
El programa está escrito en C++.
En el proyecto que subirá una única instancia del Nome Node que adminsitrará X instancas de Data Nodes.

## Data Node
Un Data Node es un servicio que almacena "partes" de los archivos reales, cuya metadata está en el Name Node.
Cuando sube un servicio de Data Node debe registrarse con un único identificador ante el Name Node y estar constantemente
enviando su estado de salud para que el Name Node sepa que el Data Node está activo.
El programa está escrito en Java.
Se subirán multiples instancias de DataNodes en maquinas y puertos diferentes.

## CLI (Command Line Interface)
Este programa será un utilitario para que los usuarios desde la linea de comandos de su computador puedan ejecutar las 
diferentes acciones en el file system como:
- ls
- mkdir
- rmdir
- put
- get
- rm
El programa está escrito en python, por lo que será necesario que los usaurios tengan Python instalado en su computador para 
poder interactuar con el File System.

# Ejecución en una maquina local mediante contenedores con Docker
Para facilitar el desarrollo del proyecto se configuró cada componente como un contenedor adicionando un archivo DockerFile en
los subproyectos del NameNode y DataNode.

## DockerFile para NameNode
- Se utiliza como imagen base: ubuntu:22.04.
- Se instala el compilador de c++
- Se copia desde la carpeta del código fuente la carpeta src y el archivo "CMakeLists.txt" que contiene la lista de dependencias.
- Se compila y construye la aplicación mediante cmake (Instalado previamente)
- Se ejecuta la aplicación namenode enviando como argumento el valor contenido en la variable de entorno NAMENODE_PORT para especificar 
el puerto por el cual subirá el servicio.
- El programa al ser ejecutado se queda "escuchando" peticiones por el puerto indicado.

## DockerFile para DataNode
- Se utiliza como imagen base: maven:3.8-openjdk-11, en la cual ya vien pre instalado java 11 y maven.
- Se copia desde la carpeta del código fuente la carpeta src y el archivo "pom.xml" que contiene la lista de dependencias.
- Se construye el programa (jar) con "mvn package"
- Se ejecuta mediante java -jar datanode.jar enviando como argumentos los valores de las variables de entorno:
  - PORT
  - NAMENODE_HOST
  - NAMENODE_PORT
  - STORAGE_DIR
- El programa al ser ejecutado se queda "escuchando" peticiones por el puerto indicado.

# Ejecución en maquinas virtuales usando AWS EC2
- Acceder a https://awsacademy.instructure.com
  - Usuario y clave
- Ir a modules - Learner Lab 
- Click en "start lab"
- Hacer click en el icono de AWS en la parte de arriba de la terminal para abrir la consola de AWS
- En la consola ir al servicio de EC2
- Click en instances - running
- Botón launch instances
  - Name: NameNode
  - Elegir la AMI (Imagen para el sistema operativo)
  - Elegir el tipo de instancia t3.micro (gratis)
  - En la llave (key pair) seleccionar la llave vockey
  - El security dejar en crear nuevo
  - Crear instancia
  - Ir a la instancia - Seguridad
    - Hacer click en el security group
    - Editar reglas de entrada
    - Adicionar el puerto necesario
- Acceder a la instancia
  - Descargar archivo PEM del link de AWS details
  MACOS
    - Ir a la carpeta donde se descargó y ejecutar: chmod 400 labsuser.pem
    - Ir a la consola de AWS y copiar la ip publica señalando la instancia: 54.90.122.122
    - Ejecutar: ssh -i labsuser.pem ubuntu@54.90.122.122 (Si fuera la imagen de amazon linux el usuario sería ec2-user)
    - Responder: yes
## Configuración namenode
  - sudo apt-get update  (Actualiza los paquetes de apt-get - Gestor de instalaciones de ubuntu)
  - sudo apt-get install -y \
    build-essential \
    cmake \
    libssl-dev \
    nlohmann-json3-dev \
    git
  - sudo rm -rf /var/lib/apt/lists/*
  - mkdir -p app/src
  - exit
  - localmente
    - scp -i aws/jose/labsuser.pem -rp ./namenode/src ubuntu@54.90.122.122:/home/ubuntu/app
    - scp -i aws/jose/labsuser.pem ./namenode/CMakeLists.txt ubuntu@54.90.122.122:/home/ubuntu/app/CMakeLists.txt
  - ssh -i aws/jose/labsuser.pem ubuntu@54.90.122.122
  - cd app
  - mkdir -p build && \
  cd build && \
  cmake -DCMAKE_VERBOSE_MAKEFILE=ON .. && \
  make VERBOSE=1 \
  cd ..
  - ./build/namenode --port 9001 &
## Configuración datanode
### DataNode1 (Cuenta jose)
  - ssh -i aws/jose/labsuser.pem ubuntu@54.90.124.218
  - Recordar habilitar el puerto en el security group
  - sudo apt-get update
  - sudo apt install openjdk-11-jdk -y
  - java -version
  - sudo apt install maven -y
  - mvn -v
  - mkdir -p app/src
  - mkdir -p app/storage
  - exit
  - localmente
    - scp -i aws/jose/labsuser.pem -rp ./datanode/src ubuntu@54.90.124.218:/home/ubuntu/app
    - scp -i aws/jose/labsuser.pem ./datanode/pom.xml ubuntu@54.90.124.218:/home/ubuntu/app/pom.xml
  - ssh -i aws/jose/labsuser.pem ubuntu@54.90.124.218
  - cd app
  - mvn package
  - cp ./target/datanode-1.0-SNAPSHOT-jar-with-dependencies.jar ./datanode.jar
  (Para los otros datanodes reptir el proceso cambiando la IP y HOST propios)
  - java -jar datanode.jar --namenode-host 54.90.122.122 --namenode-port 9001 --storage ./storage --port 50001 --host 54.90.124.218 &
  - Para matar el proceso:
    - ps -ef | grep java
    - kill <numero proceso> 

### DataNode2 (Cuenta lenis)
  - chmod 400 aws/lenis/labsuser.pem
  - ssh -i aws/lenis/labsuser.pem ubuntu@3.80.190.61
  - (Ejecutar el proceso de datanode ...)
  - localmente
    - scp -i aws/lenis/labsuser.pem -rp ./datanode/src ubuntu@3.80.190.61:/home/ubuntu/app
    - scp -i aws/lenis/labsuser.pem ./datanode/pom.xml ubuntu@3.80.190.61:/home/ubuntu/app/pom.xml
  - ssh -i aws/lenis/labsuser.pem ubuntu@3.80.190.61
  - ...
  - java -jar datanode.jar --namenode-host 54.90.122.122 --namenode-port 9001 --storage ./storage --port 50002 --host 3.80.190.61 &

### DataNode3 (Cuenta copa)
  - chmod 400 aws/copa/labsuser.pem
  - ssh -i aws/copa/labsuser.pem ubuntu@54.82.108.139
  - (Ejecutar el proceso de datanode ...)
  - localmente
    - scp -i aws/copa/labsuser.pem -rp ./datanode/src ubuntu@54.82.108.139:/home/ubuntu/app
    - scp -i aws/copa/labsuser.pem ./datanode/pom.xml ubuntu@54.82.108.139:/home/ubuntu/app/pom.xml
  - ssh -i aws/copa/labsuser.pem ubuntu@54.82.108.139
  - ...
  - java -jar datanode.jar --namenode-host 54.90.122.122 --namenode-port 9001 --storage ./storage --port 50003 --host 54.82.108.139 &

## CLI
El CLI no requiere configuración con Docker, ya que es ejecutado desde la misma maquinadel usuario.

## Creación de todas las instancias
Para crear las instancias y probar el proyecto (1 instancia de NameNode y 3 instancias de Data Nodes) se usará Docker-Compose.
En la raíz del proyecto se creó un archivo docker-compose.yml, con la configuración de cada instancia para construirlas y ejecutarlas en paralelo.

Para ejecutar todas las instancias se debe ejecutar:
docker-compose up

Este proceso hará que se cree cada contenedor especificado en "docker-compose" y se construya según las indicaciones de cada DockerFile.
Cuando inicien todas las instancias se verá el log de cada una de ellas en la terminal.

Para detener las instancias, se debe oprimir:
CTRL+C
y esperar que las instancias finalicen adecuadamente.

Si se quieren subir nuevamente se puede ejecutar nuevamente:
docker-compose up

Si se realizan cambios sobre el código de alguno de los componentes (NameNode o DataNode) se deben recrear las instancias asi:
docker-compose up --build
Importante aclarar que esto borrará todo el contenido de las instancias previas, por lo que la metadata en el NameNode y los archivos
en los Data Nodes serán eliminados.

docker-compose down -v

### Utilidades básicas con Docker
#### Desinstalar todo (Borra los contenedores y las imagenes)
docker-compose down --rmi all

#### Lista las imagenes base que han sido descargadas y creadas para los contenedores
docker images

#### Lista los contenedores que estan siendo ejecutados
docker ps

#### Permite ver los logs de un contenedor especifico
docker logs <id el contenedor obtenido con docker ps>

#### Permite "entrar" a la linea de comandos de un contenedor para ejecutar comandos
docker exec -it <id el contenedor obtenido con docker ps> bash
Por ejemplo se podría observar el contenido de la metadata gestionada por el Name Node, asi:
docker exec -it xxx bash
more namenode_metadata.json

# Comandos
## Comandos entre datanodes y namenode
### Registro
Cuando un datanode inicia envía el comando "register_datanode"
Request:
{"args":["dn_9ebfe68e","localhost",50001],"password":"admin123","user":"admin","command":"register_datanode"}
args:
- datanodeId: identificador único del datanode
- host: host del datanode
- port: puerto del datanode
El Namenode al recibir este comando adiciona la informaciñón en un mapa de objetos con el id y la información recibida.
Adicionamente inicializa el espacio libre del datanod en 100gb por defecto.

Response:
{"message":"DataNode registrado correctamente","status":"success"}

### Heart Beat
Mediante este comando un datanode le incia al namenode que aín está disponible para ser usado.
Los DataNodes envían este comando cada 10 segundos.
Request:
{"args":["dn_57d54461",1017896587264],"command":"heartbeat","password":"admin123","user":"admin"}

Response:
{"status":"success"}

## Comandos desde el CLI
### Comando ls
Permite listar los archivos y carpetas en una ubicación (carpeta).

Ejecución desde CLI:
python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls
python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls /
python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls /prueba
Request:
{"args":["/"],"command":"ls","password":"admin123","user":"admin"}

Response
{"files":[],"status":"success"}

El Namenode recorre la estructura de metadatos ubicandose en la carpeta solicitada y retornando
la información en el campo "files"

### Comando mkdir
Permite crear carpetas
python3 hdfs_cli.py --user admin --password admin123 --port 9001 mkdir /prueba
python3 hdfs_cli.py --user admin --password admin123 --port 9001 mkdir /prueba/jose

Request:
{'user': 'admin', 'password': 'admin123', 'command': 'mkdir', 'args': ['/prueba']}

Response:
{"message":"Directorio creado correctamente","status":"success"}

### Comando rmdir
Permite eliminar carpetas previamente creadas
python3 hdfs_cli.py --user admin --password admin123 --port 9001 rmdir /prueba
python3 hdfs_cli.py --user admin --password admin123 --port 9001 rmdir /prueba/jose

Request:
{'user': 'admin', 'password': 'admin123', 'command': 'rmdir', 'args': ['/prueba']}

Response:
{"message":"Directorio eliminado correctamente","status":"success"}
o en caso de error:
{"message":"No se pudo eliminar el directorio","status":"error"}

### Comando put
Permite adicionar un archivo en la metadata y sus partes fisicas en los data nodes
python3 hdfs_cli.py --user admin --password admin123 --port 9001 put enviar/utils.zip /prueba/utils.zip

Request (NameNode):
{'user': 'admin', 'password': 'admin123', 'command': 'put', 'args': ['/prueba/utils.zip', '189054904']}

Response (NameNode):
{"block_size":67108864,
"blocks":[
  {"block_id":"/prueba/utils.zip_block_0_1756949119777",
  "datanodes":[
    {"host":"localhost","id":"dn_c7a59149","port":50002},
    {"host":"localhost","id":"dn_9bcf122d","port":50001},
    {"host":"localhost","id":"dn_67da15a0","port":50003}
  ]
  },{"block_id":"/prueba/utils.zip_block_1_1756949119777",
  "datanodes":[
    {"host":"localhost","id":"dn_c7a59149","port":50002},
    {"host":"localhost","id":"dn_9bcf122d","port":50001},
    {"host":"localhost","id":"dn_67da15a0","port":50003}
  ]
  },
  {"block_id":"/prueba/utils.zip_block_2_1756949119777",
  "datanodes":[
    {"host":"localhost","id":"dn_c7a59149","port":50002},
    {"host":"localhost","id":"dn_9bcf122d","port":50001},
    {"host":"localhost","id":"dn_67da15a0","port":50003}
  ]
}],"status":"success"}

Por cada bloque, y cada datanode:

Request (DataNode):
{"command": "write_block", "block_id": "/prueba/utils.zip_block_0_1756950111933", "block_size": 67108864}

Rosponse (DataNode):
{"status":"ready"}

### Comando get
python3 hdfs_cli.py --user admin --password admin123 --port 9001 get /prueba/utils.zip
Request (NameNode):
{'user': 'admin', 'password': 'admin123', 'command': 'get', 'args': ['/prueba/utils.zip']}

Response (NameNode):
{"blocks":
[{"block_id":"/prueba/utils.zip_block_0_1756949785888",
"datanodes":[{"host":"localhost","id":"dn_c7a59149","port":50002},{"host":"localhost","id":"dn_9bcf122d","port":50001},{"host":"localhost","id":"dn_67da15a0","port":50003}]},{"block_id":"/prueba/utils.zip_block_1_1756949785888","datanodes":[{"host":"localhost","id":"dn_c7a59149","port":50002},{"host":"localhost","id":"dn_9bcf122d","port":50001},{"host":"localhost","id":"dn_67da15a0","port":50003}]},{"block_id":"/prueba/utils.zip_block_2_1756949785888","datanodes":[{"host":"localhost","id":"dn_c7a59149","port":50002},{"host":"localhost","id":"dn_9bcf122d","port":50001},{"host":"localhost","id":"dn_67da15a0","port":50003}]}],"filesize":189054904,"status":"success"}

Por cada bloque, al primer datanode que conteste exitosamente:

Request (DataNode):
{"command": "read_block", "block_id": "/prueba/utils.zip_block_0_1756950633431"}

Response (DataNode):
{"block_size":67108864,"status":"ready"}

### Comando rm
python3 hdfs_cli.py --user admin --password admin123 --port 9001 rm /prueba/utils.zip

Request:
{'user': 'admin', 'password': 'admin123', 'command': 'rm', 'args': ['/prueba/utils.zip']}

Response:
{"message":"Archivo eliminado correctamente","status":"success"}


------------------------------------------------------------------------------------
docker-compose down -v
docker-compose up --build

------------------------------------------------------------------------------------
PRUEBA
------------------------------------------------------------------------------------

python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 ls
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 ls /prueba
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 mkdir /prueba
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 put enviar/utils.zip /prueba/utils.zip
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 get /prueba/utils.zip
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 rm /prueba/utils.zip
python3 hdfs_cli.py --user admin --password admin123 --namenode=54.90.122.122 --port 9001 rmdir /prueba

- ps -ef | grep java
- kill <numero proceso> 