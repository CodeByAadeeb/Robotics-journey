cmake_minimum_required(VERSION 3.8)
project(my_robot_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(yolov8_msgs REQUIRED)

add_executable(my_robot_control_node src/control.cpp)
ament_target_dependencies(my_robot_control_node rclcpp sensor_msgs geometry_msgs yolov8_msgs)
install(TARGETS
  my_robot_control_node
  DESTINATION lib/${PROJECT_NAME}/
)

ament_package()
