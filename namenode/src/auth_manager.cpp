#include "auth_manager.h"
#include <openssl/sha.h>
#include <sstream>
#include <iomanip>
AuthManager::AuthManager() {
    // Añadir usuario admin por defecto
    addUser("admin", "admin123");
}
bool AuthManager::authenticate(const std::string& username, const std::string& password) {
    if (users.find(username) == users.end()) {
        return false;
    }
    
    std::string hashedPassword = hashPassword(password);
    return users[username] == hashedPassword;
}
bool AuthManager::addUser(const std::string& username, const std::string& password) {
    if (username.empty() || password.empty()) {
        return false;
    }
    
    users[username] = hashPassword(password);
    return true;
}
bool AuthManager::removeUser(const std::string& username) {
    if (users.find(username) == users.end()) {
        return false;
    }
    
    users.erase(username);
    return true;
}
std::string AuthManager::hashPassword(const std::string& password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, password.c_str(), password.size());
    SHA256_Final(hash, &sha256);
    
    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    
    return ss.str();
}