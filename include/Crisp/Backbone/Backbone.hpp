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
    BaseBackbone(std::shared_ptr<FileServer> fileServer) : m_fileServer(fileServer){}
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
    void send(UserConfigPtr user, RouterMessagePtr message);

    /**
     * \brief Sends a routed message to a user identified by ID.
     * \param userId ID of the target user.
     * \param message Shared pointer to the RouterMessage.
     */
    void send(const int userId, RouterMessagePtr message);
    
    
    /**
     * \brief Sends a protobuf message to a specific user ID with an explicit endpoint.
     * \param user  Pointer to the target user's configuration.
     * \param message Protobuf message to be sent.
     * \param endpoint Endpoint used to route the message.
     */
    void send(UserConfigPtr user, MsgPtr message, std::string endpoint);

    /**
     * \brief Sends a protobuf message to a specific user ID with an explicit endpoint.
     * \param userId ID of the target user.
     * \param message Protobuf message to be sent.
     * \param endpoint Endpoint used to route the message.
     */
    void send(const int userId, MsgPtr message, std::string endpoint);

    /**
     * \brief Sends a routed message to all connected clients.
     * \param message RouterMessage containing the encoded endpoint.
     */
    void send(RouterMessagePtr message);
    
    /**
     * \brief Sends a protobuf message to all connected clients via a specific endpoint.
     * \param message Message to be sent.
     * \param endpoint Endpoint used to route the message.
    */
    void send(MsgPtr message, std::string endpoint);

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

    virtual void receive_Hand_Set(UserConfigPtr user, std::shared_ptr<HandState> msg) {}



    // === Callback interface functions ===
    // These are routed message handlers for specific websocket endpoints.

    /**
     * \brief Endpoint [VR/Enter]
     * Called when a user enters VR.
     */
    virtual void userEnterVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg){};// = 0;
    
/**
     * \brief Endpoint [VR/Exit]
     * Called when a user exits VR.
     */
    virtual void userExitVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg) {};

    /**
     * \brief Triggered when a user's configuration changes.
     */
    virtual void userConfigChangeCallback(UserConfigPtr oldConfig, UserConfigPtr newConfig) {};

    /**
     * \brief Endpoint [Scene/Change] 
     * Triggered when a user requests a scene change.
     */
    virtual void onChangeScene(UserConfigPtr user, std::shared_ptr<Request> msg) {};

    /**
     * \brief Endpoint [Pose/Set]
     * Called when a pose message is received.
     */
    virtual void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg) {};

    /**
     * \brief Endpoint [PoseArray/Set]
     * Called when an array of poses is received.
     */
    virtual void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {};

    /**
     * \brief Endpoint [Skeleton/Set]
     * Called when a skeleton pose is received.
     */
    virtual void setSkeletonPose(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) {};

    /**
     * \brief Endpoint [Factory/Create]
     * Called when a new model should be created in the simulation.
     */
    virtual void createModelCallback(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) {};

    /**
     * \brief Endpoint [Hand/Set]
     * Called when a hand state is received.
     */
    virtual void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) {};

    /**
     * \brief Endpoint [Body/Set]
     * Called when a full body pose array is received.
     */
    virtual void setBodyStateCallback(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {};

    /**
     * \brief Endpoint [Physics/Joint/Create]
     * Called to create a physics joint between entities.
     */
    virtual void createJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) {};

    /**
     * \brief Endpoint [Physics/Joint/Destroy]
     * Called to destroy a physics joint between entities.
     */
    virtual void destroyJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) {};

    /**
     * \brief Callback for generic request-type messages not tied to a specific endpoint.
     */
    virtual void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg) {};

    /**
     * \brief Callback for generic RouterMessages not handled by another specific endpoint.
     */
    virtual void genericMsgCallback(UserConfigPtr user, RouterMessagePtr msg) {};

    /**
     * \brief Called when a new client connection is opened.
     *        By default, sends the last known scene via Endpoint [Scene/Get].
     */
    virtual void clientOpenConnectionCallback(UserConfigPtr config) {};

    /**
     * \brief Called when a client connection is closed.
     */
    virtual void clientCloseConnectionCallback(UserConfigPtr config) {};

