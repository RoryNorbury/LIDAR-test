# Base image
FROM osrf/ros:jazzy-desktop-full

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    && rm -rf /var/lib/apt/lists/*

# Set the working directory and add the source folder
WORKDIR /ros_ws
RUN mkdir -p /ros_ws/src

# Source and install Livox driver
RUN git clone https://github.com/Livox-SDK/Livox-SDK2.git /ros_ws/Livox-SDK2 \
&& cd /ros_ws/Livox-SDK2 \
&& mkdir -p build && cd build \
&& cmake .. && make -j"$(nproc)" && make install

# Copy and build Livox separately so changes to other ROS packages do not
# invalidate this driver build layer.
COPY src/livox_ros_driver2 /ros_ws/src/livox_ros_driver2

# Build the Livox ROS2 driver
RUN /bin/bash -lc "source /opt/ros/jazzy/setup.bash \
&& cd /ros_ws/src/livox_ros_driver2 \
&& ./build.sh jazzy"

# Copy the remaining packages after the Livox build layer.
COPY src/point_lio_ros2 /ros_ws/src/point_lio_ros2
COPY src/lidar_test /ros_ws/src/lidar_test
COPY src/unitree_lidar_ros2 /ros_ws/src/unitree_lidar_ros2
COPY src/unitree_lidar_sdk /ros_ws/src/unitree_lidar_sdk

# Build remaining ROS2 packages, using the already-built Livox package.
RUN /bin/bash -lc "source /opt/ros/jazzy/setup.bash \
&& source /ros_ws/install/setup.bash \
&& cd /ros_ws \
&& colcon build --base-paths src --build-base build --install-base install --packages-skip livox_ros_driver2"

# Copy entrypoint script into container
COPY docker/entrypoint.sh /entrypoint.sh

# Fix windows line endings
RUN sed -i 's/\r$//' /entrypoint.sh

# Make the entrypoint script executable
RUN chmod +x /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]