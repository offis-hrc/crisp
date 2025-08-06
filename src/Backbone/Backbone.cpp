#include "Crisp/Backbone/Backbone.hpp"

using namespace vrsim::msgs;
using namespace Backbone;

void BaseBackbone::connect() {
    // m_manager->namedEndpoints()["VR/Enter"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->userEnterVRCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["VR/Exit"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->userExitVRCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Scene/Change"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->onChangeScene(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Pose/Set"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Pose>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->setPose(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["PoseArray/Set"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<PoseArray>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->setPoseArray(user, typed);
    //     }
    // });

    // // FIXME for some reason self = shared_from_this() leads to a memory corruption error so we use this->
    // m_manager->namedEndpoints()["Skeleton/Set"].connect([&](UserConfigPtr user, RouterMessagePtr msg) {
    //     // const auto& info = typeid(this);
    //     auto typed = std::make_shared<SkeletonPose>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         this->setSkeletonPose(user,typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Factory/Create"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<ModelMsg>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->createModelCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Hand/Set"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<HandState>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->setHandStateCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Body/Set"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<PoseArray>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->setBodyStateCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Request"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->requestMsgCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Physics/Joint/Create"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->createJointCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["Physics/Joint/Destory"].connect([self = shared_from_this()](UserConfigPtr user, RouterMessagePtr msg) {
    //     auto typed = std::make_shared<Request>();
    //     if (msg && typed->ParseFromString(msg->data())) {
    //         self->destroyJointCallback(user, typed);
    //     }
    // });

    // m_manager->namedEndpoints()["VR/Enter"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::userEnterVRCallback, this
    // ));
    // m_manager->namedEndpoints()["VR/Exit"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::userExitVRCallback, this
    // ));

    // m_manager->namedEndpoints()["Scene/Change"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::onChangeScene, this
    // ));

    // m_manager->namedEndpoints()["Pose/Set"].connect(BaseBackbone::createMessageSerializer<Pose>(
    //     &BaseBackbone::setPose, this
    // ));
    // m_manager->namedEndpoints()["PoseArray/Set"].connect(BaseBackbone::createMessageSerializer<PoseArray>(
    //     &BaseBackbone::setPoseArray, this
    // ));

    // m_manager->namedEndpoints()["Skeleton/Set"].connect(BaseBackbone::createMessageSerializer<SkeletonPose>(
    //     &BaseBackbone::setSkeletonPose, this
    // ));

    // m_manager->namedEndpoints()["Factory/Create"].connect(BaseBackbone::createMessageSerializer<ModelMsg>(
    //     &BaseBackbone::createModelCallback, this
    // ));

    // m_manager->namedEndpoints()["Hand/Set"].connect(BaseBackbone::createMessageSerializer<HandState>(
    //     &BaseBackbone::setHandStateCallback, this
    // ));

    // // TODO move logic to Skeleton/Set
    // m_manager->namedEndpoints()["Body/Set"].connect(BaseBackbone::createMessageSerializer<PoseArray>(
    //     &BaseBackbone::setBodyStateCallback, this
    // ));

    // m_manager->namedEndpoints()["Request"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::requestMsgCallback, this
    // ));
    
    // m_manager->namedEndpoints()["Physics/Joint/Create"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::createJointCallback, this
    // ));

    // m_manager->namedEndpoints()["Physics/Joint/Destroy"].connect(BaseBackbone::createMessageSerializer<Request>(
    //     &BaseBackbone::destroyJointCallback, this
    // ));

    // m_manager->generalEndpoints().connect(
    //     std::bind(&BaseBackbone::genericMsgCallback, this, std::placeholders::_1, std::placeholders::_2)
    // );
    // m_manager->openConnectionEvent().connect(std::bind(&BaseBackbone::clientOpenConnectionCallback, this, std::placeholders::_1));
    // m_manager->closeConnectionEvent().connect(std::bind(&BaseBackbone::clientCloseConnectionCallback, this, std::placeholders::_1));
};

