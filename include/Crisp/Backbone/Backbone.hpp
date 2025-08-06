#pragma once

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"

#include "Crisp/FileServer/FileServer.hpp"

#include <google/protobuf/any.h>
#include <google/protobuf/util/json_util.h> 
#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "HandState.pb.h"
#include "Time.pb.h"

// #include "Crisp/Backbone/BackboneManager.hpp"

#include "Crisp/Common/Logging.hpp"

#include <chrono>

using namespace vrsim::msgs;

namespace Backbone {
    
    
class BaseBackbone : public std::enable_shared_from_this<BaseBackbone> {
    public:

    /** 
     * \internal
    */
    BaseBackbone(std::shared_ptr<FileServer> fileServer, std::shared_ptr<WebSocketWrapper> socket) : m_fileServer(fileServer) , m_socket(socket) {}
    virtual ~BaseBackbone() {
        std::cout << "BaseBackbone destroyed: " << this << std::endl;
    }

    /** \internal
    */
    void connect();
    
    /** \internal
    */
    void pre_start();

    // === Utility functions 
    /** \internal
    * utilized when registering to pass the manager pointer to the Backbone
    */
    // void setManager(BackboneManager* manager);
    
    /** \internal
    * when registering the manager sets the unique id for this Backbone  
    */
    void setID(const int id);
    /** \internal
     */
    int getID();

    virtual std::string getName() = 0;
    
    /**
     *  \brief by setting `is_physics_engine` in the initilize() funciton the Backbone is registerd as the physics engine 
     */
    bool isPhysicsEngine() {return is_physics_engine;}

    /**
     * \brief Wrappes the internal connection logic and connects a callback to the physics engines Backbone -> client messages on that endpoint
     * \param endpoint the endpoint on which to connect to
     * \param cb std::function<void(const std::string&, MsgPtr)> accepting the message endpoint and a generic MsgPtr = std::shared_ptr<google::protobuf::Message>;
     */
    // void connectInternalPhysics(std::string endpoint, InternalModifieCallback cb);
    
    /**
     * \brief Wrappes the internal connection logic and connects a callback to the any Backbone -> client message on that endpoint
     * \param endpoint the endpoint on which to connect to
     * \param cb std::function<void(const std::string&, MsgPtr)> accepting the message endpoint and a generic MsgPtr = std::shared_ptr<google::protobuf::Message>;
     */
    // void connectInternal(std::string endpoint, InternalModifieCallback cb);



    /**
     * \brief Sends a routed message to a specific user.
     * \param user Pointer to the target user's configuration.
     * \param message Shared pointer to the RouterMessage.
     */
    // void send(UserConfigPtr user, RouterMessagePtr message) {
    //     m_socket->send(this->getID(),user, message, endpoint);
    // }

    /**
     * \brief Sends a routed message to a user identified by ID.
     * \param userId ID of the target user.
     * \param message Shared pointer to the RouterMessage.
     */
    // void send(const int userId, RouterMessagePtr message) {
    //     m_socket->send(this->getID(),m_socket->getUser(userId), message, endpoint);
    // }
    
    
    void send(MsgPtr message, std::string endpoint) {
        m_socket->send(this->getID(),nullptr, message, endpoint);
    }

    // -----------------------
    // interface of functions to overwrite
    // -----------------------


    /**
     * \brief Initialization logic. Called upon Backbone construction.
     *        Set `is_physics_engine = true` here to designate this Backbone as the physics engine.
     */
    virtual void initilize() = 0;
    
    /**
     * \brief Called once all systems are registered and active. Optional.
     */
    virtual void start() {};

    /**
     * \brief Called during system shutdown or deregistration.
     */
    virtual void deinitilize() = 0;

    /**
     * \brief Returns whether the Backbone is currently connected to its underlying system.
     *        Especially relevant for physics engine Backbones.
     */
    virtual bool isConnected() = 0;

    // === New Callback interface functions ===
    // These are routed message handlers for specific websocket endpoints.

    
    // << Special Internal Functions>>
    // receive_Client_Open_Connection
    // receive_Client_Close_Connection
    // receive_Engine_Open_Connection
    // receive_Engine_Close_Connection
    // pubhlish_Engine_Open_Connection
    // pubhlish_Engine_Close_Connection

    // << Endpoints >>
    //  -- Ingoing --
    // - VR/Enter
    // - VR/Exit
    // (- Scene/Change)
    // - Pose/Set
    // - PoseArray/Set
    // - Skeleton/Set
    // - Factory/Create
    // - Hand/Set
    // - Body/Set
    // (- Physics/Joint/Create)
    // (- Physics/Joint/Destroy)

