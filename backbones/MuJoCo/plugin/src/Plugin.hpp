#pragma once

#include <mujoco/mjdata.h>
#include <mujoco/mjmodel.h>
#include <mujoco/mjtnum.h>
#include <mujoco/mjvisualize.h>

#include <memory>
#include <chrono>
#include <string>

#include "SceneTree/SceneTree.hpp"
#include "Socket/Socket.hpp"
#include "RuntimeEdit/Editor.hpp"


// #define PERFORMANCE_RECORDING
#include <fstream>

// #include "IXWrapper.hpp"

// #include <tiny_websockets/client.hpp>
// #include <tiny_websockets/server.hpp>
// using namespace websockets;


namespace mujoco::plugin::sensor {

class WebsocketPlugin {
public: 
    WebsocketPlugin(const mjModel* m, mjData* d, int instance);
    static std::unique_ptr<WebsocketPlugin> Create(const mjModel* m, mjData* d, int instance);
    // static WebsocketPlugin*Create(const mjModel* m, mjData* d, int instance);


    void Reset(const mjModel* m, int instance);
    void Compute(const mjModel* m, mjData* d, int instance);
    void Advance(const mjModel* m, mjData* d, int instance);
    static void RegisterPlugin();

private:

    bool is_running = false;

    std::shared_ptr<websockets::Websocket> socket;

    std::shared_ptr<SceneEditor> editor;

    std::shared_ptr<SceneTree> tree;
    // Handle sending relevant Plugin data
    
    double startupWaitT = 5;
    double startupWaitC = 0.0;
    double timestep = 0.002;

    #ifdef PERFORMANCE_RECORDING
        std::chrono::time_point<std::chrono::system_clock> lastUpdate = std::chrono::high_resolution_clock::now();
        std::ofstream realtime_file = std::ofstream("/root/workdir/realtime.txt");
        std::ofstream plugintime_file = std::ofstream("/root/workdir/plugintime.txt");
    #endif

    std::chrono::time_point<std::chrono::system_clock> lastSendScene = std::chrono::high_resolution_clock::now();
    std::chrono::microseconds periodScene = std::chrono::microseconds(1000000);
    void sendSceneMsg(const mjModel* m, mjData* d);

    std::chrono::time_point<std::chrono::system_clock> 
    
    lastSendPose = std::chrono::high_resolution_clock::now();
    std::chrono::microseconds periodPose = std::chrono::microseconds(15000);
    void sendPoseMsg(const mjModel* m, mjData* d);

    std::chrono::time_point<std::chrono::system_clock> lasthighFreqUpdate = std::chrono::high_resolution_clock::now();
    std::chrono::microseconds periodHighFreq = std::chrono::microseconds(15000); // ~100Hz


    double collisionAvgT = .5;
    double collisionAvgC = 0.0;

};

}