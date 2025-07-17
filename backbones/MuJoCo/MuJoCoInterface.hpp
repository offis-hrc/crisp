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

        info("Starting server on 11532");
        auto res = socket->listen();
        if (!res.first) {
            // Error handling
            error("Error listening ");
            return;
        }

        this->endpointEvents["Scene/Get"].connect([this](RouterMessagePtr msg){this->onSceneMsg(msg);});
        this->endpointEvents["Scene/Change"].connect([this](RouterMessagePtr msg){this->forwardMessage<Request>(msg);});
        this->endpointEvents["PoseArray/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage<PoseArray>(msg);});
        this->endpointEvents["Hand/Right/Get"].connect([this](RouterMessagePtr msg){this->onRightHandMessage(msg);});
        this->endpointEvents["Hand/Left/Get"].connect([this](RouterMessagePtr msg){this->onLeftHandMessage(msg);});
        //this->endpointEvents["Hand/Get"].connect([this](RouterMessagePtr msg){this->forwardMessage<HandState>(msg);});
        this->endpointEvents["Time"].connect([this](RouterMessagePtr msg){this->forwardMessage<Time>(msg);});
        this->endpointEvents["Collision/Update"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["Collision/Started"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["Collision/Ended"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["CollisionAvg/Update"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["CollisionAvg/Started"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});
        this->endpointEvents["CollisionAvg/Ended"].connect([this](RouterMessagePtr msg){this->forwardMessage<CollisionArray>(msg);});

        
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
        RouterMessagePtr protobufMsg = std::make_shared<vrsim::msgs::Router>();
        if (!protobufMsg->ParseFromString(msg->str)) {
            warn("Error reading message");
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
        info("connection established");
        m_manager->engineConnectedEvent()();
    }
    

    void onCloseMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg){
        info("connection closed");
        m_manager->engineDisconnectedEvent()();
    }

    void onLogMessage(RouterMessagePtr msg){
        std::shared_ptr<Request> data = std::make_shared<Request>();
        data->ParseFromString(msg->data());
        info(data->ask());
    }

    // =========================
    // Outgoing
    // =========================

    // TODO Backbone functions can basicaly be ignored, as we already get the 
    // message in the correcty type, we can just use _socket->send() directly,
    // except for

    template <typename Msg>
    void forwardMessage(RouterMessagePtr msg) {
        std::shared_ptr<Msg> data = std::make_shared<Msg>();
        if (data->ParseFromString(msg->data())){
            this->send(data,msg->endpoint());
        }
        else {
            warn("Cant convert message on endpoint [" + msg->endpoint() +"] to [" + typeid(Msg).name() + "]");
        }
    }

    void onLeftHandMessage(RouterMessagePtr msg) {
        std::shared_ptr<HandState> data = std::make_shared<HandState>();
        if (data->ParseFromString(msg->data())){

            int clientid = -1;
            for (int i =0;i<client2repr.size();i++) {
                if (client2repr[i] == data->userid()) {
                    clientid = i;
                    break;
                }
            }
            //std::cout << "Getting Message on ID: " << data->userid() << " --> " << clientid<<std::endl;

            data->set_userid(clientid + 1);
            
            publishGenerelHandUpdate(data);
            publishLeftHandUpdate(data);
        }
    }

    void onRightHandMessage(RouterMessagePtr msg) {
        std::shared_ptr<HandState> data = std::make_shared<HandState>();
        if (data->ParseFromString(msg->data())){

            // Get actual client id
            int clientid = -1;
            for (int i =0;i<client2repr.size();i++) {
                if (client2repr[i] == data->userid()) {
                    clientid = i;
                    break;
                }
            }
            //std::cout << "Getting Message on ID: " << data->userid() << " --> " << clientid<<std::endl;

            data->set_userid(clientid + 1);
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

        int id = user->ID - 1;
        msg->set_ask(std::to_string(id));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Enter");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        if (id >= client2repr.size()){
            client2repr.reserve(id);
            while (client2repr.size() < (id + 1)){
                client2repr.push_back(-1);
            }
        }

        if (openReprs.empty()){
            std::cerr << "no controller representations open in simulation" << std::endl;
        }
        else if (user->interactionType == PARTICIPANT) {
            int repr = openReprs.back();
            info("User joined as Participant ["+std::to_string(repr)+"]");
            client2repr.at(id) = repr;
            openReprs.pop_back();
        }

        std::cout << "CLIENT REPR ";
        for (int i=0;i<client2repr.size();i++){
            std::cout << i << " - " <<client2repr[i]<< "|";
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
        int id = user->ID - 1;
        msg->set_ask(std::to_string(id));
        msg->SerializeToString(&msgData);

        RouterMessagePtr outMsg = std::make_shared<vrsim::msgs::Router>();;
        outMsg->set_endpoint("VR/Exit");
        outMsg->set_data(msgData);

        std::string outData;
        outMsg->SerializeToString(&outData);

        if (user->interactionType == PARTICIPANT && client2repr[id] >= 0) {
            openReprs.push_back(client2repr[id]);
            client2repr[id] = -1;
        }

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
        int id = user->ID - 1;
        if (id >= client2repr.size() || !user || !msg) {return;}
        if (client2repr.at(id) < 0){return;}

        msg->set_userid(client2repr.at(id) );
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
        int id = user->ID - 1;
        if (id >= client2repr.size() || !user || !msg) {return;}
        if (client2repr.at(id) < 0){return;}

        // append the user representation id to the message
        if (msg->model() == "vrsim"){
            std::string prefix =  "vrsim_" + std::to_string(client2repr.at(id)) + "_";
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