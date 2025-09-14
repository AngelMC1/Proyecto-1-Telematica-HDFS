#include "metadata_manager.h"
#include <fstream>
#include <iostream>
#include <chrono>
#include <ctime>
#include <sstream>
#include <filesystem>
MetadataManager::MetadataManager(const std::string& metadataFile)
    : metadataFile(metadataFile) {
    loadMetadata();
}
MetadataManager::~MetadataManager() {
    saveMetadata();
}
bool MetadataManager::fileExists(const std::string& filename) {
    return fileMetadata.contains(filename);
}
std::string MetadataManager::getFileOwner(const std::string& filename) {
    if (fileExists(filename)) {
        return fileMetadata[filename]["owner"];
    }
    return "";
}
long MetadataManager::getFileSize(const std::string& filename) {
    if (fileExists(filename)) {
        return fileMetadata[filename]["size"];
    }
    return 0;
}
std::vector<BlockInfo> MetadataManager::getFileBlocks(const std::string& filename) {
    std::vector<BlockInfo> blocks;
    
    if (fileExists(filename)) {
        for (const auto& blockId : fileMetadata[filename]["blocks"]) {
            BlockInfo block;
            block.blockId = blockId;
            
            // Convertir blockId a string explícitamente
            std::string blockIdStr = blockId.get<std::string>();
            
            if (blockLocations.contains(blockIdStr)) {
                for (const auto& dnId : blockLocations[blockIdStr]) {
                    block.dataNodeIds.push_back(dnId);
                }
            }
            blocks.push_back(block);
        }
    }
    
    return blocks;
}

void MetadataManager::createFile(const std::string& filename, const std::string& owner, long size, const std::vector<BlockInfo>& blocks) {
    // Crear entrada para el archivo
    json fileEntry;
    fileEntry["size"] = size;
    fileEntry["owner"] = owner;
    
    auto now = std::chrono::system_clock::now();
    auto nowTime = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S");
    fileEntry["created"] = ss.str();
    
    json blockIds = json::array();
    for (const auto& block : blocks) {
        blockIds.push_back(block.blockId);
        blockLocations[block.blockId] = block.dataNodeIds;
    }
    fileEntry["blocks"] = blockIds;
    
    fileMetadata[filename] = fileEntry;
    saveMetadata();
}

bool MetadataManager::deleteFile(const std::string& filename) {
    if (!fileExists(filename)) {
        return false;
    }
    
    // Eliminar bloques
    for (const auto& blockId : fileMetadata[filename]["blocks"]) {
        // Convertir blockId a string explícitamente
        std::string blockIdStr = blockId.get<std::string>();
        
        if (blockLocations.contains(blockIdStr)) {
            blockLocations.erase(blockIdStr);
        }
    }
    
    // Eliminar archivo
    fileMetadata.erase(filename);
    saveMetadata();
    return true;
}

bool MetadataManager::createDirectory(const std::string& path, const std::string& owner) {
    // Normalizar la ruta (eliminar barras finales)
    std::string normalizedPath = path;
    if (normalizedPath.length() > 1 && normalizedPath.back() == '/') {
        normalizedPath.pop_back();
    }
    
    // No se puede crear la raíz
    if (normalizedPath.empty() || normalizedPath == "/") {
        return false;
    }
    
    // Verificar si el directorio ya existe
    if (pathExists(normalizedPath)) {
        return false;
    }
    
    // Verificar si el directorio padre existe
    std::string parentPath = getParentPath(normalizedPath);
    if (!pathExists(parentPath)) {
        return false;
    }
    
    // Crear el directorio
    if (!directoryStructure.contains("directories")) {
        directoryStructure["directories"] = json::array();
    }
    
    json dirEntry;
    dirEntry["path"] = normalizedPath;
    dirEntry["owner"] = owner;
    
    auto now = std::chrono::system_clock::now();
    auto nowTime = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&nowTime), "%Y-%m-%d %H:%M:%S");
    dirEntry["created"] = ss.str();
    
    directoryStructure["directories"].push_back(dirEntry);
    saveMetadata();
    return true;
}

bool MetadataManager::createDirectoryRecursive(const std::string& path, const std::string& owner) {
    // Normalizar la ruta
    std::string normalizedPath = path;
    if (normalizedPath.length() > 1 && normalizedPath.back() == '/') {
        normalizedPath.pop_back();
    }
    
    // La raíz siempre existe
    if (normalizedPath.empty() || normalizedPath == "/") {
        return true;
    }
    
    // Si el directorio ya existe, no hacer nada
    if (pathExists(normalizedPath)) {
        return true;
    }
    
    // Crear el directorio padre recursivamente
    std::string parentPath = getParentPath(normalizedPath);
    if (!createDirectoryRecursive(parentPath, owner)) {
        return false;
    }
    
    // Crear este directorio
    return createDirectory(normalizedPath, owner);
}

