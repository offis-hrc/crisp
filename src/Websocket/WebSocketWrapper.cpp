#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include <functional>
#include <chrono>
#include <nlohmann/json.hpp>

#include <google/protobuf/util/json_util.h> 
#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "Request.pb.h"
#include "HandState.pb.h"
#include "Collision.pb.h"

#include "Crisp/Common/Logging.hpp"
#include "Crisp/Common/Time.hpp"
#include "Crisp/Backbone/Backbone.hpp"

#include "Crisp/Websocket/Statistics.hpp"

using json = nlohmann::json;

WebSocketWrapper::FactoryMap WebSocketWrapper::messageFactoryMap  = {
        // Outgoing
        {"Scene/Get", [](){ return std::make_shared<Scene>(); }},
        {"Scene/Change", [](){ return std::make_shared<Request>(); }},
        {"Pose/Get", [](){ return std::make_shared<Pose>(); }},
        {"PoseArray/Get", [](){ return std::make_shared<PoseArray>(); }},
        {"Collision/Update", [](){ return std::make_shared<CollisionArray>(); }},
        {"Collision/Started", [](){ return std::make_shared<CollisionArray>(); }},
        {"Collision/Ended", [](){ return std::make_shared<CollisionArray>(); }},
        {"CollisionAvg/Update", [](){ return std::make_shared<CollisionArray>(); }},
        {"CollisionAvg/Started", [](){ return std::make_shared<CollisionArray>(); }},
        {"CollisionAvg/Ended", [](){ return std::make_shared<CollisionArray>(); }},
        {"Hand/Get", [](){ return std::make_shared<HandStateArray>(); }},
        {"Hand/Left/Get", [](){ return std::make_shared<HandState>(); }},
        {"Hand/Right/Get", [](){ return std::make_shared<HandState>(); }},
        {"Skeleton/Get", [](){ return std::make_shared<SkeletonPose>(); }},
        {"Info", [](){ return std::make_shared<Response>(); }},
        // Ingoing
        {"VR/Enter", [](){ return std::make_shared<Request>(); }},
        {"VR/Exit", [](){ return std::make_shared<Request>(); }},
        {"Scene/Set", [](){ return std::make_shared<Scene>(); }},
        {"Scene/Change", [](){ return std::make_shared<Request>(); }},
        {"Pose/Set", [](){ return std::make_shared<Pose>(); }},
        {"PoseArray/Set", [](){ return std::make_shared<PoseArray>(); }},
        {"Body/Set", [](){ return std::make_shared<PoseArray>(); }},
        {"Hand/Set", [](){ return std::make_shared<HandState>(); }},
        {"Skeleton/Set", [](){ return std::make_shared<SkeletonPose>(); }},
        {"Request", [](){ return std::make_shared<Request>(); }},
    };    

unsigned constexpr const_hash(char const *input) {
    return *input ?
        static_cast<unsigned int>(*input) + 33 * const_hash(input + 1) :
        5381;
}

using namespace vrsim::msgs;

WebSocketWrapper::WebSocketWrapper(int port) : socket(port, "0.0.0.0") {
    LOG_INFO("Websocket Server hosted on 0.0.0.0:" + std::to_string(port));

    jsonOptions.ignore_unknown_fields = true;

    socket.setOnConnectionCallback([this](std::weak_ptr<ix::WebSocket> webSocket, std::shared_ptr<ix::ConnectionState> c) {
        // LOG_INFO("Connection event <" + c->getRemoteIp() + ">" + " ID " + c->getId());

        ix::WebSocket* webSocketRawPtr = webSocket.lock().get();
        webSocket.lock()->setOnMessageCallback([this, webSocketRawPtr, c](const ix::WebSocketMessagePtr& msg) {
            // Route the message to the appropriate function based on its type
            if (msg->type == ix::WebSocketMessageType::Open) {
                onOpenMessage(c, *(webSocketRawPtr), msg);
            } else if (msg->type == ix::WebSocketMessageType::Message) {
                onTextMessage(c, *(webSocketRawPtr), msg);
            } else if (msg->type == ix::WebSocketMessageType::Close) {
                onCloseMessage(c, *(webSocketRawPtr), msg);
            }
            else if (msg->type == ix::WebSocketMessageType::Error) {
                std::cerr << "[ERROR] " << msg->str << std::endl;
            }
        });

    });

    // connect the subscriber event
    // registerEventCallback("subscribe", &WebSocketWrapper::onSubscribe, this);
}

