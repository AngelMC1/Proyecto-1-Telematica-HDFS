#ifndef METADATA_MANAGER_H
#define METADATA_MANAGER_H
#include <string>
#include <vector>
#include <map>
#include <nlohmann/json.hpp>
using json = nlohmann::json;
struct BlockInfo {
    std::string blockId;
    std::vector<std::string> dataNodeIds;
};
struct FileInfo {
    std::string name;
    long size;
    std::string owner;
    std::string created;
};
class MetadataManager {
public:
    MetadataManager(const std::string& metadataFile);
    ~MetadataManager();
    
    bool fileExists(const std::string& filename);
    std::string getFileOwner(const std::string& filename);
    long getFileSize(const std::string& filename);
    std::vector<BlockInfo> getFileBlocks(const std::string& filename);
    
    void createFile(const std::string& filename, const std::string& owner, long size, const std::vector<BlockInfo>& blocks);
    bool deleteFile(const std::string& filename);
    
    bool createDirectory(const std::string& path, const std::string& owner);
    bool createDirectoryRecursive(const std::string& path, const std::string& owner);
    bool deleteDirectory(const std::string& path, const std::string& user);
    
    std::vector<FileInfo> listFiles(const std::string& path, const std::string& user);
    
    void saveMetadata();
    void loadMetadata();

    // Métodos auxiliares para manejar rutas
    bool pathExists(const std::string& path);
    std::string getParentPath(const std::string& path);
private:
    // Estructura para directorios
    json directoryStructure;  // Debe ser capaz de representar rutas anidadas
    
    std::string getBaseName(const std::string& path);

    std::string metadataFile;
    json fileMetadata;
    json blockLocations;
};
#endif // METADATA_MANAGER_H