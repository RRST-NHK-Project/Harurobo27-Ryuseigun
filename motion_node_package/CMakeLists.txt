cmake_minimum_required(VERSION 3.8)
project(motion_node_package)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)

# 指令をまとめるノード（中央管制
add_executable(motion_node src/motion_node.cpp)
target_compile_features(motion_node PUBLIC cxx_std_17)
ament_target_dependencies(motion_node
  rclcpp
  std_msgs
)

# 射出ノード
add_executable(syasyutu_node src/syasyutu.cpp)
target_compile_features(syasyutu_node PUBLIC cxx_std_17)
ament_target_dependencies(syasyutu_node
  rclcpp
  std_msgs
  sensor_msgs
)

# サイコロノード
add_executable(saikoro_node src/saikoro.cpp)
target_compile_features(saikoro_node PUBLIC cxx_std_17)
ament_target_dependencies(saikoro_node
  rclcpp
  std_msgs
  sensor_msgs
)

# 回収ノード
add_executable(kaisyu_node src/kaisyu.cpp)
target_compile_features(kaisyu_node PUBLIC cxx_std_17)
ament_target_dependencies(kaisyu_node
  rclcpp
  std_msgs
  sensor_msgs
)

# 装填ノード

# 再配置ノード

# ここにノードを追加していく
install(TARGETS
  motion_node
  syasyutu_node
  saikoro_node
  kaisyu_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()