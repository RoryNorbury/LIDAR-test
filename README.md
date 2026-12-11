# Instructions
To run container, simply run `./up.sh` script or `docker compose -f docker/docker-compose.yml up`

LiDAR may not publish data on first startup, I found you can fix this by stopping the running nodes (/unitree_lidar_ros2_node, /laser_mapping and /rviz) and running the lidar example in the unitree_lidar_sdk package:
```
./src/unitree_lidar_sdk/bin/example_lidar_serial
```