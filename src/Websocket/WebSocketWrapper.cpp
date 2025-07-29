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

using json = nlohmann::json;

unsigned constexpr const_hash(char const *input) {
    return *input ?
        static_cast<unsigned int>(*input) + 33 * const_hash(input + 1) :
        5381;
}

using namespace vrsim::msgs;

WebSocketWrapper::WebSocketWrapper(int port) : socket(port, "0.0.0.0") {
    LOG_INFO("Websocket Server hosted on 0.0.0.0:" + std::to_string(port));
    // socket.setOnClientMessageCallback([this](std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
    //     // Route the message to the appropriate function based on its type
    //     if (msg->type == ix::WebSocketMessageType::Open) {
    //         onOpenMessage(connectionState, webSocket, msg);
    //     } else if (msg->type == ix::WebSocketMessageType::Message) {
    //         onTextMessage(connectionState, webSocket, msg);
    //     } else if (msg->type == ix::WebSocketMessageType::Close) {
    //         onCloseMessage(connectionState, webSocket, msg);
    //     }
    //     else if (msg->type == ix::WebSocketMessageType::Error) {
    //         std::cerr << "[ERROR] " << msg->str << std::endl;
    //     }
    // });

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

void WebSocketWrapper::send(UserConfigPtr user, RouterMessagePtr message){
    if (!message) {
        LOG_ERROR("got nullptr message");
        return;
    };
    if (!try_send(user, message)){

    }
}

void WebSocketWrapper::send(const int userId, RouterMessagePtr message){
    if (!message) {
        LOG_ERROR("got nullptr message");
        return;
    };
    if (!try_send(userId, message)){

    }
}

// TODO send pending messages loop

std::string WebSocketWrapper::MessageToJson(RouterMessagePtr protobufMsg){
    std::string endpoint = protobufMsg->endpoint();
    std::string output;
    std::string endpoint_str = "\"endpoint\":\"" + endpoint +"\",";
    if (endpoint == "Scene/Get") {
        std::shared_ptr<Scene> msg = std::make_shared<Scene>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Scene/Change") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Pose/Get") {
        std::shared_ptr<Pose> msg = std::make_shared<Pose>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "PoseArray/Get") {
        std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Collision/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Collision/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Collision/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "CollisionAvg/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "CollisionAvg/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "CollisionAvg/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Hand/Get") {
        std::shared_ptr<HandStateArray> msg = std::make_shared<HandStateArray>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Hand/Left/Get") {
        std::shared_ptr<HandState> msg = std::make_shared<HandState>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Hand/Right/Get") {
        std::shared_ptr<HandState> msg = std::make_shared<HandState>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Skeleton/Get") {
        std::shared_ptr<SkeletonPose> msg = std::make_shared<SkeletonPose>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else if (endpoint == "Info") {
        std::shared_ptr<Response> msg = std::make_shared<Response>();
        msg->ParseFromString(protobufMsg->data());
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
    }
    else {
        LOG_ERROR(endpoint + " cant be turned to json");
        return "";

    }
    output.insert(1,endpoint_str);
    return output;
}


// TODO unneccessary back and forth conversion since the msg serializer is build like this
// might be an easiery workaround
RouterMessagePtr WebSocketWrapper::JsonToMessage(std::string msg) {
    
    RouterMessagePtr outMsg = std::make_shared<Router>();

    google::protobuf::util::JsonParseOptions options;
    options.ignore_unknown_fields = true;

    json j = json::parse(msg);

    // std::cout << j["data"].dump() << std::endl;
    if (!j.contains("data")) {
        throw std::invalid_argument("JSON does not contain a valid 'data' object.");
    }
    std::string endpoint = j["endpoint"];
    std::string dataMsg = j["data"].dump();
    std::string data;

    if (endpoint == "Scene/Set") {
        std::shared_ptr<Scene> msg = std::make_shared<Scene>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    if (endpoint == "Scene/Change") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Pose/Set") {
        std::shared_ptr<Pose> msg = std::make_shared<Pose>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "PoseArray/Set") {
        std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Body/Set") {
        std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Collision/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Collision/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Collision/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "CollisionAvg/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "CollisionAvg/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "CollisionAvg/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Hand/Set") {
        std::shared_ptr<HandState> msg = std::make_shared<HandState>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Skeleton/Set") {
        std::shared_ptr<SkeletonPose> msg = std::make_shared<SkeletonPose>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Request") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Physics/Joint/Create") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }
    else if (endpoint == "Physics/Joint/Destroy") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        msg->SerializeToString(&data);
    }

    else { }

    outMsg->set_data(data);
    outMsg->set_endpoint(endpoint);
    return outMsg;
}

MsgPtr WebSocketWrapper::JsonToMessage(std::string endpoint, std::string msg) {
    
    google::protobuf::util::JsonParseOptions options;
    options.ignore_unknown_fields = true;

    json j = json::parse(msg);

    // std::cout << j["data"].dump() << std::endl;
    // if (!j.contains("data")) {
    //     throw std::invalid_argument("JSON does not contain a valid 'data' object.");
    // }
    // std::string endpoint = j["endpoint"];
    std::string dataMsg = j.dump();

    if (endpoint == "Scene/Set") {
        std::shared_ptr<Scene> msg = std::make_shared<Scene>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    if (endpoint == "Scene/Change") {
        // std::cout << "Scene/Change" << std::endl;
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        // std::cout << msg->DebugString() << std::endl;
        return msg;
    }
    else if (endpoint == "Pose/Set") {
        std::shared_ptr<Pose> msg = std::make_shared<Pose>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "PoseArray/Set") {
        std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Body/Set") {
        std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Collision/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Collision/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Collision/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "CollisionAvg/Update") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "CollisionAvg/Started") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "CollisionAvg/Ended") {
        std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Hand/Set") {
        std::shared_ptr<HandState> msg = std::make_shared<HandState>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Skeleton/Set") {
        std::shared_ptr<SkeletonPose> msg = std::make_shared<SkeletonPose>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Request") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        
        return msg;
    }
    else if (endpoint == "Physics/Joint/Create") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }
    else if (endpoint == "Physics/Joint/Destroy") {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
        return msg;
    }

    else { }
    return nullptr;
    // outMsg->set_data(data);
    // outMsg->set_endpoint(endpoint);
    // return outMsg;
}

