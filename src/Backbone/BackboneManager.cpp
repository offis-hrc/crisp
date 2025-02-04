#include "BackboneManager.hpp"
#include "Backbone.hpp"

using namespace Backbone;

void BackboneManager::registerBackbone(std::shared_ptr<Backbone> bb){
    if (bb->isInterface() && getInterface()){
        std::cerr << "Cant run two physics Interfaces" << std::endl;
        exit(EXIT_FAILURE);
    } 
    bb->setManager(this);
    bb->setID(m_backbones.size());
    m_backbones.push_back(bb);
    bb->connect();
    bb->initilize();
    std::cout << "Registerd Backbone: " << bb->getName() << std::endl;
}



// void BackboneManager::connect(std::string endpoint, EventCallback cb){
//     std::cout << "connecting to " << endpoint << std::endl;
//     m_socket->enpointEvents[endpoint].connect(cb);
// }

void BackboneManager::connectInternal(std::string recipient, std::string endpoint, EventCallback cb) {
    std::shared_ptr<Backbone> sender_bb = getInterface();
    if (!sender_bb) {
        std::cerr << "No Interface found" << std::endl;
        return;
    }
    InternalSubscriber sub;
    sub.name = sender_bb->getName();
    sub.id = sender_bb->getID();
    sub.interface = true;
    sub.recipient = getByName(recipient);
    if (sub.recipient){
        m_interalSubs.push_back(sub);
    }
}

void BackboneManager::connectInternal(std::string recipient, std::string sender,std::string endpoint, EventCallback cb) {
    std::shared_ptr<Backbone> sender_bb = getByName(sender);
    if (!sender_bb) {
        std::cerr << "No Interface found" << std::endl;
        return;
    }
    InternalSubscriber sub;
    sub.name = sender_bb->getName();
    sub.id = sender_bb->getID();
    sub.interface = true;
    sub.recipient = getByName(recipient);
    if (sub.recipient){
        m_interalSubs.push_back(sub);
    }
}


void BackboneManager::send(UserConfigPtr user, RouterMessagePtr message){
    m_socket->send(user, message);
}
void BackboneManager::send(const int userId, RouterMessagePtr message) {
    m_socket->send(userId, message);
}
void BackboneManager::send(RouterMessagePtr message) {
    m_socket->send(message);
}


std::shared_ptr<Backbone::Backbone> BackboneManager::getInterface(){
    for (auto bb : m_backbones) {
        if (bb->isInterface()) {
            return bb;
        }
    }
    return nullptr;
}

std::shared_ptr<Backbone::Backbone> BackboneManager::getByName(std::string name) {
    for (auto bb : m_backbones) {
        if (bb->getName() == name) {
            return bb;
        }
    }
    return nullptr;
}