    //  -- Outgoing --
    // - Time
    // - Scene/Get
    // (- Scene/Change)
    // - Pose/Get
    // - PoseArray/Get
    // - Hand/Get
    // - Hand/Right/Get
    // - Hand/Left/Get
    // - Skeleton/Get
    // - "Collision/Started"
    // - "Collision/Update"
    // - "Collision/Ended"
    // - "CollisionAvg/Started"
    // - "CollisionAvg/Update"
    // - "CollisionAvg/Ended"


    // -- Special --
    virtual void receive_Client_Open_Connection(UserConfigPtr config) {}
    virtual void receive_Client_Close_Connection(UserConfigPtr config) {}
    virtual void receive_Engine_Open_Connection() {}
    virtual void receive_Engine_Close_Connection() {}
    void publish_Engine_Open_Connection() {m_socket->setEngineConnected();}
    void publish_Engine_Close_Connection() {m_socket->setEngineDisconnected();}

    // -- Ingoing --
    virtual void receive_VR_Enter(UserConfigPtr user, std::shared_ptr<Request> msg) {}
    virtual void receive_VR_Exit(UserConfigPtr user, std::shared_ptr<Request> msg) {}
    virtual void receive_Pose_Set(UserConfigPtr user, std::shared_ptr<Pose> msg) {}
    virtual void receive_PoseArray_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {}
    virtual void receive_Skeleton_Set(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) {}
    virtual void receive_Factory_Create(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) {}
    virtual void receive_Hand_Set(UserConfigPtr user, std::shared_ptr<HandState> msg) {}
    virtual void receive_Body_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {}
    
    // -- Outgoing --
    virtual void receive_Time(UserConfigPtr user, std::shared_ptr<Time> msg) {}
    virtual void receive_Scene_Get(UserConfigPtr user, std::shared_ptr<Scene> msg) {}
    virtual void receive_Pose_Get(UserConfigPtr user, std::shared_ptr<Pose> msg) {}
    virtual void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {}
    virtual void receive_Hand_Get(UserConfigPtr user, std::shared_ptr<HandStateArray> msg) {}
    virtual void receive_Hand_Left_Get(UserConfigPtr user, std::shared_ptr<HandState> msg) {}
    virtual void receive_Hand_Right_Get(UserConfigPtr user, std::shared_ptr<HandState> msg) {}
    virtual void receive_Skeleton_Get(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) {}
    virtual void receive_Collision_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}
    virtual void receive_Collision_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}
    virtual void receive_Collision_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}
    virtual void receive_CollisionAvg_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}
    virtual void receive_CollisionAvg_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}
    virtual void receive_CollisionAvg_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    void publish_Time(std::shared_ptr<Time> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Time");
    }
    void publish_Scene_Get(std::shared_ptr<Scene> msg, UserConfigPtr user = nullptr) {
        lastScene = msg;
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Scene/Get");
    }
    void publish_Pose_Get(std::shared_ptr<Pose> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Pose/Get");
    }
    void publish_PoseArray_Get(std::shared_ptr<PoseArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "PoseArray/Get");
    }
    void publish_Hand_Get(std::shared_ptr<HandStateArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Hand/Get");
    }
    void publish_Hand_Left_Get(std::shared_ptr<HandState> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Hand/Left/Get");
    }
    void publish_Hand_Right_Get(std::shared_ptr<HandState> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Hand/Right/Get");
    }
    void publish_Skeleton_Get(std::shared_ptr<SkeletonPose> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Skeleton/Get");
    }
    void publish_Collision_Started(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Collision/Start");
    }
    void publish_Collision_Update(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Collision/Update");
    }
    void publish_Collision_End(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "Collision/End");
    }
    void publish_CollisionAvg_Started(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "CollisionAvg/Start");
    }
    void publish_CollisionAvg_Update(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "CollisionAvg/Update");
    }
    void publish_CollisionAvg_End(std::shared_ptr<CollisionArray> msg, UserConfigPtr user = nullptr) {
        MsgPtr cmsg = std::static_pointer_cast<google::protobuf::Message>(msg);
        m_socket->send(this->getID(), user, cmsg, "CollisionAvg/End");
    }


protected:
    // === Publish helpers ===
    // Used internally by Backbone implementations to emit messages via routed websocket.

    void info(const std::string_view& message) {Log::info(this->getName(), message);}

    void warn(const std::string_view& message) {Log::warn(this->getName(), message);}

    void error(const std::string_view& message) {Log::error(this->getName(), message);}

    // ================
    // Internal Parameters
    // ================

    int id = -1;
    bool is_physics_engine = false;

    std::shared_ptr<FileServer> m_fileServer;
    std::shared_ptr<WebSocketWrapper> m_socket;
    std::shared_ptr<Scene> lastScene;

};
}