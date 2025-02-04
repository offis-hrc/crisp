#pragma once

// #include "Backbone.hpp"
#include "Websocket/WebSocketWrapper.hpp"
#include "FileServer/FileServer.hpp"
#include <memory>

namespace Backbone {

class Backbone;


class BackboneManager {
public:
    BackboneManager(std::shared_ptr<WebSocketWrapper> socket, std::shared_ptr<FileServer> fileServer) : m_socket(socket), m_fileServer(fileServer){}

    void registerBackbone(std::shared_ptr<Backbone> bb);

    std::map<std::string,EventSignal>& namedEndpoints() {return m_socket->enpointEvents;}
    EventSignal& generalEndpoints() {return m_socket->generalEvent;}
    connectionSignal& openConnectionEvent() {return m_socket->openConnectionEvent;}
    connectionSignal& closeConnectionEvent() {return m_socket->closeConnectionEvent;}

    // void connect(std::string endpoint, EventCallback cb);

    // without backbone name, we subcribe to the interface
    void connectInternal(std::string recipient, std::string endpoint, EventCallback cb);
    void connectInternal(std::string recipient, std::string sender,std::string endpoint, EventCallback cb);

    void send(UserConfigPtr user, RouterMessagePtr message);
    void send(const int userId, RouterMessagePtr message);
    void send(RouterMessagePtr message);

private:

    std::shared_ptr<Backbone> getInterface();

    std::shared_ptr<Backbone> getByName(std::string name);

    struct InternalSubscriber {
        std::string name;
        bool interface;
        int id;
        std::shared_ptr<Backbone> recipient;
    };

    std::vector<std::shared_ptr<Backbone>> m_backbones;

    std::vector<InternalSubscriber> m_interalSubs;

    std::shared_ptr<WebSocketWrapper> m_socket; 
    std::shared_ptr<FileServer> m_fileServer;
};
}