// MsgPtr WebSocketWrapper::JsonToMessage(std::string endpoint, std::string msg) {

//     google::protobuf::util::JsonParseOptions options;
//     options.ignore_unknown_fields = true;

//     json j = json::parse(msg);

//     std::string dataMsg = j.dump();

//     MsgPtr msg = messageFactoryMap[endpoint]();
//     google::protobuf::util::JsonStringToMessage(dataMsg, msg.get(), options);
//     return msg;

// }

// std::string WebSocketWrapper::MessageToJson(RouterMessagePtr protobufMsg){
//     std::string endpoint = protobufMsg->endpoint();
//     std::string output;
//     std::string endpoint_str = "\"endpoint\":\"" + endpoint +"\",";
//     MsgPtr msg = messageFactoryMap[endpoint]();
//     msg->ParseFromString(protobufMsg->data());
//     google::protobuf::util::JsonPrintOptions options;
//     options.always_print_primitive_fields = true;
//     google::protobuf::util::MessageToJsonString(*msg,&output,options);
    
// }

void WebSocketWrapper::send(RouterMessagePtr message){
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
        if (user->second->messageType == EncodingType::PROTOBUF){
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
        std::cerr << "Exception caught : " << e.what() << std::endl;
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
        if (user->messageType == EncodingType::PROTOBUF){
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
        std::cerr << "Exception caught : " << e.what() << std::endl;
        return false;
    }
}

void WebSocketWrapper::start() {
    auto res = socket.listen();
    if (!res.first) {
        // Error handling
        return;
    }

    // Per message deflate connection is enabled by default. It can be disabled
    // which might be helpful when running on low-power devices such as a Raspberry Pi
    // socket.disablePerMessageDeflate();

    // Run the socket in the background. Server can be stopped by calling socket.stop()
    socket.start();
}

void WebSocketWrapper::onTextMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
    if (connectionState->isTerminated()) {return;}

    // std::cout << "msg" << std::endl;

    RouterMessagePtr protobufMsg = std::make_shared<vrsim::msgs::Router>();
    if (!protobufMsg->ParseFromString(msg->str)) {
        protobufMsg = WebSocketWrapper::JsonToMessage(msg->str);
    }

    UserConfigPtr user = clientConfig.at(std::stoi(connectionState->getId()));
    protobufMsg->set_clientid(user->ID);
    sendInternal(user, protobufMsg);
}

void WebSocketWrapper::sendInternal(UserConfigPtr user, RouterMessagePtr msg){
    // return;

    // LOG_INFO("SENDING INTERNAL");

    if (!user || !msg){return;}
    this->enpointEvents[msg->endpoint()](user,msg);
    this->generalEvent(user,msg);

    if (msg->endpoint() == "Request") {
            std::shared_ptr<Request> outMsg = std::make_shared<Request>();
            outMsg->ParseFromString(msg->data());
            this->onRequest(user,outMsg);
    }   
    else if (msg->endpoint() == "Config") {
            std::cout << "Received Configuration" << std::endl;
            std::shared_ptr<Config> outMsg = std::make_shared<Config>();
            outMsg->ParseFromString(msg->data());
            this->onConfig(user,outMsg);
    }
    else if (msg->endpoint() == "VR/Enter"){
        std::shared_ptr<Request> outMsg = std::make_shared<Request>();
        outMsg->ParseFromString(msg->data());
        user->active = true;
        // setting inVR must be handled by the respective physics engine
    }
    else if (msg->endpoint() == "VR/Exit"){
        std::cout << "Exiting VR" << std::endl;
        user->inVR = false;
        user->active = false;
    }    

}

void WebSocketWrapper::onOpenMessage(std::shared_ptr<ix::ConnectionState> connectionState, ix::WebSocket& webSocket, const ix::WebSocketMessagePtr& msg) {
    
    EncodingType encodingType = EncodingType::JSON;
    InteractionType interactionType = InteractionType::PARTICIPANT;

    LOG_INFO("Headers:");
    for (auto it : msg->openInfo.headers)
    {
        if (it.first == "Encoding"){
            if (it.second == "Json"){encodingType = EncodingType::JSON;}
            else if (it.second == "Proto"){encodingType = EncodingType::PROTOBUF;}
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
    config->messageType = encodingType;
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
    this->send(config, outMsg);

    openConnectionEvent(config);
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

        this->enpointEvents["VR/Exit"](config,outMsg);
    }


    closeConnectionEvent(config);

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
    this->send(config, outMsg);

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
            this->send(user, outMsg);        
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
        this->send(user, outMsg);      
    }
}

void WebSocketWrapper::onConfig(UserConfigPtr user, std::shared_ptr<Config> msg){
    std::cout << "<<< Config >>>" << std::endl;
    for (auto & config : msg->configuration()){
        std::string key = config.first;
        if (key.rfind("userName", 0) == 0){
            std::cout << "Config for userName ->" << config.second << std::endl;
            user->userName = config.second;
        }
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

    std::cout << "Created subscriber at: " << subPtr.get() << std::endl;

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
