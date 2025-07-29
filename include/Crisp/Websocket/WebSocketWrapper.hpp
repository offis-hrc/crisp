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

#include <google/protobuf/message.h>
#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "Request.pb.h"
#include "Config.pb.h"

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

class WebSocketWrapper {
public:

    WebSocketWrapper(int port);
    ~WebSocketWrapper() {
        socket.stop();
    }

    std::string timeStr() {
        auto now = std::chrono::high_resolution_clock::now();
        auto t = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4) << t.count();
        return oss.str();
    }

    void start();
    void send(UserConfigPtr user, RouterMessagePtr message);
    void send(const int userId, RouterMessagePtr message);
    void send(RouterMessagePtr message);

    void update();

    connectionSignal openConnectionEvent;
    connectionSignal closeConnectionEvent;
    EventSignal generalEvent;
    std::map<std::string,EventSignal> enpointEvents;

    static std::string MessageToJson(RouterMessagePtr msg);
    static RouterMessagePtr JsonToMessage(std::string msg);
    static MsgPtr JsonToMessage(std::string endpoint, std::string msg);


    void sendInternal(UserConfigPtr user, RouterMessagePtr msg);

private:

    std::chrono::time_point<std::chrono::high_resolution_clock> start_time = std::chrono::high_resolution_clock::now();

    bool try_send(const int userId, RouterMessagePtr message);
    bool try_send(UserConfigPtr user, RouterMessagePtr message);
    // std::mutex SendMutex;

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
    // std::map<std::string,int> stats;

    // using ProtobufFactoryFn = std::function<MsgPtr()>;
    // const std::unordered_map<std::string, ProtobufFactoryFn> messageFactoryMap = {
    //     {"Scene/Get", [](){ return std::make_shared<Scene>(); }},
    //     {"Scene/Change", [](){ return std::make_shared<Request>(); }},
    //     {"Pose/Get", [](){ return std::make_shared<Pose>(); }},
    //     {"PoseArray/Get", [](){ return std::make_shared<PoseArray>(); }},
    //     {"Collision/Update", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"Collision/Started", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"Collision/Ended", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"CollisionAvg/Update", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"CollisionAvg/Started", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"CollisionAvg/Ended", [](){ return std::make_shared<CollisionArray>(); }},
    //     {"Hand/Get", [](){ return std::make_shared<HandStateArray>(); }},
    //     {"Hand/Left/Get", [](){ return std::make_shared<HandState>(); }},
    //     {"Hand/Right/Get", [](){ return std::make_shared<HandState>(); }},
    //     {"Skeleton/Get", [](){ return std::make_shared<SkeletonPose>(); }},
    //     {"Info", [](){ return std::make_shared<Response>(); }},
    // };    

};


#endif