protected:
    // === Publish helpers ===
    // Used internally by Backbone implementations to emit messages via routed websocket.

    void info(const std::string_view& message) {Log::info(this->getName(), message);}

    void warn(const std::string_view& message) {Log::warn(this->getName(), message);}

    void error(const std::string_view& message) {Log::error(this->getName(), message);}

    /**
     * \brief Endpoint [Scene/Get]
     * Publishes a scene update to all clients.
     */
    void publishSceneUpdate(std::shared_ptr<Scene> msg);

    /**
     * \brief Endpoint [Pose/Get]
     * Publishes a pose update.
     */
    void publishPoseUpdate(std::shared_ptr<Pose> msg);

    /**
     * \brief Endpoint [PoseArray/Get]
     * Publishes a pose array update.
     */
    void publishPoseArrayUpdate(std::shared_ptr<PoseArray> msg);

    /**
     * \brief Endpoint [Hand/Get]
     * Publishes a generic hand state update. Optionally scoped to the local user.
     */
    void publishGenerelHandUpdate(std::shared_ptr<HandStateArray> msg);

    /**
     * \brief Endpoint [Hand/Right/Get]
     * Publishes a right-hand state update. Optionally scoped to the local user.
     */
    void publishRightHandUpdate(std::shared_ptr<HandState> msg, bool local = true);

    /**
     * \brief Endpoint [Hand/Left/Get]
     * Publishes a left-hand state update. Optionally scoped to the local user.
     */
    void publishLeftHandUpdate(std::shared_ptr<HandState> msg, bool local = true);

    /**
     * \brief Endpoint [Skeleton/Get]
     * Publishes a skeleton pose update.
     */
    void publishSkeletonUpdate(std::shared_ptr<SkeletonPose> msg);
    // ================
    // Internal Parameters
    // ================

    int id = -1;
    bool is_physics_engine = false;

    std::shared_ptr<FileServer> m_fileServer;
    // BackboneManager* m_manager = nullptr;
    // std::vector<std::pair<std::string,InternalModifieCallback>> m_internal_connections;
    // std::vector<std::pair<std::string,InternalModifieCallback>> m_internal_physics_connections;

    std::shared_ptr<Scene> lastScene;

    // template<typename MessageType, typename ClassType>
    // static EventCallback createMessageSerializer(void (ClassType::*method)(UserConfigPtr, std::shared_ptr<MessageType>), ClassType* instance) {
    //     // std::string name = typeid(ClassType).name();
    //     return [method, instance](UserConfigPtr user, std::shared_ptr<vrsim::msgs::Router> msg) {
            
    //         // const std::type_info& info = typeid(instance);

    //         if (!instance) {
    //             std::cerr << "invalid instance" << std::endl;
    //             return; 
    //         }
    //         std::shared_ptr<MessageType> data = std::make_shared<MessageType>();
    //         if (msg && data->ParseFromString(msg->data())) {
    //             (instance->*method)(user, data);
    //         } else {
    //             std::cerr << "Failed to parse message data into the specified type." << std::endl;
    //         }
    //     };
    // }

    // template <typename MsgType, typename ClassType>
    // static InternalModifieCallback createInternalSub(void (ClassType::*method)(const std::string&, std::shared_ptr<MsgType>), ClassType* instance) {
    //     return [method, instance] (const std::string& endpoint, MsgPtr msg)  {
    //         if (!msg) {return;}
    //         std::shared_ptr<MsgType> cmsg;
    //         cmsg = std::static_pointer_cast<MsgType>(msg);
    //         (instance->*method)(endpoint, cmsg);
    //         return;
    //     };
    // }


};
}