#pragma once

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"

#include <map>

#include "Crisp/Backbone/Backbone.hpp"

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Collision.pb.h"
#include "Time.pb.h"

namespace Backbone {

typedef rocket::signal<void(RouterMessagePtr)> MujocoEventSignal;


class MuJoCoInterface : public BaseBackbone {
public:

    MuJoCoInterface(std::shared_ptr<FileServer> fileServer) : BaseBackbone(fileServer){};

    std::string getName() override {return "MuJoCo";}

    void initilize() override {

        is_physics_engine = true;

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
            std::cout << "Error listening " << res.second << std::endl;
            return;
        }

        this->endpointEvents["Scene/Get"].connect([this](RouterMessagePtr msg){this->onSceneMsg(msg);});
        this->endpointEvents["Scene/Change"].connect([this](RouterMessagePtr msg){this->forwardMessage<Request>(msg);});
        this->endpointEvents["PoseArray/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage<PoseArray>(msg);});
        this->endpointEvents["Hand/Right/Get"].connect([this](RouterMessagePtr msg){this->onRightHandMessage(msg);});
        this->endpointEvents["Hand/Left/Get"].connect([this](RouterMessagePtr msg){this->onLeftHandMessage(msg);});
        this->endpointEvents["Hand/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage<HandState>(msg);});
        this->endpointEvents["Collision/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["Time"].connect([this](RouterMessagePtr msg){this->forwardMessage<Time>(msg);});

        
        InternalModifieCallback sceneChange = [&] (const std::string& endpoint, MsgPtr msg) {
            if (!msg) {return;}
            this->onChangeScene(nullptr, std::static_pointer_cast<Request>(msg));
            return;
        };
        m_manager->connectInternal(this->getID(),"Scene/Change",sceneChange);

        // this->endpointEvents["Collision/Change"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});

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
        m_manager->engineConnectedEvent()();
    }
    

    void onCloseMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg){
        std::cout << "[MuJoCo] connection closed" << std::endl;
        m_manager->engineDisconnectedEvent()();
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

    template <typename Msg>
    void forwardMessage(RouterMessagePtr msg) {
        // std::cout << "Msg: " << msg->endpoint() << std::endl;
        std::shared_ptr<Msg> data = std::make_shared<Msg>();
        if (data->ParseFromString(msg->data())){
            this->send(data,msg->endpoint());
        }
        else {
            std::cerr << "Cant convert message on endpoint [" << msg->endpoint() << "] to [" << typeid(Msg).name() << "]" << std::endl;
        }
    }

    void onLeftHandMessage(RouterMessagePtr msg) {
        std::shared_ptr<HandState> data = std::make_shared<HandState>();
        if (data->ParseFromString(msg->data())){
            publishGenerelHandUpdate(data);
            publishLeftHandUpdate(data);
        }
    }

    void onRightHandMessage(RouterMessagePtr msg) {
        std::shared_ptr<HandState> data = std::make_shared<HandState>();
        if (data->ParseFromString(msg->data())){
            publishGenerelHandUpdate(data);
            publishRightHandUpdate(data);
        }
    }

    // void onPoseMsg(RouterMessagePtr msg) {
    //     // msg->set_endpoint("PoseArray/Get");
    //     m_manager->send(msg);
    // }

    void onSceneMsg(RouterMessagePtr msg) {
        std::shared_ptr<Scene> data = std::make_shared<Scene>();
        data->ParseFromString(msg->data());
        this->publishSceneUpdate(data); 
    }

    // Gets both Left and Right endpoints and just forwards them


    // =========================
    // Ingoing
    // =========================

    void userEnterVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
        if (!user || user->inVR) {return;}
        std::string msgData;
        msg->set_ask(std::to_string(user->ID));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Enter");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        if (user->ID >= client2repr.size()){
            std::cout << "resize client2repr" << std::endl;
            client2repr.reserve(user->ID);
            while (client2repr.size() < (user->ID + 1)){
                client2repr.push_back(-1);
            }
        }

        std::cout << client2repr.size() << " - " << user->ID << std::endl;

        if (openReprs.empty()){
            std::cerr << "no controller representations open in simulation" << std::endl;
        }
        else if (user->interactionType == PARTICIPANT) {
            int repr = openReprs.back();
            std::cout << "joined as Participant " << repr << std::endl;
            client2repr.at(user->ID) = repr;
            openReprs.pop_back();
        }

        std::cout << "Client2Rep\n\t";
        for (auto i : client2repr){
            std::cout << i << ", ";
        }
        std::cout << std::endl;

        std::cout << "openReprs\n\t";
        for (auto i : openReprs){
            std::cout << i << ", ";
        }
        std::cout << std::endl;

        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }

        user->inVR = true;
        user->active = true;
    }

    void userExitVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
        if (!user || !user->inVR){return;}
        std::string msgData;
        msg->set_ask(std::to_string(user->ID));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Exit");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        if (user->interactionType == PARTICIPANT && client2repr[user->ID] >= 0) {
            openReprs.push_back(client2repr[user->ID]);
            client2repr[user->ID] = -1;
        }

        std::cout << "Client2Rep\n\t";
        for (auto i : client2repr){
            std::cout << i << ", ";
        }
        std::cout << std::endl;

        std::cout << "openReprs\n\t";
        for (auto i : openReprs){
            std::cout << i << ", ";
        }
        std::cout << std::endl;

        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }

        user->inVR = false;
        user->active = false;

    }

    void onChangeScene(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();
        std::string msgData;
        msg->SerializeToString(&msgData);
        outMsg->set_endpoint("Scene/Change");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);


        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }        
    }

    void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) override {        
        
        // doesnt have hands
        // std::cout << "Hand" << user->ID << "  " << client2repr.size() << std::endl;
        if (user->ID >= client2repr.size() || !user || !msg) {return;}
        if (client2repr.at(user->ID) < 0){return;}

        msg->set_userid(client2repr.at(user->ID) );
        std::string msgData;
        msg->SerializeToString(&msgData);
        
        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();
        outMsg->set_endpoint("Hand/Set");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);


        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }
    }    

    void setSkeletonPose(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) override {
        // vrsim as mopdel name signifies that it is from a controller or body representation
        // std::cout << "Skel" << user->ID << "  " << client2repr.size() << (user->ID > client2repr.size()) << std::endl;
        if (user->ID >= client2repr.size() || !user || !msg) {return;}
        if (client2repr.at(user->ID) < 0){return;}

        // append the user representation id to the message
        if (msg->model() == "vrsim"){
            std::string prefix =  "vrsim_" + std::to_string(client2repr.at(user->ID)) + "_";
            for (int i=0;i<msg->bones_size(); i++){
                msg->mutable_bones(i)->set_name(prefix + msg->bones(i).name());
            }
        }
        
        
        std::string msgData,outData;
        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();
        
        msg->SerializeToString(&msgData);
        outMsg->set_endpoint("Skeleton/Set");
        outMsg->set_data(msgData);
        
        outMsg->SerializeToString(&outData);
        for (auto s : socket->getClients()){
            s->sendBinary(outData);
        }
        // std::cout << msg->DebugString() << std::endl;
    }

    // encodes the client id to the representing body
    // clients can be spectators so the client id doesnt correlate with the repr
    
    int maxRepr = 5;
    std::vector<int> openReprs = {4,3,2,1,0};
    std::vector<int> client2repr;

    std::map<std::string,MujocoEventSignal> endpointEvents;
    MujocoEventSignal generelEvent;
    std::unique_ptr<ix::WebSocketServer> socket;

};
}