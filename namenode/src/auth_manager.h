#ifndef AUTH_MANAGER_H
#define AUTH_MANAGER_H
#include <string>
#include <unordered_map>
class AuthManager {
public:
    AuthManager();
    
    bool authenticate(const std::string& username, const std::string& password);
    bool addUser(const std::string& username, const std::string& password);
    bool removeUser(const std::string& username);
    
private:
    std::unordered_map<std::string, std::string> users; // username -> hashed_password
    
    std::string hashPassword(const std::string& password);
};
#endif // AUTH_MANAGER_H