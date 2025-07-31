// #pragma once

// // #include "Backbone.hpp"
// #include "Crisp/Websocket/WebSocketWrapper.hpp"
// #include "Crisp/FileServer/FileServer.hpp"
// #include "Crisp/Common/Logging.hpp"
// #include <memory>
// #include <string>
// #include <optional>

// namespace Backbone {

// class BaseBackbone;

// using InternalModifieCallback = std::function<void(const std::string&, MsgPtr)>;
// using EngineConnectionSignal = rocket::signal<void()>;
 

// class BackboneManager {
// public:
//     BackboneManager(std::shared_ptr<WebSocketWrapper> socket, std::shared_ptr<FileServer> fileServer) : m_socket(socket), m_fileServer(fileServer){}

//     void registerBackbone(std::shared_ptr<BaseBackbone> bb);

//     std::map<std::string,EventSignal>& namedEndpoints() {return m_socket->enpointEvents;}
//     EventSignal& generalEndpoints() {return m_socket->generalEvent;}
//     connectionSignal& openConnectionEvent() {return m_socket->openConnectionEvent;}
//     connectionSignal& closeConnectionEvent() {return m_socket->closeConnectionEvent;}
//     EngineConnectionSignal& engineConnectedEvent() {return this->engineConnectionSignal;}
//     EngineConnectionSignal& engineDisconnectedEvent() {return this->engineDisconnectionSignal;}


//     // void connectInternal(const Backbone*, std::string endpoint, EventCallback cb);
//     // void connectInternal(const Backbone*, std::string sender,std::string endpoint, EventCallback cb);
//     void connectInternalPhysics(int recipient,std::string endpoint, InternalModifieCallback cb);
//     void connectInternal(int recipient, std::string endpoint, InternalModifieCallback cb);

//     void start();

//     // Direct sending prevents internal messages for now
//     void send(size_t sender, UserConfigPtr user, RouterMessagePtr message) {
//         m_socket->send(user,message);
//     }

//     void send(size_t sender, const int userId, RouterMessagePtr message) {
//         m_socket->send(userId,message);
//     }

//     void send(size_t sender, RouterMessagePtr message) {
//         m_socket->send(message);
//     }

//     // template <typename Msg, typename std::enable_if<std::is_base_of<google::protobuf::Message, Msg>::value, int>::type = 0>
//     void send(size_t sender, UserConfigPtr config, MsgPtr message, std::string endpoint) {
        
//         // LOG_INFO("Sending with internal routing " + endpoint);

//         message = this->internalRouting(sender, endpoint, message);
//         // message was blocked by internal callback
//         if (!message){return;}

//         // LOG_INFO("Sending to Socket");
        
//         RouterMessagePtr outMsg = std::make_shared<Router>();
//         std::string data;
//         message->SerializeToString(&data);
//         outMsg->set_data(data);
//         outMsg->set_endpoint(endpoint);
//         m_socket->send(config, outMsg);

//     }

//     void send(size_t sender, const int userId, MsgPtr message, std::string endpoint) {
//         message = this->internalRouting(sender, endpoint, message);
//         // message was blocked by internal callback
//         if (!message){return;}

//         RouterMessagePtr outMsg = std::make_shared<Router>();
//         std::string data;
//         message->SerializeToString(&data);
//         outMsg->set_data(data);
//         outMsg->set_endpoint(endpoint);
//         m_socket->send(userId, outMsg);
//     }

//     void send(size_t sender, MsgPtr message, std::string endpoint) {
//         message = this->internalRouting(sender, endpoint, message);
        
//         // std::cout << "in backbone manager after internal" << std::endl;

//         // message was blocked by internal callback
//         if (!message){return;}

//         // std::cout << "From ["<<sender<<"] "<< endpoint << std::endl;
//         // std::cout << message->DebugString() << std::endl;

//         RouterMessagePtr outMsg = std::make_shared<Router>();
//         std::string data;
//         message->SerializeToString(&data);
//         outMsg->set_data(data);
//         outMsg->set_endpoint(endpoint);
//         m_socket->send(outMsg);
//     }

//     void sendInternal(UserConfigPtr user, RouterMessagePtr msg) {
//         // std::cout << "Sedning internaly ["<<msg->endpoint()<<"]" << std::endl;
//         m_socket->sendInternal(user,msg);
//     }

//     void deinitilize();

//     std::weak_ptr<WebSocketWrapper> getSocket() {return this->m_socket;}

//     std::shared_ptr<BaseBackbone> getPhysicsEngine();
//     std::shared_ptr<BaseBackbone> getByName(std::string name);
    
//     // === Callback interface functions ===
//     // These are routed message handlers for specific websocket endpoints.

