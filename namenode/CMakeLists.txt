cmake_minimum_required(VERSION 3.10)
project(hdfs_namenode)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
# Dependencias: nlohmann/json para manejo de JSON
find_package(nlohmann_json 3.9.1 REQUIRED)
find_package(OpenSSL REQUIRED)
# Añadir ejecutable
add_executable(namenode 
    src/main.cpp 
    src/namenode.cpp 
    src/metadata_manager.cpp 
    src/auth_manager.cpp
)
# Incluir directorios
target_include_directories(namenode PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
# Enlazar bibliotecas
target_link_libraries(namenode PRIVATE nlohmann_json::nlohmann_json OpenSSL::SSL OpenSSL::Crypto pthread)