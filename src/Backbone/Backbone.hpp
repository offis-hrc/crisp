#pragma once

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include "FileServer/FileServer.hpp"

#include <google/protobuf/any.h>
#include <google/protobuf/util/json_util.h> 
#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "HandState.pb.h"

#include "BackboneManager.hpp"

#include <chrono>

using namespace vrsim::msgs;

namespace Backbone {
class Backbone {
public:
    Backbone(std::shared_ptr<FileServer> fileServer) : m_fileServer(fileServer){}
    ~Backbone() {std::cout << "Closing Backbone "<< std::endl;}


    void connect() {
        m_manager->namedEndpoints()["VR/Enter"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::userEnterVRCallback, this
        ));
        m_manager->namedEndpoints()["VR/Exit"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::userExitVRCallback, this
        ));

        m_manager->namedEndpoints()["Scene/Change"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::onChangeScene, this
        ));

        m_manager->namedEndpoints()["Pose/Set"].connect(Backbone::createMessageSerializer<Pose>(
            &Backbone::setPose, this
        ));
        m_manager->namedEndpoints()["PoseArray/Set"].connect(Backbone::createMessageSerializer<PoseArray>(
            &Backbone::setPoseArray, this
        ));

        m_manager->namedEndpoints()["Skeleton/Set"].connect(Backbone::createMessageSerializer<SkeletonPose>(
            &Backbone::setSkeletonPose, this
        ));

        m_manager->namedEndpoints()["Factory/Create"].connect(Backbone::createMessageSerializer<Model>(
            &Backbone::createModelCallback, this
        ));

        m_manager->namedEndpoints()["Hand/Set"].connect(Backbone::createMessageSerializer<HandState>(
            &Backbone::setHandStateCallback, this
        ));

        // TODO move logic to Skeleton/Set
        m_manager->namedEndpoints()["Body/Set"].connect(Backbone::createMessageSerializer<PoseArray>(
            &Backbone::setBodyStateCallback, this
        ));

        m_manager->namedEndpoints()["Request"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::requestMsgCallback, this
        ));
        
        m_manager->namedEndpoints()["Physics/Joint/Create"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::createJointCallback, this
        ));

        m_manager->namedEndpoints()["Physics/Joint/Destroy"].connect(Backbone::createMessageSerializer<Request>(
            &Backbone::destroyJointCallback, this
        ));

        m_manager->generalEndpoints().connect(
            std::bind(&Backbone::genericMsgCallback, this, std::placeholders::_1, std::placeholders::_2)
        );
        m_manager->openConnectionEvent().connect(std::bind(&Backbone::clientOpenConnectionCallback, this, std::placeholders::_1));
        m_manager->closeConnectionEvent().connect(std::bind(&Backbone::clientCloseConnectionCallback, this, std::placeholders::_1));
    };

    void setManager(BackboneManager* manager) {this->m_manager = manager;}
    void setID(const int id) {this->id = id;}
    int getID(){return this->id;}

    virtual std::string getName() = 0;
    bool isPhysicsEngine() {return is_physics_engine;}


    void send(UserConfigPtr user, RouterMessagePtr message) {
        this->m_manager->send(getID(), user, message);
    }
    void send(RouterMessagePtr message) {
        this->m_manager->send(getID(), message);
    }
    void send(const int userId, RouterMessagePtr message) {
        this->m_manager->send(getID(),userId, message);
    }

    void send(UserConfigPtr user, MsgPtr message, std::string endpoint) {
        this->m_manager->send(getID(), user, message, endpoint);
    }
    void send(MsgPtr message, std::string endpoint) {
        // std::cout << "Sending Message on " << endpoint << std::endl;
        this->m_manager->send(getID(), message, endpoint);
    }
    void send(const int userId, MsgPtr message, std::string endpoint) {
        this->m_manager->send(getID(),userId, message, endpoint);
    }

    // -----------------------
    // interface of functions to overwrite
    // -----------------------


    // initilize connection to sim and all neccesssary components
    virtual void initilize() = 0;
    virtual void start() {};
    virtual bool isConnected() = 0;
    virtual void deinitilize() = 0;

    // functions to create and destrory the models representing a user

    // Endpoint [VR/Enter]
    virtual void userEnterVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg){};// = 0;
    // Endpoint [VR/Exit]
    virtual void userExitVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg){};// = 0;
    
    // custom signal user changed
    virtual void userConfigChangeCallback(UserConfigPtr oldConfig, UserConfigPtr newConfig){};

    virtual void onChangeScene(UserConfigPtr user, std::shared_ptr<Request> msg) {}

    // functions to set Poses of a model in the Simulation
    // Endpoint [Pose/Set]
    virtual void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg){};// = 0;
    // Endpoint [PoseArray/Set]
    virtual void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg){};// = 0;

    // (optional) setting of Skeleton Poses in the Simulation
    // Enpoint [Skeleton/Set]
    virtual void setSkeletonPose(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg){};

    // (optional) ability to create a model in the simulation
    // Endpoint [Factory/Create]
    virtual void createModelCallback(UserConfigPtr user, std::shared_ptr<Model> msg){};

    // Enpoint [Hand/Set]
    virtual void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg){};

    // Endpoint [Body/Set]
    virtual void setBodyStateCallback(UserConfigPtr user, std::shared_ptr<PoseArray> msg){};

    // Endpoint [Physics/Joint/Create]
    virtual void createJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg){};

    // Endpoint [Physics/Joint/Destroy]
    virtual void destroyJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg){};

    virtual void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg){};

    virtual void genericMsgCallback(UserConfigPtr user, RouterMessagePtr msg){};

    virtual void clientOpenConnectionCallback(UserConfigPtr config){
        this->send(config, lastScene, "Scene/Get");
    };

    virtual void clientCloseConnectionCallback(UserConfigPtr config){};

