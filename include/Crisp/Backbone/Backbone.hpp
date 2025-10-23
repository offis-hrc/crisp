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
    
/**
 * @brief Base class for all backbone components.
 *
 * For a conceptual overview, see @ref backbone_dev "Backbone Implementation".
 */    
class BaseBackbone : public std::enable_shared_from_this<BaseBackbone> {
    public:

    /** 
     * @internal
    */
    BaseBackbone(std::shared_ptr<FileServer> fileServer, std::shared_ptr<WebSocketWrapper> socket) : m_fileServer(fileServer) , m_socket(socket) {}
    ~BaseBackbone() {}

    /** @internal
    */
    void connect();
    
    /** @internal
    */
    void pre_start();

    // === Utility functions 
    /** @internal
    * utilized when registering to pass the manager pointer to the Backbone
    */
    // void setManager(BackboneManager* manager);
    
    /** @internal
    * when registering the manager sets the unique id for this Backbone  
    */
    void setID(const int id);
    /** @internal
     */
    int getID();

    virtual std::string getName() = 0;
    
    /**
     *  \brief by setting `is_physics_engine` in the initilize() funciton the Backbone is registerd as the physics engine 
     */
    bool isPhysicsEngine() {return is_physics_engine;}

    /**
     * \brief Wrappes the socket->send version, sends a broadcast message to all clients
     * \param message the message to be send
     * \param endpoint the endpoint to send the message on
     */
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
    virtual bool isConnected() {return true;};

    // === New Callback interface functions ===
    // These are routed message handlers for specific websocket endpoints.

    
    // << Special Internal Functions>>
    // receive_Client_Open_Connection
    // receive_Client_Close_Connection
    // receive_Engine_Open_Connection
    // receive_Engine_Close_Connection
    // publish_Engine_Open_Connection
    // publish_Engine_Close_Connection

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
    // - Collision/Started
    // - Collision/Update
    // - Collision/Ended
    // - CollisionAvg/Started
    // - CollisionAvg/Update
    // - CollisionAvg/Ended


    // -- Special --
    /**
     * @brief Called when a VR client establishes a connection.
     *
     * This function is triggered whenever a VR user connects to the system.
     * Derived classes can override this to perform setup tasks specific to the
     * connecting client (e.g., allocate resources, load scene data, etc.).
     *
     * @param config Configuration data describing the connected user.
     */
    virtual void receive_Client_Open_Connection(UserConfigPtr config) {}

    /**
     * @brief Called when a VR client disconnects.
     *
     * This function is triggered when a previously connected VR user disconnects
     * from the system. Derived classes can override this to clean up resources
     * or perform shutdown tasks related to the user.
     *
     * @param config Configuration data describing the disconnected user.
     */
    virtual void receive_Client_Close_Connection(UserConfigPtr config) {}

    /**
     * @brief Called when the physics engine starts.
     *
     * This indicates that the physics engine has opened a connection and is now
     * active. Derived classes can override this to perform tasks that depend
     * on a running physics engine (e.g., initialize simulation state).
     */
    virtual void receive_Engine_Open_Connection() {}

    /**
     * @brief Called when the physics engine stops.
     *
     * This indicates that the physics engine has closed its connection and is no
     * longer active. Derived classes can override this to perform cleanup or
     * gracefully stop simulation processes.
     */
    virtual void receive_Engine_Close_Connection() {}

    /**
     * @brief Publishes an engine connection event.
     *
     * Notifies the system that the physics engine is now connected.
     * Internally, this sets the engine connection flag in the backbone’s socket.
     *
     * @see receive_Engine_Open_Connection()
     */
    void publish_Engine_Open_Connection() { m_socket->setEngineConnected(); }

    /**
     * @brief Publishes an engine disconnection event.
     *
     * Notifies the system that the physics engine has been disconnected.
     * Internally, this clears the engine connection flag in the backbone’s socket.
     *
     * @see receive_Engine_Close_Connection()
     */
    void publish_Engine_Close_Connection() { m_socket->setEngineDisconnected(); }

    // -- Ingoing --

    /**
     * @brief Handles an incoming VR enter request.
     * @note Endpoint: **VR/Enter**
     */
    virtual void receive_VR_Enter(UserConfigPtr user, std::shared_ptr<Request> msg) {}

