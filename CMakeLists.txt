cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(Crisp)

# include to get IXWeboscket
include(FetchContent)


# Check for C++17 support
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

# set(USE_TLS 1)

# add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/FS>")

# ------------------------
# Check if build with catkin
# ------------------------

if(catkin_FOUND OR CATKIN_DEVEL_PREFIX OR CATKIN_BUILD_BINARY_PACKAGE)
    set(catkin_FOUND 1)
    find_package(catkin REQUIRED)
    catkin_package()
endif()

# -------------------------
# Prepare IXWebsocket
# -------------------------

FetchContent_Declare(
    IXWebSocket
    GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
    GIT_TAG        v11.4.4
    # DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    json 
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    # DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    argparse
    GIT_REPOSITORY https://github.com/p-ranav/argparse.git
    # DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(IXWebSocket json argparse)

# -------------------------
# Build Protobuf Messages
# -------------------------

set (msgs
    ${CMAKE_SOURCE_DIR}/messages/Time.proto
    ${CMAKE_SOURCE_DIR}/messages/Collision.proto
    ${CMAKE_SOURCE_DIR}/messages/Model.proto
    ${CMAKE_SOURCE_DIR}/messages/Pose.proto
    ${CMAKE_SOURCE_DIR}/messages/Quaternion.proto
    ${CMAKE_SOURCE_DIR}/messages/Router.proto
    ${CMAKE_SOURCE_DIR}/messages/Scene.proto
    ${CMAKE_SOURCE_DIR}/messages/Skeleton.proto
    ${CMAKE_SOURCE_DIR}/messages/Vector.proto
    ${CMAKE_SOURCE_DIR}/messages/Request.proto
    ${CMAKE_SOURCE_DIR}/messages/Config.proto
    ${CMAKE_SOURCE_DIR}/messages/File.proto
    ${CMAKE_SOURCE_DIR}/messages/HandState.proto
)


include(FindProtobuf)

find_package(Protobuf QUIET)

if (NOT Protobuf_FOUND)

    message("Building PROTOBUF from source")

    set(protobuf_USE_ABSL OFF CACHE BOOL "")
    # set(protobuf_ABSL_PROVIDER "package" CACHE STRING "" FORCE)
    set(protobuf_INSTALL OFF CACHE BOOL "" FORCE)

    add_subdirectory("third-party/protobuf")
    set(Protobuf_INCLUDE_DIR "${protobuf_SOURCE_DIR}/src" CACHE INTERNAL "")
    set(Protobuf_LIBRARY protobuf::libprotobuf CACHE INTERNAL "")

    # find_package(absl CONFIG)
    find_package(Protobuf REQUIRED)

    # include_directories(${absl_INCLUDE_DIRS})

endif()    
    
protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${msgs})
include_directories(${Protobuf_INCLUDE_DIRS})
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# set(PROTOC "protoc")
# set(PROTO_DIR "${CMAKE_SOURCE_DIR}/messages")
# set(GENERATED_DIR "${CMAKE_BINARY_DIR}")

# file(MAKE_DIRECTORY ${GENERATED_DIR})
# # execute_process(COMMAND "${PROTOC} --proto_path=${PROTO_DIR} --cpp_out=${GENERATED_DIR} ${PROTO_DIR}/*.proto")
# execute_process(
#     COMMAND ${PROTOC} --proto_path=${PROTO_DIR} --cpp_out=${GENERATED_DIR} ${PROTO_DIR}/*.proto
#     WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
#     RESULT_VARIABLE PROTOC_RESULT
#     OUTPUT_VARIABLE PROTOC_OUTPUT
#     ERROR_VARIABLE PROTOC_ERROR
# )

# file(GLOB PROTO_HDRS "${GENERATED_DIR}/*.pb.h")
# file(GLOB PROTO_SRCS "${GENERATED_DIR}/*.pb.cc")

# include_directories(${GENERATED_DIR})

# message("=================")

# set(${PROTOBUF_LIBRARY} libprotobuf)

# include(FindProtobuf)

# find_package(Protobuf QUIET)

# if (Protobuf_FOUND)
#     message("Protobuf library found")

#     protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${msgs})
#     include_directories(${Protobuf_INCLUDE_DIRS})
#     include_directories(${CMAKE_CURRENT_BINARY_DIR})

# else()