//     /**
//      * \brief Triggered when a user's configuration changes.
//      */
//     void userConfigChangeCallback(UserConfigPtr oldConfig, UserConfigPtr newConfig) {
//         for (auto backbone : m_backbones){
//             backbone->userConfigChangeCallback(coldConfigonfig,newConfig);
//         }
//     };

//     /**
//      * \brief Endpoint [VR/Enter]
//      * Called when a user enters VR.
//      */
//     void userEnterVRCallback(UserConfigPtr config, const std::string& data){
//         std::shared_ptr<Request> msg;
//         if (!msg->ParseFromString(data)){
//             handleParseError("VR/Enter", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->userEnterVRCallback(config,msg);
//         }
//     };
    
//     /**
//      * \brief Endpoint [VR/Exit]
//      * Called when a user exits VR.
//      */
//     void userExitVRCallback(UserConfigPtr config, const std::string& data) {
//         std::shared_ptr<Request> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("VR/Exit", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->userExitVRCallback(config,msg);
//         }
//     };



//     /**
//      * \brief Endpoint [Scene/Change] 
//      * Triggered when a user requests a scene change.
//      */
//     void onChangeScene(UserConfigPtr config, const std::string& data) {
//         std::shared_ptr<Request> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Scene/Change", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->onChangeScene(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Pose/Set]
//      * Called when a pose message is received.
//      */
//     void setPose(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<Pose> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Pose/Set", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->setPose(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [PoseArray/Set]
//      * Called when an array of poses is received.
//      */
//     void setPoseArray(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<PoseArray> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("PoseArray/Set", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->setPoseArray(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Skeleton/Set]
//      * Called when a skeleton pose is received.
//      */
//     void setSkeletonPose(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<SkeletonPose> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Skeleton/Set", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->setSkeletonPose(user,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Factory/Create]
//      * Called when a new model should be created in the simulation.
//      */
//     void createModelCallback(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<ModelMsg> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Factory/Create", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->createModelCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Hand/Set]
//      * Called when a hand state is received.
//      */
//     void setHandStateCallback(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<HandState> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Hand/Set", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->setHandStateCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Body/Set]
//      * Called when a full body pose array is received.
//      */
//     void setBodyStateCallback(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<PoseArray> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Body/Set", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->setBodyStateCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Physics/Joint/Create]
//      * Called to create a physics joint between entities.
//      */
//     void createJointCallback(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<Request> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Physics/Joint/Create", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->createJointCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Endpoint [Physics/Joint/Destroy]
//      * Called to destroy a physics joint between entities.
//      */
//     void destroyJointCallback(UserConfigPtr user, const std::string& data) {
//         std::shared_ptr<Request> msg
//         if (!msg->ParseFromString(data)){
//             handleParseError("Physics/Joint/Destroy", router_msg);
//             return
//         }
//         for (auto backbone : m_backbones){
//             backbone->destroyJointCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Callback for generic request-type messages not tied to a specific endpoint.
//      */
//     void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg) {
//         for (auto backbone : m_backbones){
//             backbone->requestMsgCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Callback for generic RouterMessages not handled by another specific endpoint.
//      */
//     void genericMsgCallback(UserConfigPtr user, RouterMsgPtr msg) {
//         for (auto backbone : m_backbones){
//             backbone->genericMsgCallback(config,msg);
//         }
//     };

//     /**
//      * \brief Called when a new client connection is opened.
//      *        By default, sends the last known scene via Endpoint [Scene/Get].
//      */
//     void clientOpenConnectionCallback(UserConfigPtr config) {
//         // for (auto backbone : m_backbones){
//         //     backbone->clientOpenConnectionCallback(config);
//         // }
//     };

//     /**
//      * \brief Called when a client connection is closed.
//      */
//     void clientCloseConnectionCallback(UserConfigPtr config) {
//         // for (auto backbone : m_backbones){
//         //     backbone->clientCloseConnectionCallback(config);
//         // }
//     };

//     void handleParseError(std::string endpoint, RouterMessagePtr msg) {
//         std::cout << "unable to parse message on ["<<endpoint<<"]"
//     }

// private:

//     MsgPtr internalRouting(size_t sender, std::string endpoint, MsgPtr msg);



//     EngineConnectionSignal engineConnectionSignal;
//     EngineConnectionSignal engineDisconnectionSignal;

//     std::vector<std::shared_ptr<BaseBackbone>> m_backbones;
    
//     // defines an internal 
//     struct InternalSubscriber {
//         std::string endpoint;
//         std::shared_ptr<BaseBackbone> sender;
//         std::shared_ptr<BaseBackbone> recipient;
//         InternalModifieCallback cb;
//     };
//     // endpoint -> vector of internal subscribers for that message
//     std::map<std::string,std::vector<InternalSubscriber>> m_interalSubs;

//     std::shared_ptr<WebSocketWrapper> m_socket; 
//     std::shared_ptr<FileServer> m_fileServer;
// };
// }