#pragma once

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include <map>

#include "Backbone/Backbone.hpp"

#include "Pose.pb.h"
#include "Router.pb.h"

namespace Backbone {

typedef rocket::signal<void(RouterMessagePtr)> MujocoEventSignal;


class MuJoCoInterface : public Backbone {
public:

    MuJoCoInterface(std::shared_ptr<FileServer> fileServer) : Backbone(fileServer){};

    std::string getName() override {return "MuJoCo";}

    void initilize() override {

        is_interface = true;

        socket = std::make_unique<ix::WebSocketServer>(11532,"0.0.0.0");
        socket->setOnClientMessageCallback([this](std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
            // Route the message to the appropriate function based on its type
            if (msg->type == ix::WebSocketMessageType::Open) {
                onOpenMessage(connectionState, webSocket, msg);
            } else if (msg->type == ix::WebSocketMessageType::Message) {
                onTextMessage(connectionState, webSocket, msg);
            } else if (msg->type == ix::WebSocketMessageType::Close) {
                onCloseMessage(connectionState, webSocket, msg);
            }
        });

        std::cout << "Starting Mujoco on 11532" << std::endl;
        auto res = socket->listen();
        if (!res.first) {
            // Error handling
            std::cout << "Error listening" << std::endl;
            return;
        }

        this->endpointEvents["Scene/Get"].connect([this](RouterMessagePtr msg){this->onSceneMsg(msg);});
        
        this->endpointEvents["PoseArray/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage(msg);});
        this->endpointEvents["Hand/Right/Get"].connect([this](RouterMessagePtr msg){this->onRightHandMessage(msg);});
        this->endpointEvents["Hand/Left/Get"].connect([this](RouterMessagePtr msg){this->onLeftHandMessage(msg);});
        this->endpointEvents["Hand/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage(msg);});

        // this->endpointEvents["Hand/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage(msg);});

        socket->start();
    }

    void deinitilize() override {
    }

    bool isConnected()  override {
        return true;
    }

private:


    void onTextMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg){
        // std::cout << "Log [" << msg->str<<  "]"<<std::endl;
        RouterMessagePtr protobufMsg = std::make_shared<vrsim::msgs::Router>();
        if (!protobufMsg->ParseFromString(msg->str)) {
            std::cout << "Error reading message" << std::endl;
        }
        if (protobufMsg->endpoint() == "Log"){
            this->onLogMessage(protobufMsg);
        }
        auto iter = endpointEvents.find(protobufMsg->endpoint());
        if (iter != endpointEvents.end()){
            iter->second(protobufMsg);
        }
        // endpointEvents[protobufMsg->endpoint()](protobufMsg);

    
    }
    
    void onOpenMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg){
        std::cout << "[MuJoCo] connection established" << std::endl;
        // static bool was_send = false;
        // if (was_send){return;}
        // RouterMessagePtr message = std::make_shared<vrsim::msgs::Router>();;
        // message->set_endpoint("TestEndpoint");
        // message->set_data("asdasdasd");
        // std::string data;
        // message->SerializeToString(&data);
        // webSocket.sendBinary(data);
        // was_send = true;
    }
    

    void onCloseMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg){
        std::cout << "[MuJoCo] connection closed" << std::endl;
    }

    void onLogMessage(RouterMessagePtr msg){
        std::shared_ptr<Request> data = std::make_shared<Request>();
        data->ParseFromString(msg->data());
        std::cout << "[Mujoco Log] "<< data->ask() << std::endl;
    }

    // =========================
    // Outgoing
    // =========================

    // TODO Backbone functions can basicaly be ignored, as we already get the 
    // message in the correcty type, we can just use _socket->send() directly,
    // except for 
    void forwardMessage(RouterMessagePtr msg) {
        // std::cout << "Msg: " << msg->endpoint() << std::endl;
        m_manager->send(msg);
    }

    void onLeftHandMessage(RouterMessagePtr msg) {
        // std::shared_ptr<HandState> data = std::make_shared<HandState>();
        // data->ParseFromString(msg->data());
        // std::cout << "Left: " << data->pose().orientation().DebugString() << std::endl;

        // publishLeftHandUpdate(data);

        m_manager->send(msg);
    }

    void onRightHandMessage(RouterMessagePtr msg) {
        // std::shared_ptr<HandState> data = std::make_shared<HandState>();
        // data->ParseFromString(msg->data());
        // std::cout << "Right: " << data->pose().orientation().DebugString() << std::endl;
        // publishRightHandUpdate(data);
        m_manager->send(msg);
    }

    // void onPoseMsg(RouterMessagePtr msg) {
    //     // msg->set_endpoint("PoseArray/Get");
    //     m_manager->send(msg);
    // }

    void onSceneMsg(RouterMessagePtr msg) {
        // std::cout << "Received Scene msg" << std::endl;
        this->lastSceneSerializedData = msg->data();
        // msg->set_endpoint("Scene/Get");
        // std::cout << "Time " << socket_->timeStr();
        m_manager->send(msg);
        // std::shared_ptr<Scene> data = std::make_shared<Scene>();
        // data->ParseFromString(msg->data());
        // std::cout << "Scene:\n" << data->DebugString() << std::endl;
        // this->publishSceneUpdate(data);
        // // Circumvent scene message?
        // msg->SerializeToString(&this->lastSceneSerializedData);
        // // outMsg->set_data(this->lastSceneSerializedData);
        // // msg->set_endpoint("Scene/Get");
        // m_manager->send(msg);        
    }

    // Gets both Left and Right endpoints and just forwards them


    // =========================
    // Ingoing
    // =========================

    void userEnterVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
        
        std::string msgData;
        msg->set_ask(std::to_string(user->ID));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Enter");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }
    }

    // void clientCloseConnectionCallback(UserConfigPtr user) override {
    //     std::shared_ptr<Request> msg = std::make_shared<Request>();
    //     this->userExitVRCallback(user, msg);
    // };

    void userExitVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
        std::string msgData;
        msg->set_ask(std::to_string(user->ID));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Exit");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }

    }

    void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) override {        
        msg->set_userid(user->ID);

        std::string msgData;
        msg->SerializeToString(&msgData);
        
        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("Hand/Set");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);


        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }

    }    

    std::map<std::string,MujocoEventSignal> endpointEvents;
    MujocoEventSignal generelEvent;
    std::unique_ptr<ix::WebSocketServer> socket;

};
}