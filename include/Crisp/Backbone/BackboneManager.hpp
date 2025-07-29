#pragma once

// #include "Backbone.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/FileServer/FileServer.hpp"
#include "Crisp/Common/Logging.hpp"
#include <memory>
#include <string>
#include <optional>

namespace Backbone {

class BaseBackbone;

using InternalModifieCallback = std::function<void(const std::string&, MsgPtr)>;
using EngineConnectionSignal = rocket::signal<void()>;
 

class BackboneManager {
public:
    BackboneManager(std::shared_ptr<WebSocketWrapper> socket, std::shared_ptr<FileServer> fileServer) : m_socket(socket), m_fileServer(fileServer){}

    void registerBackbone(std::shared_ptr<BaseBackbone> bb);

    std::map<std::string,EventSignal>& namedEndpoints() {return m_socket->enpointEvents;}
    EventSignal& generalEndpoints() {return m_socket->generalEvent;}
    connectionSignal& openConnectionEvent() {return m_socket->openConnectionEvent;}
    connectionSignal& closeConnectionEvent() {return m_socket->closeConnectionEvent;}
    EngineConnectionSignal& engineConnectedEvent() {return this->engineConnectionSignal;}
    EngineConnectionSignal& engineDisconnectedEvent() {return this->engineDisconnectionSignal;}


    // void connectInternal(const Backbone*, std::string endpoint, EventCallback cb);
    // void connectInternal(const Backbone*, std::string sender,std::string endpoint, EventCallback cb);
    void connectInternalPhysics(int recipient,std::string endpoint, InternalModifieCallback cb);
    void connectInternal(int recipient, std::string endpoint, InternalModifieCallback cb);

    void start();

    // Direct sending prevents internal messages for now
    void send(size_t sender, UserConfigPtr user, RouterMessagePtr message) {
        m_socket->send(user,message);
    }

    void send(size_t sender, const int userId, RouterMessagePtr message) {
        m_socket->send(userId,message);
    }

    void send(size_t sender, RouterMessagePtr message) {
        m_socket->send(message);
    }

    // template <typename Msg, typename std::enable_if<std::is_base_of<google::protobuf::Message, Msg>::value, int>::type = 0>
    void send(size_t sender, UserConfigPtr user, MsgPtr message, std::string endpoint) {
        
        // LOG_INFO("Sending with internal routing " + endpoint);

        message = this->internalRouting(sender, endpoint, message);
        // message was blocked by internal callback
        if (!message){return;}

        // LOG_INFO("Sending to Socket");
        
        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        message->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint(endpoint);
        m_socket->send(user, outMsg);

    }

    void send(size_t sender, const int userId, MsgPtr message, std::string endpoint) {
        message = this->internalRouting(sender, endpoint, message);
        // message was blocked by internal callback
        if (!message){return;}

        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        message->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint(endpoint);
        m_socket->send(userId, outMsg);
    }

    void send(size_t sender, MsgPtr message, std::string endpoint) {
        message = this->internalRouting(sender, endpoint, message);
        
        // std::cout << "in backbone manager after internal" << std::endl;

        // message was blocked by internal callback
        if (!message){return;}

        // std::cout << "From ["<<sender<<"] "<< endpoint << std::endl;
        // std::cout << message->DebugString() << std::endl;

        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        message->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint(endpoint);
        m_socket->send(outMsg);
    }

    void sendInternal(UserConfigPtr user, RouterMessagePtr msg) {
        // std::cout << "Sedning internaly ["<<msg->endpoint()<<"]" << std::endl;
        m_socket->sendInternal(user,msg);
    }

    void deinitilize();

    std::weak_ptr<WebSocketWrapper> getSocket() {return this->m_socket;}

    std::shared_ptr<BaseBackbone> getPhysicsEngine();
    std::shared_ptr<BaseBackbone> getByName(std::string name);
    
private:

    MsgPtr internalRouting(size_t sender, std::string endpoint, MsgPtr msg);



    EngineConnectionSignal engineConnectionSignal;
    EngineConnectionSignal engineDisconnectionSignal;

    std::vector<std::shared_ptr<BaseBackbone>> m_backbones;
    
    // defines an internal 
    struct InternalSubscriber {
        std::string endpoint;
        std::shared_ptr<BaseBackbone> sender;
        std::shared_ptr<BaseBackbone> recipient;
        InternalModifieCallback cb;
    };
    // endpoint -> vector of internal subscribers for that message
    std::map<std::string,std::vector<InternalSubscriber>> m_interalSubs;

    std::shared_ptr<WebSocketWrapper> m_socket; 
    std::shared_ptr<FileServer> m_fileServer;
};
}