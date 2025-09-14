package com.hdfs.datanode;
import java.io.*;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
public class BlockManager {
    private final String storageDir;
    
    public BlockManager(String storageDir) {
        this.storageDir = storageDir;
    }

    // Método para sanitizar el ID del bloque (reemplazar / por _)
    private String sanitizeBlockId(String blockId) {
        return blockId.replace('/', '_').replace('\\', '_');
    }
    
    public boolean writeBlock(String blockId, InputStream inputStream, int blockSize) {
        // Sanitizar el ID del bloque
        String safeBlockId = sanitizeBlockId(blockId);
        File blockFile = new File(storageDir, safeBlockId);
        
        try (FileOutputStream outputStream = new FileOutputStream(blockFile)) {
            byte[] buffer = new byte[4096];
            int bytesRead;
            int totalBytesRead = 0;
            
            while (totalBytesRead < blockSize && (bytesRead = inputStream.read(buffer, 0, Math.min(buffer.length, blockSize - totalBytesRead))) != -1) {
                outputStream.write(buffer, 0, bytesRead);
                totalBytesRead += bytesRead;
            }
            
            return totalBytesRead == blockSize;
        } catch (IOException e) {
            System.err.println("Error al escribir bloque " + safeBlockId + ": " + e.getMessage());
            
            // Si hay error, eliminar el archivo parcial
            blockFile.delete();
            return false;
        }
    }
    
    public void readBlock(String blockId, OutputStream outputStream) throws IOException {
        // Sanitizar el ID del bloque
        String safeBlockId = sanitizeBlockId(blockId);
        File blockFile = new File(storageDir, safeBlockId);
        
        try (FileInputStream inputStream = new FileInputStream(blockFile)) {
            byte[] buffer = new byte[4096];
            int bytesRead;
            
            while ((bytesRead = inputStream.read(buffer)) != -1) {
                outputStream.write(buffer, 0, bytesRead);
            }
        }
    }
    
    public boolean blockExists(String blockId) {
        // Sanitizar el ID del bloque
        String safeBlockId = sanitizeBlockId(blockId);
        File blockFile = new File(storageDir, safeBlockId);
        return blockFile.exists();
    }
    
    public long getBlockSize(String blockId) {
        // Sanitizar el ID del bloque
        String safeBlockId = sanitizeBlockId(blockId);
        File blockFile = new File(storageDir, safeBlockId);
        return blockFile.length();
    }
    
    public boolean deleteBlock(String blockId) {
        // Sanitizar el ID del bloque
        String safeBlockId = sanitizeBlockId(blockId);
        File blockFile = new File(storageDir, safeBlockId);
        return blockFile.delete();
    }
    
    public long getAvailableSpace() {
        try {
            Path path = Paths.get(storageDir);
            return Files.getFileStore(path).getUsableSpace();
        } catch (IOException e) {
            System.err.println("Error al obtener espacio disponible: " + e.getMessage());
            return 100L * 1024 * 1024 * 1024; // 100GB por defecto
        }
    }
}