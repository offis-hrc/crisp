#ifndef VR2GAZEBO_WEBSOCKET_SERVER_HH
#define VR2GAZEBO_WEBSOCKET_SERVER_HH

#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>
#include <thread>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <chrono>
#include <iomanip>
// #include <boost/signals2.hpp>

// #include "third-party/protobuf/message.h"
#include <google/protobuf/util/json_util.h> 
#include <google/protobuf/message.h>

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "Request.pb.h"
#include "HandState.pb.h"
#include "Config.pb.h"
#include "Collision.pb.h"

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/Subscription.hpp"

#include "rocket.hpp"

// #include "Server/Server.hpp"

typedef rocket::signal<void(UserConfigPtr)> connectionSignal;
// typedef void (*EventCallback)(UserConfigPtr, RouterMessagePtr);
using EventCallback = std::function<void(UserConfigPtr, RouterMessagePtr)>;

// TODO switch from boost signals
typedef rocket::signal<void(UserConfigPtr,RouterMessagePtr)> EventSignal;
typedef rocket::signal<void(UserConfigPtr,const std::string)> EventSignalJson;

using MsgPtr = std::shared_ptr<google::protobuf::Message>;

using namespace vrsim::msgs;

namespace Backbone {
    class BaseBackbone;
}

class WebSocketWrapper {
public:

    WebSocketWrapper(int port);
    ~WebSocketWrapper() {
        socket.stop();
    }

    void start();

    void send(size_t sender, UserConfigPtr config, MsgPtr message, std::string endpoint);
    void send(size_t sender, MsgPtr message, std::string endpoint);

    // void send(UserConfigPtr user, RouterMessagePtr message);
    // void send(const int userId, RouterMessagePtr message);
    // void send(RouterMessagePtr message);

    void update();

    static std::string MessageToJson(RouterMessagePtr msg);
    // static RouterMessagePtr JsonToMessage(std::string msg);
    static MsgPtr JsonToMessage(std::string endpoint, std::string msg);

    void sendInternal(UserConfigPtr user, RouterMessagePtr msg);


    void registerBackbone(std::shared_ptr<Backbone::BaseBackbone> bb);
    void deinitilize();

    void setEngineConnected();
    void setEngineDisconnected();

    void try_send(RouterMessagePtr message);
    bool try_send(const int userId, RouterMessagePtr message);
    bool try_send(UserConfigPtr user, RouterMessagePtr message);

    UserConfigPtr getUser(const int id){
        return clientConfig[id];
    }

private:

    std::vector<std::shared_ptr<Backbone::BaseBackbone>> m_backbones;

    std::chrono::time_point<std::chrono::high_resolution_clock> start_time = std::chrono::high_resolution_clock::now();



    ix::WebSocketServer socket;
    std::map<int,UserConfigPtr> clientConfig;
    std::map<int,ix::WebSocket&> clientSockets;
    std::map<std::string,SubscriberList> subscriptions;

    std::mutex subs_mutex;

    // HACKY SOLUTION
    std::map<std::string,std::vector<int>> clientID_cash;


    void sendBufferMessageThread();

    void onTextMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg);
    void onOpenMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg);
    void onCloseMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg);

    void onRequest(UserConfigPtr user, std::shared_ptr<Request> msg);
    
    void onConfig(UserConfigPtr user, std::shared_ptr<Config> msg);

    void HandleSubscription(UserConfigPtr user, std::string topic);
    void HandleUnsubscription(UserConfigPtr user, std::string topic);

    google::protobuf::util::JsonParseOptions jsonOptions;
    

    using FactoryMap = std::unordered_map<std::string, std::function<MsgPtr()>>;
    static FactoryMap messageFactoryMap;

};


#endif