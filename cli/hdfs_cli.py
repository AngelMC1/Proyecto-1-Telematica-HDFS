#!/usr/bin/env python3
import os
import json
import socket
import argparse
import getpass
import hashlib
import sys
from datetime import datetime
class HDFSClient:
    def __init__(self, namenode_host='localhost', namenode_port=9001):
        self.namenode_host = namenode_host
        self.namenode_port = namenode_port
        self.user = None
        self.password = None
    
    def connect(self, user=None, password=None):
        """Establece conexión con el sistema HDFS"""
        if user is None:
            self.user = input("Usuario: ")
        else:
            self.user = user
            
        if password is None:
            self.password = getpass.getpass("Contraseña: ")
        else:
            self.password = password
    
    def send_command(self, command, args=None):
        """Envía un comando al NameNode"""
        
        print("self.user", self.user)
        print("self.password", self.password)
        print("self.namenode_host", self.namenode_host)
        print("self.namenode_port", self.namenode_port)
        print("command", command)
        print("args", args)

        if self.user is None or self.password is None:
            print("Error: Primero debe conectarse al sistema")
            return None
        
        try:
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client.connect((self.namenode_host, self.namenode_port))
            
            request = {
                'user': self.user,
                'password': self.password,
                'command': command,
                'args': args or []
            }

            print("request", request)
            
            client.send((json.dumps(request) + '\n').encode())
            response_data = client.recv(4096).decode()
            client.close()

            print("response_data", response_data)
            
            return json.loads(response_data)
        except Exception as e:
            print(f"Error al enviar comando: {e}")
            return None
    
    def put(self, local_path, hdfs_path=None):
        """Sube un archivo al sistema HDFS"""
        if not os.path.exists(local_path):
            print(f"Error: El archivo {local_path} no existe")
            return
        
        # Obtener tamaño del archivo
        file_size = os.path.getsize(local_path)

        # Si no se especifica ruta HDFS, usar el nombre del archivo local (sin ruta)
        if hdfs_path is None:
            hdfs_path = os.path.basename(local_path)
        
        # Solicitar al NameNode la asignación de bloques
        response = self.send_command('put', [hdfs_path, str(file_size)])
        
        if response is None or response['status'] != 'success':
            print(f"Error al preparar la subida: {response.get('message', 'Error desconocido')}")
            return
        
        # Obtener información de bloques
        block_size = response['block_size']
        blocks = response['blocks']
        
        # print(f"Subiendo archivo {hdfs_path} ({self.format_size(file_size)}) en {len(blocks)} bloques")
        # print("blocks y size", blocks, block_size)
        
        # Abrir el archivo local
        with open(local_path, 'rb') as f:
            for i, block_info in enumerate(blocks):
                block_id = block_info['block_id']
                datanodes = block_info['datanodes']
                
                if not datanodes:
                    print(f"Error: No hay DataNodes disponibles para el bloque {i}")
                    continue
                
                # Leer el bloque del archivo
                block_data = f.read(block_size)
                
                # Mostrar progreso
                progress = (i + 1) / len(blocks) * 100
                print(f"Subiendo bloque {i+1}/{len(blocks)} ({progress:.1f}%)...", end='\r')
                
                # Enviar el bloque a cada DataNode (replicación)
                success = False
                for datanode in datanodes:
                    if self.write_block_to_datanode(datanode, block_id, block_data):
                        success = True
                
                if not success:
                    print(f"\nError: No se pudo escribir el bloque {i} en ningún DataNode")
                    return
        
        print(f"\nArchivo {hdfs_path} subido correctamente")
    
    def write_block_to_datanode(self, datanode, block_id, block_data):
        """Escribe un bloque en un DataNode"""
        # print("write_block_to_datanode", datanode['host'], datanode['port'])
        try:
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client.connect((datanode['host'], datanode['port']))
            
            request = {
                'command': 'write_block',
                'block_id': block_id,
                'block_size': len(block_data)
            }

            print("antes de send", json.dumps(request).encode())
            
            client.send((json.dumps(request) + '\n').encode())
            
            # Esperar confirmación
            response_data = client.recv(4096).decode()

            print("response_data", response_data)

            response = json.loads(response_data)
            
            if response['status'] == 'ready':
                # Enviar datos del bloque
                client.sendall(block_data)
                
                # Recibir confirmación final
                final_response_data = client.recv(4096).decode()
                final_response = json.loads(final_response_data)
                
                if final_response['status'] != 'success':
                    print(f"Error al escribir bloque en DataNode: {final_response.get('message')}")
                    return False
                
                return True
            else:
                print(f"Error: DataNode no está listo para recibir datos")
                return False
                
        except Exception as e:
            print(f"Error al escribir bloque en DataNode: {e}")
            return False
        finally:
            client.close()
    
    def get(self, hdfs_path, local_path=None):
        """Descarga un archivo del sistema HDFS"""
        # Si no se especifica ruta local, usar el nombre del archivo
        if local_path is None:
            local_path = os.path.basename(hdfs_path)
        
        # Solicitar información del archivo al NameNode
        response = self.send_command('get', [hdfs_path])
        
        if response is None or response['status'] != 'success':
            print(f"Error al obtener archivo: {response.get('message', 'Error desconocido')}")
            return
        
        # Obtener información de bloques
        filesize = response['filesize']
        blocks = response['blocks']
        
        print(f"Descargando archivo {hdfs_path} ({self.format_size(filesize)}) en {len(blocks)} bloques")
        
        # Crear archivo local
        with open(local_path, 'wb') as f:
            for i, block_info in enumerate(blocks):
                block_id = block_info['block_id']
                datanodes = block_info['datanodes']
                
                if not datanodes:
                    print(f"Error: No hay DataNodes disponibles para el bloque {block_id}")
                    continue
                
                # Mostrar progreso
                progress = (i + 1) / len(blocks) * 100
                print(f"Descargando bloque {i+1}/{len(blocks)} ({progress:.1f}%)...", end='\r')
                
                # Intentar leer el bloque de cualquier DataNode disponible y escribirlo directamente al archivo
                success = False
                for datanode in datanodes:
                    if self.read_block_to_file(datanode, block_id, f):
                        success = True
                        break

                if not success:
                    print(f"\nError: No se pudo leer el bloque {block_id}")
                    return
        
        print(f"\nArchivo {hdfs_path} descargado correctamente como {local_path}")
    
    def read_block_to_file(self, datanode, block_id, file_handle):
        # print("En read_block_to_file", datanode, block_id)
        try:
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client.connect((datanode['host'], datanode['port']))
            
            request = {
                'command': 'read_block',
                'block_id': block_id
            }

            print("antes de send", json.dumps(request).encode())
            
            client.send((json.dumps(request) + '\n').encode())

            # Recibir confirmación y tamaño del bloque
            response_data = client.recv(4096).decode()

            print("response_data", response_data)
            
            response = json.loads(response_data)

            if response['status'] != 'ready':
                print(f"Error: DataNode no está listo para enviar datos")
                return None
            
            block_size = response['block_size']
            
            # Confirmar que estamos listos para recibir
            client.send((json.dumps({'status': 'ready'}) + '\n').encode())
            
            # Recibir datos y escribir directamente al archivo
            buffer_size = 1024 * 1024  # 1MB
            received = 0
            
            while received < block_size:
                data = client.recv(min(buffer_size, block_size - received))
                if not data: break
                file_handle.write(data)
                received += len(data)

            # Verificar que se recibió todo el bloque
            if received == block_size:
                return True
            else:
                print(f"Error: Solo se recibieron {received} de {block_size} bytes para el bloque {block_id}")
                return False
            
            return True
            
        except Exception as e:
            print(f"Error al leer bloque de DataNode: {e}")
            return False
        finally:
            client.close()

    def read_block_from_datanode(self, datanode, block_id):
        """Lee un bloque de un DataNode"""
        try:
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client.connect((datanode['host'], datanode['port']))
            
            request = {
                'command': 'read_block',
                'block_id': block_id
            }
            
            client.send((json.dumps(request) + '\n').encode())
            
            # Recibir confirmación y tamaño del bloque
            response_data = client.recv(4096).decode()
            response = json.loads(response_data)

            if response['status'] != 'ready':
                print(f"Error: DataNode no está listo para enviar datos")
                return None
            
            block_size = response['block_size']
            
            # Confirmar que estamos listos para recibir
            client.send((json.dumps({'status': 'ready'}) + '\n').encode())
            
            # Recibir datos del bloque
            block_data = b''
            received = 0
            
            while received < block_size:
                data = client.recv(min(4096, block_size - received))
                if not data:
                    break
                block_data += data
                received += len(data)
                print("received", received)
            return block_data
            
        except Exception as e:
            print(f"Error al leer bloque de DataNode: {e}")
            return None
        finally:
            client.close()
    
    def ls(self, path='/'):
        """Lista archivos en un directorio"""
        response = self.send_command('ls', [path])
        
        if response is None or response['status'] != 'success':
            print(f"Error al listar directorio: {response.get('message', 'Error desconocido')}")
            return
        
        files = response['files']
        
        if not files:
            print("No hay archivos")
            return
        
        print(f"{'Nombre':<30} {'Tamaño':<10} {'Propietario':<15} {'Fecha de creación'}")
        print("-" * 70)
        
        for file in files:
            size_str = self.format_size(file['size'])
            print(f"{file['name']:<30} {size_str:<10} {file['owner']:<15} {file['created']}")
    
    def format_size(self, size):
        """Formatea un tamaño en bytes a una representación legible"""
        size = int(size)
        for unit in ['B', 'KB', 'MB', 'GB']:
            if size < 1024:
                return f"{size:.2f}{unit}"
            size /= 1024
        return f"{size:.2f}TB"
    
    def mkdir(self, path):
        """Crea un directorio"""
        response = self.send_command('mkdir', [path])
        
        if response is None or response['status'] != 'success':
            print(f"Error al crear directorio: {response.get('message', 'Error desconocido')}")
            return
        
        print(response['message'])
    
    def rm(self, path):
        """Elimina un archivo"""
        response = self.send_command('rm', [path])
        
        if response is None or response['status'] != 'success':
            print(f"Error al eliminar archivo: {response.get('message', 'Error desconocido')}")
            return
        
        print(response['message'])
    
    def rmdir(self, path):
        """Elimina un directorio"""
        response = self.send_command('rmdir', [path])
        
        if response is None or response['status'] != 'success':
            print(f"Error al eliminar directorio: {response.get('message', 'Error desconocido')}")
            return
        
        print(response['message'])