void WebSocketWrapper::update(){
    auto now = std::chrono::high_resolution_clock::now();
    // Last messages on specific endpoints
    std::lock_guard<std::mutex> lock(subs_mutex);
    for (auto endpoints = subscriptions.begin(); endpoints != subscriptions.end(); endpoints++)
    {
        for (auto subscriber : endpoints->second) {
            if (subscriber && subscriber->throttle.isThrottled && subscriber->throttle.lastMsg) {
                auto timeDelta = now - subscriber->throttle.lastSend;
                if ((std::chrono::duration_cast<std::chrono::milliseconds>(timeDelta) >= subscriber->throttle.waitPeriodMilli)){
                    if (try_send(subscriber->ClientID, subscriber->throttle.lastMsg)){
                        subscriber->throttle.lastSend = now;
                        subscriber->throttle.lastMsg = nullptr;
                    }
                }
            }
        }
    }
}

#define INTERNAL_ENDPOINT_ROUTER(ENDPOINT,MSG_TYPE, FUNCTION) \
else if (endpoint == ENDPOINT) { \
    std::shared_ptr<MSG_TYPE> cmsg = std::static_pointer_cast<MSG_TYPE>(message); \
    for (auto bb : m_backbones) { \
        if (bb->getID() == sender) {continue;} \
        bb->FUNCTION(config, cmsg); \
    } \
} \


void WebSocketWrapper::send(size_t sender, UserConfigPtr config, MsgPtr message, std::string endpoint) {

    Statistics::Instance()->message_count[endpoint] += 1;
    
    internal_routing(sender,config,message,endpoint);    
    // message was blocked by internal callback
    if (!message){return;}

    RouterMessagePtr outMsg = std::make_shared<Router>();
    std::string data;
    message->SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint(endpoint);
    if (config==nullptr) {
        this->try_send(outMsg);
    }
    else {
        this->try_send(config, outMsg);
    }

}

