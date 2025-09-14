#ifndef NAMENODE_H
#define NAMENODE_H
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <mutex>
#include "metadata_manager.h"
#include "auth_manager.h"
#include <nlohmann/json.hpp>
using json = nlohmann::json;
// Usamos la estructura BlockInfo ya definida en metadata_manager.h
struct DataNodeInfo {
    std::string id;
    std::string host;
    int port;
    long availableSpace;
    std::string lastHeartbeat;
};
class NameNode {
public:
    NameNode(const std::string& host = "localhost", int port = 9001, int blockSize = 64 * 1024 * 1024);
    void start();
    void stop();
private:
    std::string host;
    int port;
    int blockSize;
    bool running;
    std::mutex datanodesMutex;
    std::mutex metadataMutex;
    
    MetadataManager metadataManager;
    AuthManager authManager;
    std::unordered_map<std::string, DataNodeInfo> datanodes;
    
    void handleClient(int clientSocket);
    json processCommand(const json& request);
    
    // Comandos
    json handlePut(const std::string& filepath, const std::string& user, long filesize);
    json handleGet(const std::string& filepath, const std::string& user);
    json handleLs(const std::string& path, const std::string& user);
    json handleMkdir(const std::string& path, const std::string& user);
    json handleRm(const std::string& filename, const std::string& user);
    json handleRmdir(const std::string& path, const std::string& user);
    json registerDatanode(const std::string& datanodeId, const std::string& host, int port);
    json handleHeartbeat(const std::string& datanodeId, long availableSpace);
    
    // Utilidades
    std::vector<std::string> selectDataNodesForBlock();
    std::string generateBlockId(const std::string& filename, int blockIndex);
    bool deleteBlockFromDataNode(const std::string& datanodeId, const std::string& blockId);
};
#endif // NAMENODE_H