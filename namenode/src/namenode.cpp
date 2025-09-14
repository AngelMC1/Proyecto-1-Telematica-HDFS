#include "namenode.h"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <ctime>
#include <sstream>
#include <arpa/inet.h>
#include <netdb.h>

NameNode::NameNode(const std::string& host, int port, int blockSize)
    : host(host), port(port), blockSize(blockSize), running(false),
      metadataManager("namenode_metadata.json"), authManager() {
    // Inicializar con usuario admin por defecto
    authManager.addUser("admin", "admin123");
}
void NameNode::start() {
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        std::cerr << "Error al crear el socket" << std::endl;
        return;
    }
    
    // Permitir reutilización del puerto
    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "Error en setsockopt" << std::endl;
        close(serverSocket);
        return;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Error en bind" << std::endl;
        close(serverSocket);
        return;
    }
    
    if (listen(serverSocket, 10) < 0) {
        std::cerr << "Error en listen" << std::endl;
        close(serverSocket);
        return;
    }
    
    std::cout << "NameNode iniciado en " << host << ":" << port << std::endl;
    running = true;
    
    while (running) {
        sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);
        
        if (clientSocket < 0) {
            std::cerr << "Error en accept" << std::endl;
            continue;
        }
        
        // Crear un hilo para manejar al cliente
        std::thread clientThread(&NameNode::handleClient, this, clientSocket);
        clientThread.detach();
    }
    
    close(serverSocket);
}
void NameNode::stop() {
    running = false;
}
void NameNode::handleClient(int clientSocket) {
    char buffer[4096] = {0};
    ssize_t bytesRead = read(clientSocket, buffer, 4095);
    
    if (bytesRead <= 0) {
        close(clientSocket);
        return;
    }
    
    // Procesar la solicitud JSON
    try {
        // std::cout << "Datos recibidos en Namenode: " << buffer << std::endl;
        json request = json::parse(buffer);
        json response = processCommand(request);
        
        // Enviar respuesta
        std::string responseStr = response.dump();
        send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
    } catch (const std::exception& e) {
        std::cerr << "Error al procesar solicitud: " << e.what() << std::endl;
        json errorResponse = {
            {"status", "error"},
            {"message", "Error al procesar solicitud"}
        };
        std::string responseStr = errorResponse.dump();
        send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
    }
    
    close(clientSocket);
}

json NameNode::processCommand(const json& request) {
    std::string user = request.value("user", "");
    std::string password = request.value("password", "");
    std::string command = request.value("command", "");

    if (command != "heartbeat") {
        std::cout << "Datos recibidos en Namenode: " << request << std::endl;
    }
    
    // Verificar autenticación excepto para el comando register_datanode
    if (command != "register_datanode" && !authManager.authenticate(user, password)) {
        return {
            {"status", "error"},
            {"message", "Autenticación fallida"}
        };
    }
    
    // Procesar comando
    if (command == "put" && request.contains("args") && request["args"].size() >= 2) {
        std::string filename = request["args"][0];
        long filesize = 0;
        
        // Convertir el segundo argumento a long
        if (request["args"][1].is_number()) {
            filesize = request["args"][1].get<long>();
        } else if (request["args"][1].is_string()) {
            try {
                filesize = std::stol(request["args"][1].get<std::string>());
            } catch (...) {
                return {{"status", "error"}, {"message", "Tamaño de archivo inválido"}};
            }
        }
        
        return handlePut(filename, user, filesize);
    } else if (command == "get" && request.contains("args") && request["args"].size() >= 1) {
        std::string filename = request["args"][0];
        return handleGet(filename, user);
    } else if (command == "ls") {
        std::string path = "/";
        if (request.contains("args") && request["args"].size() >= 1) {
            path = request["args"][0];
        }
        return handleLs(path, user);
    } else if (command == "mkdir" && request.contains("args") && request["args"].size() >= 1) {
        std::string path = request["args"][0];
        return handleMkdir(path, user);
    } else if (command == "rm" && request.contains("args") && request["args"].size() >= 1) {
        std::string path = request["args"][0];
        return handleRm(path, user);
    } else if (command == "rmdir" && request.contains("args") && request["args"].size() >= 1) {
        std::string path = request["args"][0];
        return handleRmdir(path, user);
    } else if (command == "register_datanode" && request.contains("args") && request["args"].size() >= 3) {
        std::string datanodeId = request["args"][0];
        std::string host = request["args"][1];
        int port = 0;
        
        // Convertir el tercer argumento a int
        if (request["args"][2].is_number()) {
            port = request["args"][2].get<int>();
        } else if (request["args"][2].is_string()) {
            try {
                port = std::stoi(request["args"][2].get<std::string>());
            } catch (...) {
                return {{"status", "error"}, {"message", "Puerto inválido"}};
            }
        }
        
        return registerDatanode(datanodeId, host, port);
    } else if (command == "heartbeat" && request.contains("args") && request["args"].size() >= 2) {
        std::string datanodeId = request["args"][0];
        long availableSpace = 0;
        
        // Convertir el segundo argumento a long
        if (request["args"][1].is_number()) {
            availableSpace = request["args"][1].get<long>();
        } else if (request["args"][1].is_string()) {
            try {
                availableSpace = std::stol(request["args"][1].get<std::string>());
            } catch (...) {
                return {{"status", "error"}, {"message", "Espacio disponible inválido"}};
            }
        }
        
        return handleHeartbeat(datanodeId, availableSpace);
    } else {
        return {
            {"status", "error"},
            {"message", "Comando desconocido o argumentos insuficientes"}
        };
    }
}

