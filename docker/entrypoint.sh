#!/bin/bash

# Sets the script to exit immediately if any command exits with a non-zero status
set -e

# Install livox_ros_driver package (needed for FAST_LIO_ROS2, but unused)
if [ ! -d /ros_ws/Livox-SDK2 ]; then
  git clone https://github.com/Livox-SDK/Livox-SDK2.git /ros_ws/Livox-SDK2
fi
cd ./Livox-SDK2/
mkdir -p build
cd build
cmake .. && make -j
make install

# Build the livox_ros_driver package
cd /ros_ws/src/livox_ros_driver2/
source /opt/ros/jazzy/setup.sh
./build.sh jazzy

# Go back to the root directory of the project
cd /ros_ws

# Source ROS 2 setup files
source /opt/ros/jazzy/setup.bash
# Automatically source the ROS 2 setup files in new shell sessions (useful for interactive sessions)
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc

# Build the package
colcon build --base-paths src --build-base build --install-base install

# Source the workspace setup file, if it exists
if [ -f /ros_ws/install/setup.bash ]; then
  source /ros_ws/install/setup.bash
  # Automatically source the workspace setup file in new shell sessions (useful for interactive sessions)
  echo "source /ros_ws/install/setup.bash" >> ~/.bashrc
fi

# Launch Unitree Lidar ROS2 node, FAST_LIO_ROS2 node, and RViz2
ros2 launch lidar_test launch.py config_file:=unilidar.yaml


# Execute the command passed to the entrypoint script
exec "$@"