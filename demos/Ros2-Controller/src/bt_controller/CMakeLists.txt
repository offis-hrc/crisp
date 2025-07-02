cmake_minimum_required(VERSION 3.16)
project(behavior_tree_controller)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(ament_cmake REQUIRED)
find_package(behaviortree_ros2 REQUIRED)
find_package(btcpp_ros2_interfaces REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(control_msgs REQUIRED)
find_package(behavior_tree_moveit2_nodes REQUIRED)

find_package(nav_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)

set(THIS_PACKAGE_DEPS
    behaviortree_ros2
    std_msgs
    control_msgs
    std_srvs
    btcpp_ros2_interfaces
    behavior_tree_moveit2_nodes

    nav_msgs
    tf2
    tf2_ros
    tf2_geometry_msgs
)

######################################################
# Simple example showing how to use and customize the BtExecutionServer
add_executable(bt_executor 
    src/bt_executor.cpp
)

target_include_directories(bt_executor PRIVATE include)


# LINK HERE
# target_link_library(bt_executor PRIVATE behavior_tree_moveit2_nodes)


ament_target_dependencies(bt_executor ${THIS_PACKAGE_DEPS})



######################################################
# INSTALL

install(TARGETS
  bt_executor
  DESTINATION lib/${PROJECT_NAME}
  )

######################################################
# INSTALL plugins for other packages to load

######################################################
# INSTALL Behavior.xml's, ROS config and launch files

install(DIRECTORY
    config
    launch
    DESTINATION share/${PROJECT_NAME}/
    )


ament_export_dependencies(behaviortree_ros2 btcpp_ros2_interfaces)

ament_package()