json NameNode::handlePut(const std::string& filepath, const std::string& user, long filesize) {
    std::lock_guard<std::mutex> lock(metadataMutex);

    // Verificar si el directorio padre existe
    std::string parentDir = metadataManager.getParentPath(filepath);
    if (!metadataManager.pathExists(parentDir)) {
        return {
            {"status", "error"},
            {"message", "El directorio padre no existe"}
        };
    }
    
    // Verificar si el archivo ya existe y permisos
    if (metadataManager.fileExists(filepath) && metadataManager.getFileOwner(filepath) != user && user != "admin") {
        return {
            {"status", "error"},
            {"message", "No tienes permisos para sobrescribir este archivo"}
        };
    }
    
    // Calcular número de bloques necesarios
    int numBlocks = (filesize + blockSize - 1) / blockSize;
    
    // Verificar si hay suficientes DataNodes
    {
        std::lock_guard<std::mutex> dnLock(datanodesMutex);
        if (datanodes.empty()) {
            return {
                {"status", "error"},
                {"message", "No hay DataNodes disponibles"}
            };
        }
    }
    
    // Asignar bloques a DataNodes
    std::vector<BlockInfo> blocks;
    for (int i = 0; i < numBlocks; i++) {
        BlockInfo block;
        block.blockId = generateBlockId(filepath, i);
        block.dataNodeIds = selectDataNodesForBlock();
        blocks.push_back(block);
    }
    
    // Actualizar metadatos
    metadataManager.createFile(filepath, user, filesize, blocks);
    
    // Preparar respuesta para el cliente
    json blocksInfo = json::array();
    for (const auto& block : blocks) {
        json dataNodesInfo = json::array();
        for (const auto& dnId : block.dataNodeIds) {
            std::lock_guard<std::mutex> dnLock(datanodesMutex);
            if (datanodes.find(dnId) != datanodes.end()) {
                dataNodesInfo.push_back({
                    {"id", dnId},
                    {"host", datanodes[dnId].host},
                    {"port", datanodes[dnId].port}
                });
            }
        }
        blocksInfo.push_back({
            {"block_id", block.blockId},
            {"datanodes", dataNodesInfo}
        });
    }
    
    return {
        {"status", "success"},
        {"block_size", blockSize},
        {"blocks", blocksInfo}
    };
}
json NameNode::handleGet(const std::string& filepath, const std::string& user) {
    std::lock_guard<std::mutex> lock(metadataMutex);
    
    if (!metadataManager.fileExists(filepath)) {
        return {
            {"status", "error"},
            {"message", "Archivo no encontrado"}
        };
    }
    
    // Verificar permisos
    if (metadataManager.getFileOwner(filepath) != user && user != "admin") {
        return {
            {"status", "error"},
            {"message", "No tienes permisos para acceder a este archivo"}
        };
    }
    
    // Obtener información de bloques
    std::vector<BlockInfo> blocks = metadataManager.getFileBlocks(filepath);
    long filesize = metadataManager.getFileSize(filepath);
    
    json blocksInfo = json::array();
    for (const auto& block : blocks) {
        json dataNodesInfo = json::array();
        for (const auto& dnId : block.dataNodeIds) {
            std::lock_guard<std::mutex> dnLock(datanodesMutex);
            if (datanodes.find(dnId) != datanodes.end()) {
                dataNodesInfo.push_back({
                    {"id", dnId},
                    {"host", datanodes[dnId].host},
                    {"port", datanodes[dnId].port}
                });
            }
        }
        if (!dataNodesInfo.empty()) {
            blocksInfo.push_back({
                {"block_id", block.blockId},
                {"datanodes", dataNodesInfo}
            });
        }
    }
    
    return {
        {"status", "success"},
        {"filesize", filesize},
        {"blocks", blocksInfo}
    };
}
json NameNode::handleLs(const std::string& path, const std::string& user) {
    std::lock_guard<std::mutex> lock(metadataMutex);
    
    json files = json::array();
    auto fileList = metadataManager.listFiles(path, user);
    
    for (const auto& file : fileList) {
        files.push_back({
            {"name", file.name},
            {"size", file.size},
            {"owner", file.owner},
            {"created", file.created}
        });
    }
    
    return {
        {"status", "success"},
        {"files", files}
    };
}
json NameNode::handleMkdir(const std::string& path, const std::string& user) {
    std::lock_guard<std::mutex> lock(metadataMutex);
    
    if (metadataManager.createDirectory(path, user)) {
        return {
            {"status", "success"},
            {"message", "Directorio creado correctamente"}
        };
    } else {
        return {
            {"status", "error"},
            {"message", "No se pudo crear el directorio"}
        };
    }
}
json NameNode::handleRm(const std::string& filename, const std::string& user) {
    std::lock_guard<std::mutex> lock(metadataMutex);
    
    if (!metadataManager.fileExists(filename)) {
        return {
            {"status", "error"},
            {"message", "Archivo no encontrado"}
        };
    }
    
    // Verificar permisos
    if (metadataManager.getFileOwner(filename) != user && user != "admin") {
        return {
            {"status", "error"},
            {"message", "No tienes permisos para eliminar este archivo"}
        };
    }

    // Obtener la lista de bloques del archivo para coordinar eliminación
    std::vector<BlockInfo> blocks = metadataManager.getFileBlocks(filename);
    bool allBlocksDeleted = true;
    
    // Coordinar la eliminación de cada bloque en los DataNodes
    for (const auto& block : blocks) {
        for (const auto& dnId : block.dataNodeIds) {
            // Invocar el método para enviar la solicitud de eliminación a cada DataNode
            bool result = deleteBlockFromDataNode(dnId, block.blockId);
            if (!result) {
                allBlocksDeleted = false;
                // Puedes agregar registro de error o lógica para reintentar
            }
        }
    }
    
    if (allBlocksDeleted && metadataManager.deleteFile(filename)) {
        return {
            {"status", "success"},
            {"message", "Archivo eliminado correctamente"}
        };
    } else {
        return {
            {"status", "error"},
            {"message", "No se pudo eliminar el archivo"}
        };
    }
}
json NameNode::handleRmdir(const std::string& path, const std::string& user) {
    std::lock_guard<std::mutex> lock(metadataMutex);
    
    if (metadataManager.deleteDirectory(path, user)) {
        return {
            {"status", "success"},
            {"message", "Directorio eliminado correctamente"}
        };
    } else {
        return {
            {"status", "error"},
            {"message", "No se pudo eliminar el directorio"}
        };
    }
}
json NameNode::registerDatanode(const std::string& datanodeId, const std::string& host, int port) {
    std::lock_guard<std::mutex> lock(datanodesMutex);
    
    auto now = std::chrono::system_clock::now();
    auto nowTime = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S");
    
    datanodes[datanodeId] = {
        datanodeId,
        host,
        port,
        100L * 1024 * 1024 * 1024, // 100GB por defecto
        ss.str()
    };
    
    std::cout << "DataNode registrado: " << datanodeId << " en " << host << ":" << port << std::endl;
    
    return {
        {"status", "success"},
        {"message", "DataNode registrado correctamente"}
    };
}
json NameNode::handleHeartbeat(const std::string& datanodeId, long availableSpace) {
    std::lock_guard<std::mutex> lock(datanodesMutex);
    
    if (datanodes.find(datanodeId) == datanodes.end()) {
        return {
            {"status", "error"},
            {"message", "DataNode no registrado"}
        };
    }
    
    auto now = std::chrono::system_clock::now();
    auto nowTime = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S");
    
    datanodes[datanodeId].availableSpace = availableSpace;
    datanodes[datanodeId].lastHeartbeat = ss.str();
    
    return {
        {"status", "success"}
    };
}
std::vector<std::string> NameNode::selectDataNodesForBlock() {
    std::lock_guard<std::mutex> lock(datanodesMutex);
    
    std::vector<std::string> selectedNodes;
    int replicationFactor = std::min(3, static_cast<int>(datanodes.size()));
    
    // Selección simple - en producción usarías un algoritmo más sofisticado
    int count = 0;
    for (const auto& [id, _] : datanodes) {
        selectedNodes.push_back(id);
        count++;
        if (count >= replicationFactor) break;
    }
    
    return selectedNodes;
}
std::string NameNode::generateBlockId(const std::string& filename, int blockIndex) {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ).count();
    
    std::stringstream ss;
    ss << filename << "_block_" << blockIndex << "_" << timestamp;
    return ss.str();
}

