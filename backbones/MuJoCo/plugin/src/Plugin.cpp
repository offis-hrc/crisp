#include "Plugin.hpp"


#include <mujoco/mjdata.h>
#include <mujoco/mjmodel.h>
#include <mujoco/mjplugin.h>
#include <mujoco/mjtnum.h>
#include <mujoco/mjvisualize.h>
#include <mujoco/mujoco.h>

#include "Time.pb.h"

#include  <iostream>
#include <fstream>
#include <csignal>
#include <cstdlib>

namespace mujoco::plugin::sensor {

std::unique_ptr<WebsocketPlugin> WebsocketPlugin::Create(const mjModel* m, mjData* d, int instance){
    return std::make_unique<WebsocketPlugin>(m, d, instance);
}

void WebsocketPlugin::RegisterPlugin() {
    mjpPlugin plugin;
    mjp_defaultPlugin(&plugin);
    plugin.name = "mujoco.vrsim.websocket";
    plugin.capabilityflags |= mjPLUGIN_SENSOR;

    std::vector<const char*> attributes = {"url","port"};
    plugin.nattribute = attributes.size();
    plugin.attributes = attributes.data();
    plugin.nstate = +[](const mjModel* m, int instance) { return 0; };
    plugin.nsensordata = +[](const mjModel* m, int instance, int sensor_id) { return 1; };

    // Initialization callback.
    plugin.init = +[](const mjModel* m, mjData* d, int instance) {
        
        std::unique_ptr<WebsocketPlugin> ws = WebsocketPlugin::Create(m,d, instance);
    
        if (ws == nullptr) {
            return -1;
        }

        d->plugin_data[instance] = reinterpret_cast<uintptr_t>(ws.release());

        return 0;
    };

    // Destruction callback.
    plugin.destroy = +[](mjData* d, int instance) {
        delete reinterpret_cast<WebsocketPlugin*>(d->plugin_data[instance]);
        d->plugin_data[instance] = 0;
    };
    // Reset callback.
    plugin.reset = +[](const mjModel* m, mjtNum* plugin_state, void* plugin_data,
                        int instance) {
        auto* ws = reinterpret_cast<WebsocketPlugin*>(plugin_data);
        ws->Reset(m, instance);
    };

    // Compute callback.
    plugin.compute = +[](const mjModel* m, mjData* d, int instance, int capability_bit) {
            auto* ws =
                reinterpret_cast<WebsocketPlugin*>(d->plugin_data[instance]);
            ws->Compute(m, d, instance);
        };

    plugin.advance = +[](const mjModel* m, mjData* d, int instance) {
        auto* ws = reinterpret_cast<WebsocketPlugin*>(d->plugin_data[instance]);
        ws->Advance(m, d, instance);
    };
    // Register the plugin.
    mjp_registerPlugin(&plugin);

}

WebsocketPlugin::WebsocketPlugin(const mjModel* m, mjData* d, int instance){
    static int instant_count = 0;
    // std::cout << "I was started "<< instant_count +1<< " times" << std::endl;

    if (instant_count >= 1) {

        this->timestep = m->opt.timestep;

        int port =  std::stoi(mj_getPluginConfig(m, instance, "port"));
        std::string url = mj_getPluginConfig(m, instance, "url");

        socket = std::make_shared<websockets::Websocket>(d);
        // socket->setURL("192.168.2.34");
        socket->setPort(port);
        socket->setURL(url);
        socket->connect();

        // std::cout << "Scene Tree started" << std::endl;

        tree = std::make_shared<SceneTree>(m,d,socket);
        // std::cout << "Scene Tree done" << std::endl;

        editor = std::make_shared<SceneEditor>(m,d,socket,tree);

        // std::cout << "Scene Editor done" << std::endl;

        is_running = true;
        instant_count = 0;
        // std::cout << "Init done" << std::endl;
    }
    instant_count += 1;
}

// void WebsocketPlugin::onMessage(WebsocketsMessage msg){
//     socket.send(msg.data());
// }

void WebsocketPlugin::Reset(const mjModel* m, int instance) {
    this->startupWaitC = 0;
}

void WebsocketPlugin::Compute(const mjModel* m, mjData* d, int instance) {
}

void WebsocketPlugin::sendSceneMsg(const mjModel* m, mjData* d) {
    
    vrsim::msgs::Scene scene = tree->sceneMsg();    
    RouterMessagePtr outMsg = std::make_shared<Router>();
    std::string data;
    scene.SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Scene/Get");
    socket->send(outMsg);

    // Also send collision msg


}

void WebsocketPlugin::sendPoseMsg(const mjModel* m, mjData* d) {

    // std::cout << "Pose Message send (1)" << std::endl;

    vrsim::msgs::PoseArray poseArray = tree->poseMsg();  
    RouterMessagePtr outMsg = std::make_shared<Router>();
    std::string data;
    poseArray.SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("PoseArray/Get");
    socket->send(outMsg);

    // FIXME collisions currently broken

    // std::cout << "Pose Message send (2)" << std::endl;
    vrsim::msgs::CollisionArray startedMsg;
    vrsim::msgs::CollisionArray updatedMsg;
    vrsim::msgs::CollisionArray endedMsg;
    tree->collisionMsg(startedMsg,updatedMsg,endedMsg);

    data.clear();
    updatedMsg.SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Collision/Update");
    socket->send(outMsg);

    data.clear();
    startedMsg.SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Collision/Started");
    socket->send(outMsg);

    data.clear();
    endedMsg.SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Collision/Ended");
    socket->send(outMsg);

}

void WebsocketPlugin::Advance(const mjModel* m, mjData* d, int instance) {
    
    
    if (!is_running){return;}
    
    // if (startupWaitC < startupWaitT){
    //     startupWaitC += timestep;
    //     return;
    // }

    // std::cout << "1-";

    // maybe not each time?
    
    #ifdef PERFORMANCE_RECORDING
        auto now_t = std::chrono::high_resolution_clock::now();
        double simMilli = this->timestep * 1000;
        double duration_total = (double)std::chrono::duration_cast<std::chrono::microseconds>(now_t - lastUpdate).count();
        duration_total = duration_total/1000;
        lastUpdate = now_t;
        realtime_file << duration_total << "," << simMilli << "\n";
    #endif


    auto now = std::chrono::high_resolution_clock::now();

    mjtNum time = d->time;
    vrsim::msgs::Time msg;
    msg.set_time((uint64_t)(time * 1e+6));
    std::string data;
    // std::cout << "simtime: " << msg.time() << std::endl;
    msg.SerializeToString(&data);
    RouterMessagePtr outMsg = std::make_shared<Router>();
    outMsg->set_data(data);
    outMsg->set_endpoint("Time");
    socket->send(outMsg);

    // std::cout << "2-";

    auto t = std::chrono::duration_cast<std::chrono::microseconds>(now - lasthighFreqUpdate);
    if (t >= periodHighFreq){
        tree->update();
        socket->update();
        lasthighFreqUpdate = now;
    }

    // std::cout << "3-";

    t = std::chrono::duration_cast<std::chrono::microseconds>(now - lastSendScene);
    if (t >= periodScene){
        lastSendScene = now;
        this->sendSceneMsg(m,d);
        
        // // for some reason crashes when i remove it?    
        // editor->debug();
    
    }

    // std::cout << "4-";

    t = std::chrono::duration_cast<std::chrono::microseconds>(now - lastSendPose);
    if (t >= periodPose){
        lastSendPose = now;
        this->sendPoseMsg(m,d);
    }


    collisionAvgC += this->timestep;
    // if (false){
    if (collisionAvgC >= collisionAvgT){
        // std::cout << "1-";
        collisionAvgC = 0.0;
        vrsim::msgs::CollisionArray startedMsg;
        vrsim::msgs::CollisionArray updatedMsg;
        vrsim::msgs::CollisionArray endedMsg;
        tree->collisionAvgMsg(startedMsg,updatedMsg,endedMsg);

        std::string d1;
        updatedMsg.SerializeToString(&d1);
        outMsg->set_data(d1);
        outMsg->set_endpoint("CollisionAvg/Update");
        socket->send(outMsg);
        std::string d2;
        startedMsg.SerializeToString(&d2);
        outMsg->set_data(d2);
        outMsg->set_endpoint("CollisionAvg/Started");
        socket->send(outMsg);
        std::string d3;
        endedMsg.SerializeToString(&d3);
        outMsg->set_data(d3);
        outMsg->set_endpoint("CollisionAvg/Ended");
        socket->send(outMsg);
    }

    #ifdef PERFORMANCE_RECORDING
        double plugin_duration = (double)std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now() - now
        ).count();
        plugin_duration = plugin_duration/1000;
        plugintime_file << plugin_duration << "\n";
        plugintime_file.flush();
        realtime_file.flush();
    #endif

}

}