void WebSocketWrapper::internal_routing(size_t sender, UserConfigPtr config, MsgPtr message, std::string endpoint) {
        if (endpoint == "Time") {
        std::shared_ptr<Time> cmsg = std::static_pointer_cast<Time>(message);
        Timer::Get()->SetTime(cmsg->time());
        // std::cout << "Time received " << cmsg->time() << std::endl;
        for (auto bb : m_backbones) {
            if (bb->getID() == sender) {continue;}
            bb->receive_Time(config, cmsg);
        } 
    }

    INTERNAL_ENDPOINT_ROUTER("VR/Enter"             , Request       , receive_VR_Enter)
    INTERNAL_ENDPOINT_ROUTER("VR/Exit"              , Request       , receive_VR_Exit)
    INTERNAL_ENDPOINT_ROUTER("Request"              , Request       , receive_Request)
    INTERNAL_ENDPOINT_ROUTER("Pose/Set"             , Pose          , receive_Pose_Set)
    INTERNAL_ENDPOINT_ROUTER("PoseArray/Set"        , PoseArray     , receive_PoseArray_Set)
    INTERNAL_ENDPOINT_ROUTER("Skeleton/Set"         , SkeletonPose  , receive_Skeleton_Set)
    INTERNAL_ENDPOINT_ROUTER("Factory/Create"       , ModelMsg      , receive_Factory_Create)
    INTERNAL_ENDPOINT_ROUTER("Hand/Set"             , HandState     , receive_Hand_Set)
    INTERNAL_ENDPOINT_ROUTER("Body/Set"             , PoseArray     , receive_Body_Set)
    INTERNAL_ENDPOINT_ROUTER("Scene/Get"            , Scene,          receive_Scene_Get)
    INTERNAL_ENDPOINT_ROUTER("Pose/Get"             , Pose,           receive_Pose_Get)
    INTERNAL_ENDPOINT_ROUTER("PoseArray/Get"        , PoseArray,      receive_PoseArray_Get)
    INTERNAL_ENDPOINT_ROUTER("Hand/Get"             , HandStateArray, receive_Hand_Get)
    INTERNAL_ENDPOINT_ROUTER("Hand/Right/Get"       , HandState,      receive_Hand_Left_Get)
    INTERNAL_ENDPOINT_ROUTER("Hand/Left/Get"        , HandState,      receive_Hand_Right_Get)
    INTERNAL_ENDPOINT_ROUTER("Skeleton/Get"         , SkeletonPose,   receive_Skeleton_Get)
    INTERNAL_ENDPOINT_ROUTER("Collision/Started"    , CollisionArray, receive_Collision_Started)
    INTERNAL_ENDPOINT_ROUTER("Collision/Update"     , CollisionArray, receive_Collision_Update)
    INTERNAL_ENDPOINT_ROUTER("Collision/Ended"      , CollisionArray, receive_Collision_End)
    INTERNAL_ENDPOINT_ROUTER("CollisionAvg/Started" , CollisionArray, receive_CollisionAvg_Started)
    INTERNAL_ENDPOINT_ROUTER("CollisionAvg/Update"  , CollisionArray, receive_CollisionAvg_Update)
    INTERNAL_ENDPOINT_ROUTER("CollisionAvg/Ended"   , CollisionArray, receive_CollisionAvg_End)

    // std::cout << "INTERNAL ROUTING DONE " << std::endl;
}

MsgPtr WebSocketWrapper::JsonToMessage(std::string endpoint, std::string msgString) {

    google::protobuf::util::JsonParseOptions options;
    options.ignore_unknown_fields = true;

    json j = json::parse(msgString);

    std::string dataString = j["data"].dump();

    MsgPtr msg = messageFactoryMap[endpoint]();
    google::protobuf::util::JsonStringToMessage(dataString, msg.get(), options);
    return msg;

}

std::string WebSocketWrapper::MessageToJson(RouterMessagePtr protobufMsg){
    std::string endpoint = protobufMsg->endpoint();
    std::string output;
    std::string endpoint_str = "\"endpoint\":\"" + endpoint +"\",";
    MsgPtr msg = messageFactoryMap[endpoint]();
    msg->ParseFromString(protobufMsg->data());
    google::protobuf::util::JsonPrintOptions options;
    options.always_print_primitive_fields = true;
    google::protobuf::util::MessageToJsonString(*msg,&output,options);
    output.insert(1,endpoint_str);
    return output;
}

void WebSocketWrapper::try_send(RouterMessagePtr message){
    if (!message) {
        std::cout << "got nullptr message to send" << std::endl;
        return;
    };

    // LOG_INFO("SENDING IN SOCKET as " + message->endpoint());

    auto now = std::chrono::high_resolution_clock::now();
    // subs_mutex.lock();
    // std::lock_guard<std::mutex> lock(subs_mutex);
    // auto list = subscriptions[message->endpoint()];

    std::lock_guard<std::mutex> lock(subs_mutex);
    SubscriberList list = subscriptions[message->endpoint()];

    // subs_mutex.unlock();
    int index = -1;
    for (auto subscriber : list) {
        index += 1;
        if (!subscriber) {
            std::cerr << "Subscriber is null or invalid! (possibly dangling)" << std::endl;
            continue;;
        }

        if (!subscriber.get()) {
            std::cerr << "Subscriber shared_ptr is empty (get() returned nullptr)." << std::endl;
            continue;;
        }

        // if (subscriber.use_count()) {
        //     std::cerr << "Empty dangling subscriber for ["<<message->endpoint()<<"] at index " << index << "/" << list.size() << std::endl;
            
        //     // HACK SOLUTION create a new subscriber from cashed user id
        //     // delete subscriber;
        //     std::shared_ptr<Subscriber> subPtr = std::make_shared<Subscriber>();
        //     subPtr->ClientID = clientID_cash[message->endpoint()][index];
        //     subPtr->endpoint = message->endpoint();
        //     subPtr->throttle.isThrottled = true;
        //     subPtr->throttle.waitPeriodMilli = std::chrono::milliseconds(int(1000/180));
        //     subPtr->throttle.lastSend = std::chrono::high_resolution_clock::now();
        //     subPtr->throttle.lastMsg = nullptr;   
        //     this->subscriptions[message->endpoint()][index] = subPtr;

        //     // continue;
        // }

        Throttle& throttle = subscriber->throttle;
        if (throttle.isThrottled) {
            auto timeDelta = now - throttle.lastSend;
            if (!(std::chrono::duration_cast<std::chrono::milliseconds>(timeDelta) >= subscriber->throttle.waitPeriodMilli)){
                throttle.lastMsg = message;
                continue;
            }
        }
        if (try_send(subscriber->ClientID, message)){
            throttle.lastSend = now;
            throttle.lastMsg = nullptr;
        }

    }
}

