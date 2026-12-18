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

# Copy source files only after independent system dependencies are installed,
# so source edits do not invalidate the Livox SDK layer above.
COPY src /ros_ws/src

# Build the Livox ROS2 driver
RUN /bin/bash -lc "source /opt/ros/jazzy/setup.bash \
&& cd /ros_ws/src/livox_ros_driver2 \
&& ./build.sh jazzy"

# Build the ROS2 packages
RUN /bin/bash -lc "source /opt/ros/jazzy/setup.bash \
&& cd /ros_ws \
&& colcon build --base-paths src --build-base build --install-base install"

# Copy entrypoint script into container
COPY docker/entrypoint.sh /entrypoint.sh

# Fix windows line endings
RUN sed -i 's/\r$//' /entrypoint.sh

# Make the entrypoint script executable
RUN chmod +x /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]