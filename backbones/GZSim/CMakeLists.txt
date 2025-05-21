cmake_minimum_required(VERSION 3.11 FATAL_ERROR)

project(Crisp-GZSim)

include(FetchContent)

FetchContent_Declare(
    IXWebSocket
    GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
    GIT_TAG        v11.4.4
)

FetchContent_Declare(
    json 
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)

FetchContent_MakeAvailable(IXWebSocket json)


# -------------------------
# Build Protobuf Messages
# -------------------------

set (msgs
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

add_subdirectory("third-party/protobuf")

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${msgs})
include_directories(${Protobuf_INCLUDE_DIRS})
include_directories(${CMAKE_CURRENT_BINARY_DIR})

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
#     protobuf
#     GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
#     GIT_TAG        v25.1
#     )

#     FetchContent_MakeAvailable(Protobuf)
#     FetchContent_GetProperties(Protobuf SOURCE_DIR Protobuf_SOURCE_DIR)
#     FetchContent_GetProperties(Protobuf INCLUDE_DIRS Protobuf_INCLUDE_DIRS)
#     include(${Protobuf_SOURCE_DIR}/cmake/protobuf-generate.cmake)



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
# endif()

# -----------------------------------------

find_package(ignition-math6 REQUIRED)

find_package(ignition-transport11 QUIET REQUIRED OPTIONAL_COMPONENTS log parameters)
set(IGN_TRANSPORT_VER ${ignition-transport11_VERSION_MAJOR})

add_library(${PROJECT_NAME} INTERFACE)

target_include_directories(${PROJECT_NAME} INTERFACE 
    .
    ${GAZEBO_INCLUDE_DIRS} 
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

find_package(sdformat12 REQUIRED)

target_link_libraries(${PROJECT_NAME} INTERFACE
    ixwebsocket
    nlohmann_json::nlohmann_json
    ${PROTOBUF_LIBRARY}
    ${SDFormat_LIBRARIES}
    ignition-transport${IGN_TRANSPORT_VER}::core
)

file(COPY        ${CMAKE_CURRENT_SOURCE_DIR}/models
     DESTINATION ${CMAKE_BINARY_DIR}/interfaces/GZSim
)