bool WebSocketWrapper::try_send(const int userId, RouterMessagePtr message) {
    try{
        auto user = clientConfig.find(userId);
        if (user == clientConfig.end()){
            return false;
        }
        // ix::WebSocket& websocket = clientSockets.at(userId);
        auto websocket = clientSockets.find(userId);
        if (websocket == clientSockets.end()){

            return false;
        }
        message->set_clientid(userId);
        ix::ReadyState readyState = websocket->second.getReadyState();
        if ((readyState != ix::ReadyState::Open)) {
            return false;
        }
        if (user->second->messageType == MessageType::PROTOBUF){
            std::string data;
            message->SerializeToString(&data);
            websocket->second.sendBinary(data);
        }
        else {
            const std::string data = WebSocketWrapper::MessageToJson(message);
            websocket->second.sendText(data);
        }
        return true;
    }
    catch (std::exception& e){
        std::cerr << "Exception caught : " << e.what() << "  || " << userId<< std::endl;
        return false;
    }
}

bool WebSocketWrapper::try_send(UserConfigPtr user, RouterMessagePtr message) {
    try{
        message->set_clientid(user->ID);
        ix::WebSocket& websocket = clientSockets.at(user->ID);
        ix::ReadyState readyState = websocket.getReadyState();
        if ((readyState != ix::ReadyState::Open)) {
            return false;
        }
        if (user->messageType == MessageType::PROTOBUF){
            std::string data;
            message->SerializeToString(&data);
            websocket.sendBinary(data);
        }
        else {
            const std::string data = MessageToJson(message);
            websocket.sendText(data);
        }
        return true;
    }
    catch (std::exception& e){
        std::cerr << "Exception caught : " << e.what() << "  || " << user->ID << std::endl;
        return false;
    }
}

void WebSocketWrapper::deinitilize(){
    for (auto bb : m_backbones) {
        bb->deinitilize();
    }
}

void WebSocketWrapper::start() {
    for (auto bb : m_backbones){
            bb->pre_start();
            bb->start();
    }

    auto res = socket.listen();
    if (!res.first) {
        return;
    }

    // Per message deflate connection is enabled by default. It can be disabled
    // which might be helpful when running on low-power devices such as a Raspberry Pi
    // socket.disablePerMessageDeflate();

    // Run the socket in the background. Server can be stopped by calling socket.stop()
    socket.start();

}

#define ENDPOINT_ROUTER(ENDPOINT, MSG_TYPE, FUNCTION) \
do { \
    if (endpoint == ENDPOINT) { \
        std::shared_ptr<MSG_TYPE> msg = std::make_shared<MSG_TYPE>(); \
        if (isJson) { \
            google::protobuf::util::JsonStringToMessage(data, msg.get(), jsonOptions); \
        } \
        else if (!msg->ParseFromString(data)){ \
                std::cout << "Error parsing " << ENDPOINT << " message" << std::endl; \
                return; \
        } \
        for (auto bb : m_backbones) { \
            bb->FUNCTION(user, msg); \
        } \
        return;\
    } \
} while(0) \

