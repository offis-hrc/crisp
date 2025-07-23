#include "Crisp/Backbone/BackboneManager.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "Crisp/Common/Logging.hpp"

using namespace Backbone;

void BackboneManager::registerBackbone(std::shared_ptr<BaseBackbone> bb){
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
    LOG_INFO("Registerd Backbone: " + bb->getName());
}

void BackboneManager::start() {
    for (auto bb : m_backbones){
        bb->pre_start();
        bb->start();
    }
}

void BackboneManager::connectInternal(int recipient, std::string endpoint, InternalModifieCallback cb) {
    if (recipient >= m_backbones.size()) {
        std::cerr << "No backbone with ID ["<<recipient<<"]"<< std::endl; 
        return;
    }

    // std::shared_ptr<BaseBackbone> recipient_bb = m_backbones[recipient];
    
    // std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;

    InternalSubscriber sub;
    sub.endpoint = endpoint;
    sub.sender = nullptr;
    sub.cb = cb;
    if (recipient < m_backbones.size() && recipient >= 0) {
        std::shared_ptr<BaseBackbone> recipient_bb = m_backbones[recipient];
        sub.recipient = recipient_bb;
        std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;
        // std::cerr << "No backbone with ID ["<<recipient<<"]"<< std::endl; 
    }

    m_interalSubs[endpoint].push_back(std::move(sub));
}

void BackboneManager::connectInternalPhysics(int recipient, std::string endpoint, InternalModifieCallback cb) {
    std::shared_ptr<BaseBackbone> sender_bb = getPhysicsEngine();
    if (!sender_bb) {
        std::cerr << "No Physics Engine Found found" << std::endl;
        return;
    }

    
    
    // std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;
    
    InternalSubscriber sub;
    sub.endpoint = endpoint;
    sub.sender = sender_bb;
    sub.cb = cb;
    if (recipient < m_backbones.size() && recipient >= 0) {
        std::shared_ptr<BaseBackbone> recipient_bb = m_backbones[recipient];
        sub.recipient = recipient_bb;
        std::cout << "["<<recipient_bb->getName()<<"]" << " Internal subscriber on " << endpoint << std::endl;
        // std::cerr << "No backbone with ID ["<<recipient<<"]"<< std::endl; 
    }

    m_interalSubs[endpoint].push_back(std::move(sub));
}

// void BackboneManager::connectInternal(std::string recipient, std::string sender,std::string endpoint, EventCallback cb) {
//     std::shared_ptr<BaseBackbone> sender_bb = getByName(sender);
//     std::shared_ptr<BaseBackbone> recipient_bb = getByName(recipient);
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

    // for (auto const& [key, val] : m_interalSubs){
    //     std::cout << "KEY: " << key << std::endl;
    // }

    if (subs == m_interalSubs.end()){return msg;}
    for (auto sub : subs->second){
        // std::cout << "\n\tinternal routing callback " << endpoint << std::endl;
        if (sub.sender && sub.sender->getID() != sender){continue;}
        sub.cb(endpoint,msg);

    }

    return msg;
}

std::shared_ptr<BaseBackbone> BackboneManager::getPhysicsEngine(){
    for (auto bb : m_backbones) {
        if (bb->isPhysicsEngine()) {
            return bb;
        }
    }
    return nullptr;
}

std::shared_ptr<BaseBackbone> BackboneManager::getByName(std::string name) {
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