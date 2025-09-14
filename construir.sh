docker-compose up --build
docker ps
cd cli
python hdfs_cli.py --namenode localhost --port 9000 --user admin --password admin123 ls

docker logs hdfs_namenode

docker logs hdfs_datanode1

docker exec -it hdfs_namenode bash

docker exec -it hdfs_datanode1 sh

docker-compose down

docker-compose restart namenode