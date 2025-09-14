# Instalar dependencias
cd cli
pip install -r requirements.txt
# Usar el cliente
python hdfs_cli.py --user admin --password admin123 put archivo_local.txt
python hdfs_cli.py --user admin --password admin123 get archivo.txt
python hdfs_cli.py --user admin --password admin123 ls