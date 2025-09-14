# Ejecución
## namenode y data nodes
### Para subir y recrear los contenedores (Por cambios en el código)
  docker-compose up --build
### Para subir SIN recrear los contenedores 
  docker-compose up
## cli
  cd cli
  pip3 install -r requirements.txt
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 mkdir /prueba
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 put enviar/archivo_local.txt /prueba/archivo_local.txt
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls /
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 ls /prueba
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 get /prueba/archivo_local.txt
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 rm /prueba/archivo_local.txt

  python3 hdfs_cli.py --user admin --password admin123 --port 9001 put enviar/utils.zip /prueba/utils.zip
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 get /prueba/utils.zip
  
  python3 hdfs_cli.py --user admin --password admin123 --port 9001 rmdir prueba

# namenode
  - Sube por el puerto 9001 por defecto
  - main
    - Por defecto llama al host "localhost" (Lo cambia si recibe el argumento "--host")
    - Utiliza el puerto 9001 por defecto (Lo cambia si recibe el argumento "--port")
  - Dockerfile
    - Expone el puerto (9001)
    - Define la variable de entorno 9001

docker ps
docker logs 39d14759c655
docker exec -it 39d14759c655 bash
  more namenode_metadata.json
  
  desinstalar (Borra los contenedores y las imagenes)
  docker-compose down --rmi all
  docker ps
  docker images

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
Permite
python3 hdfs_cli.py --user admin --password admin123 --port 9001 mkdir /prueba
python3 hdfs_cli.py --user admin --password admin123 --port 9001 mkdir /prueba/jose

Request:
{'user': 'admin', 'password': 'admin123', 'command': 'mkdir', 'args': ['/prueba']}

Response:
{"message":"Directorio creado correctamente","status":"success"}