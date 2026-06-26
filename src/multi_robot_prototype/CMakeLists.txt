cmake_minimum_required(VERSION 3.8)
project(multi_robot_prototype)

# Default to C99
if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
endif()

# Default to C++14
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(behaviortree_ros2 REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav2_msgs REQUIRED)
find_package(irobot_create_msgs REQUIRED)
find_package(ament_index_cpp REQUIRED)

add_executable(multi_robot
        src/main.cpp
        src/navigate_to.cpp
        src/dock_action.cpp
        src/undock_action.cpp
        src/dock_status.cpp
        src/check_condition.cpp
        src/has_request.cpp
        src/has_receiver_location.cpp
        src/delivery_validated.cpp
        src/set_status.cpp
        src/robot_available.cpp
        src/notification.cpp
        src/localization.cpp
)

ament_target_dependencies(multi_robot
  rclcpp
  behaviortree_cpp
  behaviortree_ros2
  nav2_msgs
  irobot_create_msgs
  std_msgs
  ament_index_cpp
    geometry_msgs
)

target_include_directories(multi_robot PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)

install(TARGETS multi_robot
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY config
  DESTINATION share/${PROJECT_NAME}/config)

install(DIRECTORY include
  DESTINATION include)

ament_package()