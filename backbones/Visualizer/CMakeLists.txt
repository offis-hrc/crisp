cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(Crisp-Visualizer)

FetchContent_Declare(
    IXWebSocket
    GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
    GIT_TAG        v11.4.4
)

FetchContent_Declare(
    json 
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE

)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE) # don't build the supplied examples
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE) # don't build the supplied example games


FetchContent_Declare(
    raylib
    GIT_REPOSITORY "https://github.com/raysan5/raylib.git"
    GIT_TAG "master"
    GIT_PROGRESS TRUE
)

FetchContent_Declare(
    raygui
    GIT_REPOSITORY "https://github.com/raysan5/raygui.git"
    GIT_TAG "master"
    GIT_PROGRESS TRUE
)


FetchContent_MakeAvailable(IXWebSocket json raylib raygui)


# -------------------------
# Build Protobuf Messages
# -------------------------

set (msgs
    ${CMAKE_SOURCE_DIR}/messages/Time.proto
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

set(GENERATED_DIR "${CMAKE_BINARY_DIR}")
include_directories(${GENERATED_DIR})


add_library(${PROJECT_NAME} INTERFACE
)

target_include_directories(${PROJECT_NAME} INTERFACE 
    .
    ${CMAKE_SOURCE_DIR}/src
    ${Protobuf_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} INTERFACE
    ixwebsocket
    nlohmann_json::nlohmann_json
    raylib
    ${PROTOBUF_LIBRARY}
)
# target_link_directories(${PROJECT_NAME} INTERFACE ${CMAKE_BINARY_DIR}/_deps/protobuf-build)
target_include_directories(${PROJECT_NAME} INTERFACE ${CMAKE_BINARY_DIR}/_deps/raygui-src/src)
message("DIR: ${CMAKE_BINARY_DIR}/_deps/raygui-src/src")