void WebSocketWrapper::onTextMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {

    // Receive message and 
    if (connectionState->isTerminated()) {return;}
    RouterMessagePtr routerMsg = std::make_shared<vrsim::msgs::Router>();
    UserConfigPtr user = clientConfig.at(std::stoi(connectionState->getId()));
    routerMsg->set_clientid(user->ID);

    std::string endpoint;
    std::string data;
    bool isJson = false;

    if (routerMsg->ParseFromString(msg->str)) {
        endpoint = routerMsg->endpoint();
        data = routerMsg->data();
    }
    else{
        isJson = true;
        json j = json::parse(msg->str);

        if (!j.contains("data")) {
            throw std::invalid_argument("JSON does not contain a valid 'data' object.");
        }
        endpoint = j["endpoint"];
        data = j["data"].dump();
    }

    Statistics::Instance()->message_count[endpoint] += 1;
    
    ENDPOINT_ROUTER("VR/Enter"      , Request       , receive_VR_Enter);
    ENDPOINT_ROUTER("VR/Exit"       , Request       , receive_VR_Exit);
    ENDPOINT_ROUTER("Request"       , Request       , receive_Request);
    ENDPOINT_ROUTER("Pose/Set"      , Pose          , receive_Pose_Set);
    ENDPOINT_ROUTER("PoseArray/Set" , PoseArray     , receive_PoseArray_Set);
    ENDPOINT_ROUTER("Skeleton/Set"  , SkeletonPose  , receive_Skeleton_Set);
    ENDPOINT_ROUTER("Factory/Create", ModelMsg      , receive_Factory_Create);
    ENDPOINT_ROUTER("Hand/Set"      , HandState     , receive_Hand_Set);
    ENDPOINT_ROUTER("Body/Set"      , PoseArray     , receive_Body_Set);

    if (endpoint == "Request") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        if (isJson) {
            google::protobuf::util::JsonStringToMessage(data, msg.get(), jsonOptions); \
        }
        else if (!msg->ParseFromString(data)){
                std::cout << "Error parsing Request message" << std::endl; \
                return;
        }
        this->onRequest(user,msg);
    }

    if (endpoint == "Config") {
        std::shared_ptr<Config> msg = std::make_shared<Config>();
        if (isJson) {
            google::protobuf::util::JsonStringToMessage(data, msg.get(), jsonOptions); \
        }
        else if (!msg->ParseFromString(data)){
                std::cout << "Error parsing Config message" << std::endl; \
                return;
        }
        this->onConfig(user,msg);
    }
}

void WebSocketWrapper::onOpenMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
    
    MessageType messageType = MessageType::JSON;
    InteractionType interactionType = InteractionType::PARTICIPANT;

    LOG_INFO("Headers:");
    for (auto it : msg->openInfo.headers)
    {
        if (it.first == "Encoding"){
            if (it.second == "Json"){messageType = MessageType::JSON;}
            else if (it.second == "Proto"){messageType = MessageType::PROTOBUF;}
            std::cout << "\t" << it.first << ": " << it.second << std::endl;
        }
        else if (it.first == "Interaction"){
            if (it.second == "Spectator"){interactionType = InteractionType::SPECTATOR;}
            else if (it.second == "Participant"){interactionType = InteractionType::PARTICIPANT;}
            std::cout << "\t" << it.first << ": " << it.second << std::endl;
        }
    }


    // TODO Task to seperate user id and user name ?
    UserConfigPtr config = std::make_shared<UserConfig>(
        std::stoi(connectionState->getId()),
        connectionState
    );
    config->connected = true;
    config->messageType = messageType;
    config->interactionType = interactionType;

    clientConfig.emplace(config->ID  , config);
    clientSockets.emplace(config->ID , webSocket);


    std::cout << "New connection from client ID: " << config->ID << std::endl;
    
    std::shared_ptr<Response> respMsg = std::make_shared<Response>();
    respMsg->set_id(-30);
    respMsg->set_type("userEntered");
    respMsg->set_answer(std::to_string(config->ID));

    
    RouterMessagePtr outMsg = std::make_shared<Router>();
    std::string data;
    respMsg->SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Info");
    this->try_send(config, outMsg);

    for (auto bb : m_backbones){
        bb->receive_Client_Open_Connection(config);
    }


    // openConnectionEvent(config);
}

