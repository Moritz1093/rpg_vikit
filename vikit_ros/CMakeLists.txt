cmake_minimum_required(VERSION 3.8)
project(vikit_ros)

# ROS2: header-only package with the parameter helper and the camera loader.
# output_helper (tf1/visualization markers) is not used by FAST-LIVO2 and is
# not built or installed.

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(vikit_common REQUIRED)

add_library(${PROJECT_NAME} INTERFACE)
target_include_directories(${PROJECT_NAME} INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(${PROJECT_NAME} INTERFACE
  rclcpp::rclcpp
  vikit_common::vikit_common)

install(FILES include/vikit/camera_loader.h include/vikit/params_helper.h
  DESTINATION include/vikit)
install(TARGETS ${PROJECT_NAME} EXPORT export_${PROJECT_NAME})

ament_export_targets(export_${PROJECT_NAME})
ament_export_include_directories(include)
ament_export_dependencies(rclcpp vikit_common)
ament_package()
