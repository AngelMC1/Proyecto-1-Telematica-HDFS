#include "namenode.h"
#include <iostream>
#include <csignal>
NameNode* namenode = nullptr;
void signalHandler(int signal) {
    std::cout << "Señal recibida, apagando NameNode..." << std::endl;
    if (namenode) {
        namenode->stop();
    }
    exit(signal);
}
int main(int argc, char* argv[]) {
    // Registrar manejador de señales
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::string host = "localhost";
    int port = 9000;
    
    // Procesar argumentos
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        }
    }
    
    std::cout << "Iniciando NameNode en mensaje " << host << ":" << port << std::endl;
    
    namenode = new NameNode(host, port);
    namenode->start();
    
    delete namenode;
    return 0;
}