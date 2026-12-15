cmake_minimum_required(VERSION 3.5)
project(move_interfaces)

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(action_msgs REQUIRED)

# 根据 .action 文件生成 C++、Python 等语言的接口。
rosidl_generate_interfaces(${PROJECT_NAME}
  "action/Move.action"
  DEPENDENCIES action_msgs
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