protected:
    // -----------------------
    // interface of functions to call on events
    // -----------------------

    // TODO rewrite so that a Request can get the latest scene message
    // Enpoint [Scene/Get]
    std::shared_ptr<Scene> lastScene;
    void publishSceneUpdate(std::shared_ptr<Scene> msg) {
        lastScene = msg;
        this->send(msg,"Scene/Get");
        
    }

    // Enpoint [Pose/Get]
    void publishPoseUpdate(std::shared_ptr<Pose> msg) {
        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        msg->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint("Pose/Get");
        this->send(outMsg,"Pose/Get");
    }

    // Enpoint [PoseArray/Get]
    void publishPoseArrayUpdate(std::shared_ptr<PoseArray> msg) {
        this->send(msg,"PoseArray/Get");
    }

    // Enpoint [Hand/Get]
    void publishGenerelHandUpdate(std::shared_ptr<HandState> msg, bool local = true) {
        if (!local){
            this->send(msg->userid(), msg,"Hand/Get");
        }
        else {
            this->send(msg,"Hand/Get");
        }
    }


    // Enpoint [Hand/Right/Get]
    void publishRightHandUpdate(std::shared_ptr<HandState> msg, bool local = true) {
        if (!local){
            this->send(msg->userid(), msg, "Hand/Right/Get");
        }
        else {
            this->send(msg, "Hand/Right/Get");
        }
    }

    // Enpoint [Hand/Left/Get]
    void publishLeftHandUpdate(std::shared_ptr<HandState> msg, bool local = true) {
        // RouterMessagePtr outMsg = std::make_shared<Router>();
        // std::string data;
        // msg->SerializeToString(&data);
        // outMsg->set_data(data);
        // outMsg->set_endpoint("Hand/Left/Get");
        if (!local){
            this->send(msg->userid(), msg,"Hand/Left/Get");
        }
        else {
            this->send(msg, "Hand/Left/Get");
        }
    }

    // Enpoint [Skeleton/Get]
    void publishSkeletonUpdate(std::shared_ptr<SkeletonPose> msg) {
        // RouterMessagePtr outMsg = std::make_shared<Router>();
        // std::string data;
        // msg->SerializeToString(&data);
        // outMsg->set_data(data);
        // outMsg->set_endpoint("Skeleton/Get");
        this->send(msg, "Skeleton/Get");
    }

    int id = -1;
    bool is_physics_engine = false;

    std::shared_ptr<FileServer> m_fileServer;
    BackboneManager* m_manager;

    template<typename MessageType, typename ClassType>
    static EventCallback createMessageSerializer(void (ClassType::*method)(UserConfigPtr, std::shared_ptr<MessageType>), ClassType* instance) {
        return [method, instance](UserConfigPtr user, std::shared_ptr<vrsim::msgs::Router> msg) {
            std::shared_ptr<MessageType> data = std::make_shared<MessageType>();
            if (data->ParseFromString(msg->data())) {
                (instance->*method)(user, data);
            } else {
                std::cerr << "Failed to parse message data into the specified type." << std::endl;
            }
        };
    }

};
}