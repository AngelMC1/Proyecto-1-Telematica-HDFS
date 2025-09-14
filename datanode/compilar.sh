# Instalar dependencias
sudo apt-get install openjdk-11-jdk maven
# Compilar
cd datanode
mvn package
# Ejecutar (múltiples instancias)
java -jar target/datanode-1.0-SNAPSHOT-jar-with-dependencies.jar --port 50001
java -jar target/datanode-1.0-SNAPSHOT-jar-with-dependencies.jar --port 50002
java -jar target/datanode-1.0-SNAPSHOT-jar-with-dependencies.jar --port 50003