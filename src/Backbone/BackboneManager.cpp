#include "BackboneManager.hpp"
#include "Backbone.hpp"

using namespace Backbone;

void BackboneManager::registerBackbone(std::shared_ptr<Backbone> bb){
    if (bb->isPhysicsEngine() && getPhysicsEngine()){
        std::cerr << "Cant run two physics Interfaces" << std::endl;
        exit(EXIT_FAILURE);
    } 
    bb->setManager(this);
    // ID is index in array
    bb->setID(m_backbones.size());
    m_backbones.push_back(bb);
    bb->initilize();
    bb->connect();
    std::cout << "Registerd Backbone: " << bb->getName() << std::endl;
}

void BackboneManager::start() {
    for (auto bb : m_backbones){
        bb->start();
    }
}

// void BackboneManager::connect(std::string endpoint, EventCallback cb){
//     std::cout << "connecting to " << endpoint << std::endl;
//     m_socket->enpointEvents[endpoint].connect(cb);
// }

void BackboneManager::connectInternal(int recipient, std::string endpoint, InternalModifieCallback cb) {
    if (recipient >= m_backbones.size()) {
        std::cerr << "No backbone with ID ["<<recipient<<"]"<< std::endl; 
        return;
    }

    std::shared_ptr<Backbone> recipient_bb = m_backbones[recipient];
    
    // std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;

    InternalSubscriber sub;
    sub.endpoint = endpoint;
    sub.sender = nullptr;
    sub.recipient = recipient_bb;
    sub.cb = cb;

    m_interalSubs[endpoint].push_back(std::move(sub));
}

void BackboneManager::connectInternalPhysics(int recipient, std::string endpoint, InternalModifieCallback cb) {
    std::shared_ptr<Backbone> sender_bb = getPhysicsEngine();
    if (!sender_bb) {
        std::cerr << "No Physics Engine Found found" << std::endl;
        return;
    }

    if (recipient >= m_backbones.size()) {
        std::cerr << "No backbone with ID ["<<recipient<<"]"<< std::endl; 
        return;
    }

    std::shared_ptr<Backbone> recipient_bb = m_backbones[recipient];
    
    // std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;

    InternalSubscriber sub;
    sub.endpoint = endpoint;
    sub.sender = sender_bb;
    sub.recipient = recipient_bb;
    sub.cb = cb;

    m_interalSubs[endpoint].push_back(std::move(sub));
}

// void BackboneManager::connectInternal(std::string recipient, std::string sender,std::string endpoint, EventCallback cb) {
//     std::shared_ptr<Backbone> sender_bb = getByName(sender);
//     std::shared_ptr<Backbone> recipient_bb = getByName(recipient);
//     if (!sender_bb) {
//         std::cerr << "Sender ["<<sender<<"] not found" << std::endl;
//         return;
//     }

//     if (!recipient_bb) {
//         std::cerr << "Recipient ["<<recipient<<"] not found" << std::endl;
//         return;
//     }
    

//     InternalSubscriber sub;
//     sub.name = sender_bb->getName();
//     sub.id = sender_bb->getID();
//     sub.interface = true;
//     sub.recipient = recipient_bb;
//     if (sub.recipient){
//         m_interalSubs.push_back(sub);
//     }
// }

MsgPtr BackboneManager::internalRouting(size_t sender, std::string endpoint, MsgPtr msg){
    

    // std::cout << "internal routing callback " << endpoint << std::endl;


    auto subs = m_interalSubs.find(endpoint);
    if (subs == m_interalSubs.end()){return msg;}
    
    for (auto sub : subs->second){
        if (sub.sender && sub.sender->getID() != sender){continue;}
        // std::cout << "\tinternal routing callback " << endpoint << std::endl;
        sub.cb(endpoint,msg);

    }

    return msg;
}

std::shared_ptr<Backbone::Backbone> BackboneManager::getPhysicsEngine(){
    for (auto bb : m_backbones) {
        if (bb->isPhysicsEngine()) {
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

void BackboneManager::deinitilize(){
    for (auto bb : m_backbones) {
        bb->deinitilize();
    }
}