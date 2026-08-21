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

# Copy entrypoint script into container
COPY docker/entrypoint.sh /entrypoint.sh

# Fix windows line endings
RUN sed -i 's/\r$//' /entrypoint.sh

# Make the entrypoint script executable
RUN chmod +x /entrypoint.sh

# Dev image, source files are mounted from the host machine
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]