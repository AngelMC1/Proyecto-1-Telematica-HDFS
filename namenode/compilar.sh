# Instalar dependencias (Ubuntu/Debian)
sudo apt-get install build-essential cmake libssl-dev nlohmann-json3-dev
# Crear directorio de compilación
mkdir -p namenode/build
cd namenode/build
# Compilar
cmake ..
# Ejecutar
./namenode