// void BaseBackbone::setManager(BackboneManager* manager) {this->m_manager = manager;}
void BaseBackbone::setID(const int id) {this->id = id;}
int BaseBackbone::getID(){return this->id;}

// void BaseBackbone::connectInternalPhysics(std::string endpoint, InternalModifieCallback cb) {
//     if (m_manager != nullptr) {
//         m_manager->connectInternalPhysics(this->getID(), endpoint, cb);
//     }
//     else {
//         m_internal_physics_connections.push_back({endpoint, cb});
//     }
// }
    
// void BaseBackbone::connectInternal(std::string endpoint, InternalModifieCallback cb) {
//     if (m_manager != nullptr) {
//         m_manager->connectInternal(this->getID(), endpoint, cb);
//     }
//     else {
//         m_internal_connections.push_back({endpoint, cb});
//     }
// }

void BaseBackbone::pre_start() {
    // for (auto& pair : m_internal_physics_connections){
    //     m_manager->connectInternalPhysics(this->getID(), pair.first, pair.second);
    // }
    // for (auto& pair : m_internal_connections){
    //     m_manager->connectInternal(this->getID(), pair.first, pair.second);
    // }
}


// void BaseBackbone::send(UserConfigPtr user, RouterMessagePtr message) {
//     // this->m_manager->send(getID(), user, message);
// }
// void BaseBackbone::send(RouterMessagePtr message) {
//     // this->m_manager->send(getID(), message);
// }
// void BaseBackbone::send(const int userId, RouterMessagePtr message) {
//     // this->m_manager->send(getID(),userId, message);
// }

// void BaseBackbone::send(UserConfigPtr user, MsgPtr message, std::string endpoint) {
//     // this->m_manager->send(getID(), user, message, endpoint);
// }
// void BaseBackbone::send(MsgPtr message, std::string endpoint) {
//     // std::cout << "Sending Message on " << endpoint << std::endl;
//     // this->m_manager->send(getID(), message, endpoint);
// }
// void BaseBackbone::send(const int userId, MsgPtr message, std::string endpoint) {
//     // this->m_manager->send(getID(),userId, message, endpoint);
// }

// =======================
// interface of functions 
// to publish messages
// =======================

// // Enpoint [Scene/Get]
// void BaseBackbone::publishSceneUpdate(std::shared_ptr<Scene> msg) {
//     // lastScene = msg;
//     // this->send(msg,"Scene/Get");
// }

// // Enpoint [Pose/Get]
// void BaseBackbone::publishPoseUpdate(std::shared_ptr<Pose> msg) {
//     // this->send(msg,"Pose/Get");
// }

// // Enpoint [PoseArray/Get]
// void BaseBackbone::publishPoseArrayUpdate(std::shared_ptr<PoseArray> msg) {
//     // LOG_INFO("Sending PoseArray/Get");
//     // this->send(msg,"PoseArray/Get");
// }

// // Enpoint [Hand/Get]
// void BaseBackbone::publishGenerelHandUpdate(std::shared_ptr<HandStateArray> msg) {
//     // this->send(msg,"Hand/Get");
// }


// // Enpoint [Hand/Right/Get]
// void BaseBackbone::publishRightHandUpdate(std::shared_ptr<HandState> msg, bool local) {
//     // if (!local){
//     //     std::cout << "publish local" << std::endl;
//     //     this->send(msg->userid(), msg, "Hand/Right/Get");
//     // }
//     // else {
//     //     this->send(msg, "Hand/Right/Get");
//     // }
// }

// // Enpoint [Hand/Left/Get]
// void BaseBackbone::publishLeftHandUpdate(std::shared_ptr<HandState> msg, bool local) {
//     // if (!local){
//     //     this->send(msg->userid(), msg,"Hand/Left/Get");
//     // }
//     // else {
//     //     this->send(msg, "Hand/Left/Get");
//     // }
// }

// // Enpoint [Skeleton/Get]
// void BaseBackbone::publishSkeletonUpdate(std::shared_ptr<SkeletonPose> msg) {
//     // this->send(msg, "Skeleton/Get");
// }