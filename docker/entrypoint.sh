#!/bin/bash

# Sets the script to exit immediately if any command exits with a non-zero status
set -e

# Automatically source the ROS 2 setup files in new shell sessions (useful for interactive sessions)
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc

# Do the same for the workspace setup file if it exists
if [ -f /ros_ws/install/setup.bash ]; then
  source /ros_ws/install/setup.bash
  echo "source /ros_ws/install/setup.bash" >> ~/.bashrc
fi


# Launch Unitree Lidar ROS2 node, POINT_LIO_ROS2 node, and RViz2
ros2 launch lidar_test launch.py config_file:=unilidar_l2.yaml

# Execute any command passed to the entrypoint script
exec "$@"