#     set(protobuf_BUILD_TESTS OFF CACHE INTERNAL "Doc String")
#     set(protobuf_BUILD_EXAMPLES OFF CACHE INTERNAL "Doc String")
#     set(protobuf_BUILD_PROTOC_BINARIES ON CACHE INTERNAL "Doc String")
#     set(protobuf_DISABLE_RTTI ON CACHE INTERNAL "Doc String")

#     message("Protobuf library not found")
#     FetchContent_Declare(
#         zlib
#         GIT_REPOSITORY https://github.com/madler/zlib.git
#     )

#     FetchContent_MakeAvailable(zlib)

#     FetchContent_Declare(
#         protobuf
#         GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
#         GIT_TAG        v25.1
#     )

#     FetchContent_MakeAvailable(protobuf)
#     FetchContent_GetProperties(Protobuf SOURCE_DIR Protobuf_SOURCE_DIR)
#     FetchContent_GetProperties(Protobuf INCLUDE_DIRS Protobuf_INCLUDE_DIRS)
#     include(${Protobuf_SOURCE_DIR}/cmake/protobuf-generate.cmake)

#     message("PROTOBUF FETCH CONTENT DONE: \n${Protobuf_LIBRARIES}\n${Protobuf_INCLUDE_DIRS}")

#     set(PROTOC "protoc")
#     set(PROTO_DIR "${CMAKE_SOURCE_DIR}/messages")
#     set(GENERATED_DIR "${CMAKE_BINARY_DIR}")

#     file(MAKE_DIRECTORY ${GENERATED_DIR})
#     # execute_process(COMMAND "${PROTOC} --proto_path=${PROTO_DIR} --cpp_out=${GENERATED_DIR} ${PROTO_DIR}/*.proto")
#     execute_process(
#         COMMAND ${PROTOC} --proto_path=${PROTO_DIR} --cpp_out=${GENERATED_DIR} ${PROTO_DIR}/*.proto
#         WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
#         RESULT_VARIABLE PROTOC_RESULT
#         OUTPUT_VARIABLE PROTOC_OUTPUT
#         ERROR_VARIABLE PROTOC_ERROR
#     )

#     file(GLOB PROTO_HDRS "${GENERATED_DIR}/*.pb.h")
#     file(GLOB PROTO_SRCS "${GENERATED_DIR}/*.pb.cc")

#     include_directories(${Protobuf_SOURCE_DIR}/third_party/abseil-cpp)
#     include_directories(${Protobuf_SOURCE_DIR}/src)

#     include_directories(${GENERATED_DIR})

#     set(PROTOBUF_LIBRARY protobuf::libprotobuf)

# endif()

# -------------------------
# Build Executable
# -------------------------

# file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/*/*.cpp")

file(GLOB PROJECT_SOURCES
    ${CMAKE_SOURCE_DIR}/src/Backbone/Backbone.cpp
    ${CMAKE_SOURCE_DIR}/src/Backbone/BackboneManager.cpp
    ${CMAKE_SOURCE_DIR}/src/Websocket/WebSocketWrapper.cpp
    ${CMAKE_SOURCE_DIR}/src/FileServer/FileServer.cpp
    ${CMAKE_SOURCE_DIR}/src/main.cpp
)

file(COPY        ${CMAKE_SOURCE_DIR}/models
     DESTINATION ${CMAKE_BINARY_DIR}
)


set(PROJECT_INCLUDE 
    # ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third-party/rocket
    )

include_directories(${PROJECT_INCLUDE})

add_executable(${PROJECT_NAME}
    ${CMAKE_SOURCE_DIR}/src/main.cpp
    
    ${PROJECT_SOURCES}
    ${PROTO_SRCS} 
    ${PROTO_HDRS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ixwebsocket
    nlohmann_json::nlohmann_json
    argparse
    ${PROTOBUF_LIBRARY}
)
target_link_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/_deps/protobuf-build)

# -------------------------
# Install Options
# -------------------------

option(BUILD_GAZEBO_CLASSIC "Build the Gazebo Classic Simulation Interface" OFF)
option(BUILD_MUJOCO "Build the MuJoCo Simulation Interface" ON)
option(BUILD_GZ_SIM "Build GZ Sim Interface" OFF)
option(BUILD_PYTHON "Build Python Interface" ON)
option(BUILD_RECORDER "Build Message Recorder" ON)
option(BUILD_VISUALIZER "Build Scene Viszualizer" OFF)