bool MetadataManager::deleteDirectory(const std::string& path, const std::string& user) {
    // Implementación simplificada
    if (!directoryStructure.contains("directories")) {
        return false;
    }
    
    bool found = false;
    json newDirs = json::array();
    
    for (const auto& dir : directoryStructure["directories"]) {
        if (dir["path"] == path) {
            if (dir["owner"] != user && user != "admin") {
                return false;
            }
            found = true;
        } else {
            newDirs.push_back(dir);
        }
    }
    
    if (found) {
        directoryStructure["directories"] = newDirs;
        saveMetadata();
    }
    
    return found;
}

std::vector<FileInfo> MetadataManager::listFiles(const std::string& path, const std::string& user) {
    std::vector<FileInfo> files;
    
    // Normalizar la ruta
    std::string normalizedPath = path;
    if (normalizedPath.length() > 1 && normalizedPath.back() == '/') {
        normalizedPath.pop_back();
    }
    
    // Verificar si el directorio existe
    if (!pathExists(normalizedPath)) {
        return files;
    }
    
    // Listar archivos en este directorio
    for (const auto& [filename, metadata] : fileMetadata.items()) {
        std::string parentDir = getParentPath(filename);
        
        if (parentDir == normalizedPath && (metadata["owner"] == user || user == "admin")) {
            FileInfo info;
            info.name = getBaseName(filename);
            info.size = metadata["size"];
            info.owner = metadata["owner"];
            info.created = metadata["created"];
            files.push_back(info);
        }
    }
    
    // Listar subdirectorios
    if (directoryStructure.contains("directories")) {
        for (const auto& dir : directoryStructure["directories"]) {
            std::string dirPath = dir["path"];
            std::string parentDir = getParentPath(dirPath);
            
            if (parentDir == normalizedPath && (dir["owner"] == user || user == "admin")) {
                FileInfo info;
                info.name = getBaseName(dirPath) + "/";  // Añadir barra para indicar que es un directorio
                info.size = 0;  // Los directorios no tienen tamaño
                info.owner = dir["owner"];
                info.created = dir["created"];
                files.push_back(info);
            }
        }
    }
    
    return files;
}

void MetadataManager::saveMetadata() {
    json metadata;
    metadata["file_metadata"] = fileMetadata;
    metadata["block_locations"] = blockLocations;
    metadata["directory_structure"] = directoryStructure;
    
    std::ofstream file(metadataFile);
    if (file.is_open()) {
        file << metadata.dump(4);
        file.close();
    } else {
        std::cerr << "Error al guardar metadatos" << std::endl;
    }
}
void MetadataManager::loadMetadata() {
    try {
        std::ifstream file(metadataFile);
        if (file.is_open()) {
            json metadata = json::parse(file);
            fileMetadata = metadata["file_metadata"];
            blockLocations = metadata["block_locations"];
            directoryStructure = metadata["directory_structure"];
            file.close();
        } else {
            // Inicializar con valores por defecto
            fileMetadata = json::object();
            blockLocations = json::object();
            directoryStructure = {{"directories", json::array()}};
        }
    } catch (const std::exception& e) {
        std::cerr << "Error al cargar metadatos: " << e.what() << std::endl;
        // Inicializar con valores por defecto
        fileMetadata = json::object();
        blockLocations = json::object();
        directoryStructure = {{"directories", json::array()}};
    }
}

bool MetadataManager::pathExists(const std::string& path) {
    // Verificar si es la raíz
    if (path == "/" || path.empty()) {
        return true;
    }
    
    // Verificar si el directorio existe en la estructura
    if (!directoryStructure.contains("directories")) {
        return false;
    }
    
    for (const auto& dir : directoryStructure["directories"]) {
        if (dir["path"] == path) {
            return true;
        }
    }
    
    return false;
}
std::string MetadataManager::getParentPath(const std::string& path) {
    // Eliminar la barra final si existe
    std::string normalizedPath = path;
    if (normalizedPath.length() > 1 && normalizedPath.back() == '/') {
        normalizedPath.pop_back();
    }
    
    // Encontrar la última barra
    size_t lastSlash = normalizedPath.find_last_of('/');
    if (lastSlash == std::string::npos || lastSlash == 0) {
        return "/";  // El padre es la raíz
    }
    
    return normalizedPath.substr(0, lastSlash);
}
std::string MetadataManager::getBaseName(const std::string& path) {
    // Eliminar la barra final si existe
    std::string normalizedPath = path;
    if (normalizedPath.length() > 1 && normalizedPath.back() == '/') {
        normalizedPath.pop_back();
    }
    
    // Encontrar la última barra
    size_t lastSlash = normalizedPath.find_last_of('/');
    if (lastSlash == std::string::npos) {
        return normalizedPath;  // No hay barras, devolver el path completo
    }
    
    if (lastSlash == normalizedPath.length() - 1) {
        return "";  // Termina en barra, no hay nombre base
    }
    
    return normalizedPath.substr(lastSlash + 1);
}