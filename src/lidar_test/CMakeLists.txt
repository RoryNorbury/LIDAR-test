cmake_minimum_required(VERSION 3.8)
project(lidar_test)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

# add executables
add_executable(lidar_test src/main.cpp)

# lets ros know where to find the executables
install(TARGETS lidar_test
  DESTINATION lib/${PROJECT_NAME})

# add launch file(s) from launch directory
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
