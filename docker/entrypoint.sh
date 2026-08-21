#!/bin/bash

# Sets the script to exit immediately if any command exits with a non-zero status
set -e

# Source ROS 2 setup files
source /opt/ros/jazzy/setup.bash
# Automatically source the ROS 2 setup files in new shell sessions (useful for interactive sessions)
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc

# Build the package
# colcon build --base-paths src --build-base build --install-base install

# Source the workspace setup file, if it exists
if [ -f /app/install/setup.bash ]; then
  source /app/install/setup.bash
fi

# Execute the command passed to the entrypoint script
exec "$@"