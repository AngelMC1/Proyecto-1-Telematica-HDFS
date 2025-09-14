package com.hdfs.datanode;
public class Main {
    public static void main(String[] args) {
        String host = "localhost";
        int port = 50000;
        String storageDir = "./storage";
        String namenodeHost = "localhost";
        int namenodePort = 9000;
        
        // Procesar argumentos
        for (int i = 0; i < args.length; i++) {
            switch (args[i]) {
                case "--host":
                    if (i + 1 < args.length) host = args[++i];
                    break;
                case "--port":
                    if (i + 1 < args.length) port = Integer.parseInt(args[++i]);
                    break;
                case "--storage":
                    if (i + 1 < args.length) storageDir = args[++i];
                    break;
                case "--namenode-host":
                    if (i + 1 < args.length) namenodeHost = args[++i];
                    break;
                case "--namenode-port":
                    if (i + 1 < args.length) namenodePort = Integer.parseInt(args[++i]);
                    break;
            }
        }
        
        DataNode dataNode = new DataNode(host, port, storageDir, namenodeHost, namenodePort);
        
        // Agregar shutdown hook
        Runtime.getRuntime().addShutdownHook(new Thread(dataNode::stop));
        
        dataNode.start();
    }
}