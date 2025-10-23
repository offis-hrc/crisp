cmake_minimum_required(VERSION 3.16)
project(MJVRSimPlugin)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")


# set(COMPILE_WARNING_AS_ERROR OFF)
# add_compile_options(-Wno-error=pessimizing-move)

include(FetchContent)

# set(USE_ZLIB OFF CACHE INTERNAL "Enable zlib support")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(MUJOCO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MUJOCO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(MUJOCO_BUILD_PYTHON OFF CACHE BOOL "" FORCE)
set(MUJOCO_USE_VCPKG OFF CACHE BOOL "" FORCE)
set(MUJOCO_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)

# Fetch the MuJoCo library
# IMPORTANT the Tag must be the same as the mujoco version
FetchContent_Declare(
    mujoco
    GIT_REPOSITORY https://github.com/deepmind/mujoco.git
    GIT_TAG        3.3.2  
)

# Download and make available the MuJoCo dependency
FetchContent_MakeAvailable(mujoco)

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

set(protobuf_ABSL_PROVIDER "package" CACHE STRING "" FORCE)
set(protobuf_INSTALL OFF CACHE BOOL "" FORCE)

    add_subdirectory("third-party/protobuf")
    set(Protobuf_INCLUDE_DIR "${protobuf_SOURCE_DIR}/src" CACHE INTERNAL "")
    set(Protobuf_LIBRARY protobuf::libprotobuf CACHE INTERNAL "")

    # find_package(absl CONFIG REQUIRED)
    find_package(Protobuf REQUIRED)

endif()    
    
protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${msgs})
include_directories(${Protobuf_INCLUDE_DIRS})
include_directories(${CMAKE_CURRENT_BINARY_DIR})


# # -------------------------
# # Build OpenSSl
# # -------------------------

# set(OPENSSL_ROOT_DIR "C:/Program Files/OpenSSL-Win64" CACHE PATH "Path to the OpenSSL root directory")
# set(OPENSSL_INCLUDE_DIR "C:/Program Files/OpenSSL-Win64/include" CACHE PATH "Path to the OpenSSL root directory")

# find_package(OpenSSL REQUIRED)



add_subdirectory(third-party/TinyWebsockets)
# set_source_files_properties(
#     tiny_websockets_lib/src/websockets_endpoint.cpp
#     PROPERTIES COMPILE_FLAGS -Wno-error=pessimizing-move
# )

add_library(${PROJECT_NAME} SHARED)
# Link to MuJoCo's include directories
target_include_directories(${PROJECT_NAME} PRIVATE
  ${mujoco_SOURCE_DIR}
  ${mujoco_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/third-party/rocket
)
# set_property(TARGET ${PROJECT_NAME} PROPERTY COMPILE_WARNING_AS_ERROR OFF)

# set(MUJOCO_SENSOR_SRCS
#     src/Plugin.cpp
#     src/Registry.cpp
# )

file(GLOB MUJOCO_SENSOR_SRCS
    #  "*.hpp"
    "src/*.cpp"
    "src/*/*.cpp"
)

target_sources(${PROJECT_NAME} PRIVATE 
  ${MUJOCO_SENSOR_SRCS}
  ${PROTO_SRCS} 
  ${PROTO_HDRS}
)

target_include_directories(${PROJECT_NAME} PRIVATE 
  ${MUJOCO_SENSOR_INCLUDE}
  ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE 
  mujoco
	tiny_websockets_lib
  ${PROTOBUF_LIBRARY}
)


target_compile_options(
  ${PROJECT_NAME}
  PRIVATE ${AVX_COMPILE_OPTIONS}
          ${MUJOCO_MACOS_COMPILE_OPTIONS}
          ${EXTRA_COMPILE_OPTIONS}
          ${MUJOCO_CXX_FLAGS}
)

target_link_options(
  ${PROJECT_NAME}
  PRIVATE
  ${MUJOCO_MACOS_LINK_OPTIONS}
  ${EXTRA_LINK_OPTIONS}
)