option(BUILD_ALL "Build all Simulation interfaces" OFF)
# if(NOT(BUILD_GAZEBO_CLASSIC OR BUILD_MUJOCO OR BUILD_GZ_SIM))
#     set(BUILD_ALL ON)
# endif()
# ---------------------------------
# Building the different Interfaces
# ---------------------------------
find_package(gazebo QUIET)

if(gazebo_FOUND AND (BUILD_GAZEBO_CLASSIC OR BUILD_ALL))

    add_subdirectory(backbones/GazeboClassic)
    add_definitions(-DGAZEBO_INSTALLED)
    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-GazeboClassic
    )
    
    add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GazeboClassic/plugins/ActorSkeletonPlugin)
    add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GazeboClassic/plugins/ControllerPlugin)
    add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GazeboClassic/plugins/BodyPlugin)
    add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GazeboClassic/plugins/PhysicsInterfacePlugin)
    add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GazeboClassic/plugins/WorldPluginPayloadPlugin)

    # list(APPEND CMAKE_CXX_FLAGS "${GAZEBO_CXX_FLAGS}")
endif()

if (BUILD_MUJOCO OR BUILD_ALL)
    add_subdirectory(backbones/MuJoCo)
    add_definitions(-DMUJOCO_INSTALLED)

    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-MuJoCo
    )

endif()


find_package(ignition-transport11 QUIET)

if (ignition-transport11_FOUND AND (BUILD_GZ_SIM OR BUILD_ALL))
    add_subdirectory(backbones/GZSim)
    add_definitions(-DGZSIM_INSTALLED)

    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-GZSim
        )
    
    # Problem with this approach. Build manualy and add its build path to 
    # add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GZSim/plugins/ControllerPlugin)
    # add_subdirectory(${CMAKE_SOURCE_DIR}/backbones/GZSim/plugins/CollisionSceneBroadcaster)

endif()

find_package(pybind11 QUIET)

if (pybind11_FOUND AND (BUILD_PYTHON OR BUILD_ALL))
# build mujoco

    # add_compile_definitions(PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF)

    add_subdirectory(backbones/PythonBinding)
    add_definitions(-DPYTHON_INSTALLED)

    target_compile_definitions(${PROJECT_NAME} PRIVATE PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF)
    # target_compile_definitions(Crisp-Python PRIVATE PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF)

    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-Python
    )
endif()


if (BUILD_RECORDER OR BUILD_ALL)
    add_subdirectory(backbones/Recorder)
    add_definitions(-DRECORDER_INSTALLED)

    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-Recorder
    )

endif()

if (BUILD_VISUALIZER OR BUILD_ALL)
# build mujoco
    message("BUILDING VISUALIZER")
    add_subdirectory(backbones/Visualizer)
    add_definitions(-DVISUALIZER_INSTALLED)

    target_link_libraries(
        ${PROJECT_NAME} PRIVATE 
        Crisp-Visualizer
    )

endif()

message("Build All ${BUILD_ALL}")
message("==========================================")
message("Build backbones: ")
    
    
if(gazebo_FOUND AND (BUILD_GAZEBO_CLASSIC OR BUILD_ALL))
    message("\tGazebo Classic Interface  [x]")
else()
    message("\tGazebo Classic Interface  [ ]")
endif()

if (ignition-transport11_FOUND AND (BUILD_GZ_SIM OR BUILD_ALL))
message("\tGZ Sim Interface\t  [x]")
else()
    message("\tGZ Sim Interface\t  [ ]")
endif()

if(BUILD_MUJOCO OR BUILD_ALL)
    message("\tMujoco Interface\t  [x]")
else()
    message("\tMujoco Interface\t  [ ]")
endif()

if(pybind11_FOUND AND (BUILD_PYTHON OR BUILD_ALL))
    message("\tPython Interface\t  [x]")
else()
    message("\tPython Interface\t  [ ]")
endif()

if(BUILD_RECORDER)
    message("\tRecorder        \t  [x]")
else()
    message("\tRecorder        \t  [ ]")
endif()

if(BUILD_VISUALIZER)
    message("\tVisualizer      \t  [x]")
else()
    message("\tVisualizer      \t  [ ]")
endif()



message("==========================================")

if(catkin_FOUND)
    include_directories(${catkin_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE
    ${catkin_LIBRARIES})
endif()