def main():
    parser = argparse.ArgumentParser(description='Cliente HDFS')
    parser.add_argument('--namenode', default='localhost', help='Host del NameNode')
    parser.add_argument('--port', type=int, default=9000, help='Puerto del NameNode')
    parser.add_argument('--user', help='Nombre de usuario')
    parser.add_argument('--password', help='Contraseña')
    
    subparsers = parser.add_subparsers(dest='command', help='Comandos')
    
    # Comando put
    put_parser = subparsers.add_parser('put', help='Subir un archivo')
    put_parser.add_argument('local_path', help='Ruta del archivo local')
    put_parser.add_argument('hdfs_path', nargs='?', help='Ruta de destino en HDFS')
    
    # Comando get
    get_parser = subparsers.add_parser('get', help='Descargar un archivo')
    get_parser.add_argument('hdfs_path', help='Ruta del archivo en HDFS')
    get_parser.add_argument('local_path', nargs='?', help='Ruta donde guardar el archivo local')
    
    # Comando ls
    ls_parser = subparsers.add_parser('ls', help='Listar archivos')
    ls_parser.add_argument('path', nargs='?', default='/', help='Ruta del directorio')
    
    # Comando mkdir
    mkdir_parser = subparsers.add_parser('mkdir', help='Crear directorio')
    mkdir_parser.add_argument('path', help='Ruta del directorio a crear')
    
    # Comando rm
    rm_parser = subparsers.add_parser('rm', help='Eliminar archivo')
    rm_parser.add_argument('path', help='Ruta del archivo a eliminar')
    
    # Comando rmdir
    rmdir_parser = subparsers.add_parser('rmdir', help='Eliminar directorio')
    rmdir_parser.add_argument('path', help='Ruta del directorio a eliminar')
    
    args = parser.parse_args()
    
    client = HDFSClient(args.namenode, args.port)
    client.connect(args.user, args.password)
    
    if args.command == 'put':
        client.put(args.local_path, args.hdfs_path)
    elif args.command == 'get':
        client.get(args.hdfs_path, args.local_path)
    elif args.command == 'ls':
        client.ls(args.path)
    elif args.command == 'mkdir':
        client.mkdir(args.path)
    elif args.command == 'rm':
        client.rm(args.path)
    elif args.command == 'rmdir':
        client.rmdir(args.path)
    else:
        parser.print_help()
if __name__ == "__main__":
    main()