void WebSocketWrapper::onCloseMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
    
    if (connectionState->isTerminated()){
        return;
    }

    UserConfigPtr config = this->clientConfig.at(std::stoi(connectionState->getId()));
    connectionState->setTerminated();
    // closeConnectionEvent(config);
    LOG_INFO("Closed connection from client ID: " + std::to_string(config->ID));

    if (config->inVR) {
        std::shared_ptr<Request> respMsg = std::make_shared<Request>();
        respMsg->set_id(77);
        respMsg->set_type("VR/Exit");
        respMsg->set_ask(std::to_string(config->ID));

        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        respMsg->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint("VR/Exit");

        // this->enpointEvents["VR/Exit"](config,outMsg);
    }

    config->connected = false;

    // closeConnectionEvent(config);

    for (auto topic : config->subscribedTopics){
        this->HandleUnsubscription(config,topic);
    }


    std::shared_ptr<Response> respMsg = std::make_shared<Response>();
    respMsg->set_id(-30);
    respMsg->set_type("userExited");
    respMsg->set_answer(std::to_string(config->ID));
    
    RouterMessagePtr outMsg = std::make_shared<Router>();
    std::string data;
    respMsg->SerializeToString(&data);
    outMsg->set_data(data);
    outMsg->set_endpoint("Info");
    this->try_send(config, outMsg);

    for (auto bb : m_backbones){
        bb->receive_Client_Close_Connection(config);
    }

}

void WebSocketWrapper::onRequest(UserConfigPtr user, std::shared_ptr<Request> msg){
    if (msg->type() == "Subscribe")
    {
        this->HandleSubscription(user,msg->ask());
    }
    else if (msg->type() == "Unubscribe")
    {
        this->HandleUnsubscription(user,msg->ask());
    }
    else if (msg->type() == "Info")
    {
        std::shared_ptr<Response> respMsg = std::make_shared<Response>();
        
        // std::cout << "INFO REQUEST: " << msg->ask() << std::endl;

        if (msg->ask() == "userID") {
            respMsg->set_id(-30);
            respMsg->set_type("userID");
            respMsg->set_answer(std::to_string(user->ID));
    
            
            RouterMessagePtr outMsg = std::make_shared<Router>();
            std::string data;
            respMsg->SerializeToString(&data);
            outMsg->set_data(data);
            outMsg->set_endpoint("Info");
            this->try_send(user, outMsg);        
        }
        else if (msg->ask() == "userList") {
            std::cout << "user List request" << std::endl;
            std::string answer = "";
            for (auto& iter : clientConfig) {
                answer += std::to_string(iter.second->ID) + ";";
            }
            std::cout << "answer: " << answer << std::endl;
            respMsg->set_id(-30);
            respMsg->set_type("userList");
            respMsg->set_answer(answer);
        }

        else if (msg->ask() == "activeUserList") {
            std::cout << "active user List request\n" ;
            std::string answer = "";
            for (auto& iter : clientConfig) {
                std::cout << "Possible -> " << iter.second->ID << iter.second->inVR << std::endl;
                if (!iter.second->inVR) {continue;}
                answer += std::to_string(iter.second->ID) + ";";
            }
            std::cout << "\tanswer: " << answer << std::endl;
            respMsg->set_id(-30);
            respMsg->set_type("activeUserList");
            respMsg->set_answer(answer);
        }
        else {
            std::cout << "Unknown Msg ask " << msg->ask();
        }

        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        respMsg->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint("Info");
        this->try_send(user, outMsg);      
    }
}