bool NameNode::deleteBlockFromDataNode(const std::string& datanodeId, const std::string& blockId) {
    std::lock_guard<std::mutex> lock(datanodesMutex);
    if (datanodes.find(datanodeId) == datanodes.end()) {
        std::cerr << "DataNode " << datanodeId << " no encontrado" << std::endl;
        return false;
    }
    DataNodeInfo dnInfo = datanodes[datanodeId];
    // Crear socket
    int dnSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (dnSocket == -1) {
        std::cerr << "Error al crear el socket para DataNode " << datanodeId << std::endl;
        return false;
    }
    std::cout << "Conectando al DataNode " << datanodeId << " en " << dnInfo.host << ":" << dnInfo.port << std::endl;
    // Usar getaddrinfo para resolver el nombre (por ejemplo "localhost")
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;      // IPv4
    hints.ai_socktype = SOCK_STREAM; // Protocolo TCP
    int status = getaddrinfo(dnInfo.host.c_str(), nullptr, &hints, &res);
    if (status != 0) {
        std::cerr << "Error al resolver host " << dnInfo.host << ": " << gai_strerror(status) << std::endl;
        close(dnSocket);
        return false;
    }

    std::cout << "pasa1" << std::endl;

    // Copiar la estructura sockaddr_in obtenida a partir de res
    struct sockaddr_in dnAddr;
    memcpy(&dnAddr, res->ai_addr, sizeof(dnAddr));
    dnAddr.sin_port = htons(dnInfo.port);  // Establecer el puerto correcto
    freeaddrinfo(res);  // Liberar la memoria asignada por getaddrinfo
    if (connect(dnSocket, (struct sockaddr*)&dnAddr, sizeof(dnAddr)) < 0) {
        std::cerr << "No se pudo conectar al DataNode " << datanodeId << std::endl;
        close(dnSocket);
        return false;
    }

    std::cout << "pasa2" << std::endl;

    // Preparar y enviar solicitud JSON de eliminación de bloque
    json request = {
        {"command", "delete_block"},
        {"block_id", blockId}
    };
    std::string requestStr = request.dump() + "\n";
    if (send(dnSocket, requestStr.c_str(), requestStr.length(), 0) < 0) {
        std::cerr << "Error al enviar solicitud de eliminación al DataNode " << datanodeId << std::endl;
        close(dnSocket);
        return false;
    }
    // Leer respuesta (puedes implementar un timeout o validación)
    char buffer[1024] = {0};
    ssize_t bytesReceived = read(dnSocket, buffer, sizeof(buffer));
    close(dnSocket);
    if (bytesReceived <= 0) {
        std::cerr << "No se recibió respuesta del DataNode " << datanodeId << std::endl;
        return false;
    }
    try {
        json response = json::parse(buffer);
        return response.value("status", "") == "success";
    } catch (const std::exception& e) {
        std::cerr << "Error al parsear la respuesta del DataNode " << datanodeId << ": " << e.what() << std::endl;
        return false;
    }
}