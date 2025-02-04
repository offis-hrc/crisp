cmake_minimum_required(VERSION 2.8 FATAL_ERROR)

find_package(gazebo REQUIRED)
include_directories(${GAZEBO_INCLUDE_DIRS})
link_directories(${GAZEBO_LIBRARY_DIRS})
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${GAZEBO_CXX_FLAGS}")

add_library(GazeboClassicActorSkeletonPlugin SHARED ActorSkeletonPlugin.cpp)
target_link_libraries(GazeboClassicActorSkeletonPlugin ${GAZEBO_LIBRARIES})