void WebSocketWrapper::onConfig(UserConfigPtr user, std::shared_ptr<Config> msg){
    std::cout << "<<< Config >>>" << std::endl;
    for (auto & config : msg->configuration()){
        std::string key = config.first;
        else if (key.rfind("interactionType", 0) == 0){
            std::cout << "Config for interactionType ->" << config.second << std::endl;
            int val = std::stoi(config.second);
            if (val == 0 || val == 1){
                user->interactionType = static_cast<InteractionType>(val);
            }
        }
        else if (key.rfind("throttle", 0) == 0){
            std::chrono::milliseconds newWaitPeriod(std::stoi(config.second));
            std::size_t pos = key.find('-');
            if (pos == std::string::npos){
                std::cout << "Config for global throttle ->" << config.second << std::endl;
                user->throttle.waitPeriodMilli = newWaitPeriod;
            }
            else {
                key = key.substr(pos + 1); // Extract the substring after the separator
                std::cout << "Config for "<< key <<" throttle ->" << config.second << std::endl;
                std::lock_guard<std::mutex> lock(subs_mutex);
                for (auto subscriber : subscriptions[key]){
                    if (subscriber->ClientID == user->ID){
                        subscriber->throttle.waitPeriodMilli = newWaitPeriod;
                        std::cout << subscriber->endpoint << std::endl;
                        break;
                    }
                }
                
            }
        }
    }
    // std::map<std::string,std::string> configurations = msg->configuration(); 
}

void WebSocketWrapper::HandleSubscription(UserConfigPtr user, std::string topic){
    std::cout << "Subscribe Request from " << user->ID << " for topic " << topic << std::endl;
    std::lock_guard<std::mutex> lock(subs_mutex);

    for (auto subscription : this->subscriptions[topic]){
        if (subscription->ClientID == user->ID){
            std::cout << "Client already subscribed to " << topic << std::endl;
            return;
        }
    } 

    std::shared_ptr<Subscriber> subPtr = std::make_shared<Subscriber>();

    // std::cout << "Created subscriber at: " << subPtr.get() << std::endl;

    subPtr->ClientID = user->ID;
    subPtr->endpoint = topic;

    subPtr->throttle.isThrottled = true;
    
    // Base Frequenzy is 120 Hz
    subPtr->throttle.waitPeriodMilli = std::chrono::milliseconds(int(1000/180));
    subPtr->throttle.lastSend = std::chrono::high_resolution_clock::now();
    subPtr->throttle.lastMsg = nullptr;
    this->subscriptions[topic].push_back(subPtr);
    user->subscribedTopics.push_back(topic);

    //   hack
    clientID_cash[topic].push_back(user->ID);


}

void WebSocketWrapper::HandleUnsubscription(UserConfigPtr user, std::string topic){
    // std::cout << "Unubscribe Request from " << user->ID << " for topic " << topic << std::endl;
    std::lock_guard<std::mutex> lock(subs_mutex);
    subscriptions[topic].erase(
        std::remove_if(
            subscriptions[topic].begin(), 
            subscriptions[topic].end(), 
            [user](std::shared_ptr<Subscriber> sub) { return sub->ClientID == user->ID;}), 
            subscriptions[topic].end()
    );

}

void WebSocketWrapper::registerBackbone(std::shared_ptr<Backbone::BaseBackbone> bb) {
    
    // if (bb->isPhysicsEngine() && getPhysicsEngine()){
    //     std::cerr << "Cant run two physics Interfaces" << std::endl;
    //     exit(EXIT_FAILURE);
    // } 
    
    bb->setID(m_backbones.size());
    m_backbones.push_back(bb);
    bb->initilize();
    LOG_INFO("Registerd Backbone: " + bb->getName());
}

void WebSocketWrapper::setEngineConnected() {
    Timer::Get()->connected = true;
    for (auto bb : m_backbones){
        bb->receive_Engine_Open_Connection();
    }
}

void WebSocketWrapper::setEngineDisconnected(){
    Timer::Get()->connected = false;
    for (auto bb : m_backbones){
        bb->receive_Engine_Close_Connection();
    }
}