package com.hdfs.datanode;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.*;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;
public class DataNode {
    private final String host;
    private final int port;
    private final String storageDir;
    private final String namenodeHost;
    private final int namenodePort;
    private final String datanodeId;
    private final BlockManager blockManager;
    private boolean running;
    private ServerSocket serverSocket;
    private final ExecutorService threadPool;
    private final ScheduledExecutorService scheduler;
    public DataNode(String host, int port, String storageDir, String namenodeHost, int namenodePort) {
        this.host = host;
        this.port = port;
        this.storageDir = storageDir;
        this.namenodeHost = namenodeHost;
        this.namenodePort = namenodePort;
        this.datanodeId = "dn_" + UUID.randomUUID().toString().substring(0, 8);
        this.blockManager = new BlockManager(storageDir);
        this.threadPool = Executors.newFixedThreadPool(10);
        this.scheduler = Executors.newScheduledThreadPool(1);
        
        // Crear directorio de almacenamiento si no existe
        File directory = new File(storageDir);
        if (!directory.exists()) {
            directory.mkdirs();
        }
    }
    public void start() {
        try {
            // Registrarse con el NameNode
            registerWithNamenode();
            
            // Iniciar servicio de heartbeat
            startHeartbeatService();
            
            // Iniciar servidor para recibir solicitudes
            serverSocket = new ServerSocket(port);
            running = true;
            
            System.out.println("DataNode iniciado en " + host + ":" + port + " con ID " + datanodeId);
            
            while (running) {
                try {
                    Socket clientSocket = serverSocket.accept();
                    threadPool.submit(() -> handleClient(clientSocket));
                } catch (IOException e) {
                    if (running) {
                        System.err.println("Error al aceptar conexión: " + e.getMessage());
                    }
                }
            }
        } catch (IOException e) {
            System.err.println("Error al iniciar DataNode: " + e.getMessage());
        } finally {
            shutdown();
        }
    }
    public void stop() {
        running = false;
        try {
            if (serverSocket != null && !serverSocket.isClosed()) {
                serverSocket.close();
            }
        } catch (IOException e) {
            System.err.println("Error al cerrar el socket: " + e.getMessage());
        }
        threadPool.shutdown();
        scheduler.shutdown();
    }
    private void registerWithNamenode() {
        System.err.println("registerWithNamenode!: " + namenodeHost + " " + namenodePort);
        try (Socket socket = new Socket(namenodeHost, namenodePort)) {
            JSONObject request = new JSONObject();
            request.put("user", "admin");
            request.put("password", "admin123");
            request.put("command", "register_datanode");
            
            JSONArray args = new JSONArray();
            args.put(datanodeId);
            args.put(host);
            args.put(port);
            request.put("args", args);

            System.out.println("Enviando Comando: " + request.toString());
            
            PrintWriter out = new PrintWriter(socket.getOutputStream(), true);
            out.println(request.toString());
            
            BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
            String responseStr = in.readLine();
            JSONObject response = new JSONObject(responseStr);

            System.out.println("Respuesta de NameNode: " + responseStr);
            
            if (response.getString("status").equals("success")) {
                System.out.println("Registrado correctamente con NameNode: " + response.getString("message"));
            } else {
                System.err.println("Error al registrarse con NameNode: " + response.getString("message"));
            }
        } catch (IOException e) {
            System.err.println("Error al conectar con NameNode: " + e.getMessage());
        }
    }
    private void startHeartbeatService() {
        scheduler.scheduleAtFixedRate(this::sendHeartbeat, 0, 10, TimeUnit.SECONDS);
    }
    private void sendHeartbeat() {
        // System.err.println("Enviando heartbeat!: " + namenodeHost + " " + namenodePort);
        try (Socket socket = new Socket(namenodeHost, namenodePort)) {
            long freeSpace = blockManager.getAvailableSpace();
            
            JSONObject request = new JSONObject();
            request.put("user", "admin");
            request.put("password", "admin123");
            request.put("command", "heartbeat");
            
            JSONArray args = new JSONArray();
            args.put(datanodeId);
            args.put(freeSpace);
            request.put("args", args);

            // System.out.println("Enviando heartbet: " + request.toString());
            
            PrintWriter out = new PrintWriter(socket.getOutputStream(), true);
            out.println(request.toString());
            
            BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
            String responseStr = in.readLine(); // Leer respuesta pero no hacemos nada con ella

            // System.out.println("Respuesta de heartbet: " + responseStr);
        } catch (IOException e) {
            System.err.println("Error al enviar heartbeat: " + e.getMessage());
        }
    }
    private void handleClient(Socket clientSocket) {
        try {
            BufferedReader in = new BufferedReader(new InputStreamReader(clientSocket.getInputStream()));
            String requestStr = in.readLine();

            System.err.println("Datos recibidos en DATANODE: " + requestStr);

            JSONObject request = new JSONObject(requestStr);
            
            String command = request.getString("command");
            JSONObject response;
            
            switch (command) {
                case "write_block":
                    response = handleWriteBlock(request, clientSocket);
                    break;
                case "read_block":
                    response = handleReadBlock(request, clientSocket);
                    break;
                case "delete_block":
                    response = handleDeleteBlock(request);
                    break;
                default:
                    response = new JSONObject();
                    response.put("status", "error");
                    response.put("message", "Comando desconocido");
            }
            
            PrintWriter out = new PrintWriter(clientSocket.getOutputStream(), true);
            out.println(response.toString());
        } catch (IOException e) {
            System.err.println("Error al manejar cliente: " + e.getMessage());
        } finally {
            try {
                clientSocket.close();
            } catch (IOException e) {
                System.err.println("Error al cerrar socket: " + e.getMessage());
            }
        }
    }
    private JSONObject handleWriteBlock(JSONObject request, Socket clientSocket) throws IOException {
        String blockId = request.getString("block_id");
        int blockSize = request.getInt("block_size");
        
        // Confirmar que estamos listos para recibir
        JSONObject readyResponse = new JSONObject();
        readyResponse.put("status", "ready");
        
        PrintWriter out = new PrintWriter(clientSocket.getOutputStream(), true);
        out.println(readyResponse.toString());
        
        // Recibir datos del bloque
        InputStream in = clientSocket.getInputStream();
        boolean success = blockManager.writeBlock(blockId, in, blockSize);
        
        JSONObject response = new JSONObject();
        if (success) {
            response.put("status", "success");
            response.put("message", "Bloque " + blockId + " escrito correctamente");
        } else {
            response.put("status", "error");
            response.put("message", "Error al escribir bloque " + blockId);
        }
        
        return response;
    }
    private JSONObject handleReadBlock(JSONObject request, Socket clientSocket) throws IOException {
        String blockId = request.getString("block_id");
        
        if (!blockManager.blockExists(blockId)) {
            JSONObject response = new JSONObject();
            response.put("status", "error");
            response.put("message", "Bloque " + blockId + " no encontrado");
            return response;
        }
        
        long blockSize = blockManager.getBlockSize(blockId);
        
        // Enviar confirmación de que tenemos el bloque
        JSONObject readyResponse = new JSONObject();
        readyResponse.put("status", "ready");
        readyResponse.put("block_size", blockSize);
        
        PrintWriter out = new PrintWriter(clientSocket.getOutputStream(), true);
        out.println(readyResponse.toString());
        
        // Esperar confirmación del cliente
        BufferedReader in = new BufferedReader(new InputStreamReader(clientSocket.getInputStream()));
        in.readLine();
        
        // Enviar datos del bloque
        OutputStream outputStream = clientSocket.getOutputStream();
        blockManager.readBlock(blockId, outputStream);
        
        JSONObject response = new JSONObject();
        response.put("status", "success");
        return response;
    }
    private JSONObject handleDeleteBlock(JSONObject request) {
        String blockId = request.getString("block_id");
        
        if (!blockManager.blockExists(blockId)) {
            JSONObject response = new JSONObject();
            response.put("status", "error");
            response.put("message", "Bloque " + blockId + " no encontrado");
            return response;
        }
        
        boolean success = blockManager.deleteBlock(blockId);
        
        JSONObject response = new JSONObject();
        if (success) {
            response.put("status", "success");
            response.put("message", "Bloque " + blockId + " eliminado correctamente");
        } else {
            response.put("status", "error");
            response.put("message", "Error al eliminar bloque " + blockId);
        }
        
        return response;
    }
    private void shutdown() {
        threadPool.shutdownNow();
        scheduler.shutdownNow();
    }
}