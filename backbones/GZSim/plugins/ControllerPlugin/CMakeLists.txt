cmake_minimum_required(VERSION 3.22.1 FATAL_ERROR)

project(GZSimControllerPlugin)

find_package(ignition-cmake2 REQUIRED)

ign_find_package(ignition-plugin1 REQUIRED COMPONENTS register)
set(IGN_PLUGIN_VER ${ignition-plugin1_VERSION_MAJOR})

ign_find_package(ignition-gazebo6 REQUIRED)
set(IGN_GAZEBO_VER ${ignition-gazebo6_VERSION_MAJOR})

find_package(ignition-math6 REQUIRED COMPONENTS eigen3)
find_package(ignition-transport11 REQUIRED COMPONENTS log parameters)

# find_package(ignition-transport11 QUIET REQUIRED OPTIONAL_COMPONENTS log parameters)

# find_package(ignition-math6 REQUIRED)

message(STATUS "Ignition Math version: ${ignition-math6_VERSION}")
message(STATUS "Ignition Transport version: ${ignition-transport11_VERSION}")
message(STATUS "Eigen3 Target: $<TARGET_EXISTS:ignition-math6::ignition-math6-eigen3>")
message(STATUS "Log Target: $<TARGET_EXISTS:ignition-transport11::ignition-transport11-log>")
message(STATUS "Parameters Target: $<TARGET_EXISTS:ignition-transport11::ignition-transport11-parameters>")

include(FetchContent)

FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_MakeAvailable(json)

add_library(${PROJECT_NAME} SHARED ControllerPlugin.cpp)

set_property(TARGET 
    ${PROJECT_NAME} PROPERTY CXX_STANDARD 17)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ignition-plugin${IGN_PLUGIN_VER}::ignition-plugin${IGN_PLUGIN_VER}
    ignition-gazebo${IGN_GAZEBO_VER}::ignition-gazebo${IGN_GAZEBO_VER}
    nlohmann_json::nlohmann_json
)