    /**
     * @brief Handles an incoming VR exit request.
     * @note Endpoint: **VR/Exit**
     */
    virtual void receive_VR_Exit(UserConfigPtr user, std::shared_ptr<Request> msg) {}

    /**
     * @brief Handles a generic incoming request message.
     * @note Endpoint: **Request**
     */
    virtual void receive_Request(UserConfigPtr user, std::shared_ptr<Request> msg) {}

    /**
     * @brief Handles an incoming single pose update.
     * @note Endpoint: **Pose/Set**
     */
    virtual void receive_Pose_Set(UserConfigPtr user, std::shared_ptr<Pose> msg) {}

    /**
     * @brief Handles an incoming pose array update.
     * @note Endpoint: **PoseArray/Set**
     */
    virtual void receive_PoseArray_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {}

    /**
     * @brief Handles an incoming skeleton pose update.
     * @note Endpoint: **Skeleton/Set**
     */
    virtual void receive_Skeleton_Set(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) {}

    /**
     * @brief Handles a factory create request for new models or entities.
     * @note Endpoint: **Factory/Create**
     */
    virtual void receive_Factory_Create(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) {}

    /**
     * @brief Handles an incoming hand state update.
     * @note Endpoint: **Hand/Set**
     */
    virtual void receive_Hand_Set(UserConfigPtr user, std::shared_ptr<HandState> msg) {}
        
    // -- Outgoing --

    /**
     * @brief Receives the current simulation time message.
     * @note Endpoint: **Time**
     */
    virtual void receive_Time(UserConfigPtr user, std::shared_ptr<Time> msg) {}

    /**
     * @brief Handles a scene retrieval request.
     * @note Endpoint: **Scene/Get**
     */
    virtual void receive_Scene_Get(UserConfigPtr user, std::shared_ptr<Scene> msg) {}

    /**
     * @brief Handles a pose retrieval request.
     * @note Endpoint: **Pose/Get**
     */
    virtual void receive_Pose_Get(UserConfigPtr user, std::shared_ptr<Pose> msg) {}

    /**
     * @brief Handles a pose array retrieval request.
     * @note Endpoint: **PoseArray/Get**
     */
    virtual void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {}

    /**
     * @brief Handles a hand state array retrieval request.
     * @note Endpoint: **Hand/Get**
     */
    virtual void receive_Hand_Get(UserConfigPtr user, std::shared_ptr<HandStateArray> msg) {}

    /**
     * @brief Handles a left hand state retrieval request.
     * @note Endpoint: **Hand/Left/Get**
     */
    virtual void receive_Hand_Left_Get(UserConfigPtr user, std::shared_ptr<HandState> msg) {}

    /**
     * @brief Handles a right hand state retrieval request.
     * @note Endpoint: **Hand/Right/Get**
     */
    virtual void receive_Hand_Right_Get(UserConfigPtr user, std::shared_ptr<HandState> msg) {}

    /**
     * @brief Handles a skeleton pose retrieval request.
     * @note Endpoint: **Skeleton/Get**
     */
    virtual void receive_Skeleton_Get(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) {}

    /**
     * @brief Handles a collision start event.
     * @note Endpoint: **Collision/Started**
     */
    virtual void receive_Collision_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    /**
     * @brief Handles a collision update event.
     * @note Endpoint: **Collision/Update**
     */
    virtual void receive_Collision_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    /**
     * @brief Handles a collision end event.
     * @note Endpoint: **Collision/End**
     */
    virtual void receive_Collision_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    /**
     * @brief Handles an averaged collision start event.
     * @note Endpoint: **CollisionAvg/Started**
     */
    virtual void receive_CollisionAvg_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    /**
     * @brief Handles an averaged collision update event.
     * @note Endpoint: **CollisionAvg/Update**
     */
    virtual void receive_CollisionAvg_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}

    /**
     * @brief Handles an averaged collision end event.
     * @note Endpoint: **CollisionAvg/End**
     */
    virtual void receive_CollisionAvg_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg) {}


    // -- Publish Helpers --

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
    // === Logging helpers ===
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