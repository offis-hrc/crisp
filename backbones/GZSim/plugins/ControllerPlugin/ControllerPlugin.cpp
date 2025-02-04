#include <string>
#include <gz/common/Console.hh>

#include <gz/plugin/Register.hh>
#include <gz/transport.hh>

#include <nlohmann/json.hpp>

#include "ControllerPlugin.hpp"

using json = nlohmann::json;


IGNITION_ADD_PLUGIN(
    VRSimPlugin::ControllerPlugin,
    gz::sim::System,
    VRSimPlugin::ControllerPlugin::ISystemConfigure,
    VRSimPlugin::ControllerPlugin::ISystemPreUpdate,
    VRSimPlugin::ControllerPlugin::ISystemPostUpdate)

using namespace VRSimPlugin;
using namespace gz;

void ControllerPlugin::Configure(const gz::sim::Entity &_id,
                            const std::shared_ptr<const sdf::Element> &_sdf,
                            gz::sim::EntityComponentManager &_ecm,
                            gz::sim::EventManager &_eventMgr) 
{

    
    transport::NodeOptions opts;
    opts.SetNameSpace("vrsim");
    this->node = std::make_unique<transport::Node>(opts);

    userID = -1;
    if (_sdf->HasElement("ID")){
        userID = _sdf->Get<double>("ID");
    }

    std::string handSide = "right";
    if (_sdf->HasElement("Hand")){
        handSide = _sdf->Get<std::string>("Hand");
    }
    this->is_right = (handSide.compare("right") == 0);

    std::cout << "== Hand Initilization ==" << std::endl;
    std::cout << "\tID:\t" << userID << std::endl;
    std::cout << "\tHand:\t" << handSide << std::endl;
    std::cout << "========================" << std::endl;

    this->model = gz::sim::Model(_id);
    this->mocapLink = sim::Link(this->model.LinkByName(_ecm, "mocap"));
    this->collisionLink = sim::Link(this->model.LinkByName(_ecm, "collision"));


    this->mocapLink.EnableVelocityChecks(_ecm, true);
    this->mocapLink.EnableAccelerationChecks(_ecm, true);

    auto worldEntity = _ecm.EntityByComponents(sim::components::World());
    this->world = gz::sim::World(worldEntity);



    // std::optional< std::string> name = this->collisionLink.Name(_ecm);
    // if (name){
    //     std::cout << *name << std::endl;
    // }
    // for (auto n : this->collisionLink.Name(_ecm)) {
    //     std::cout << n << std::endl;
    // }

    // gz::sim::components::DetachableJointInfo info;
    // info.parentLink = 

                                        
    // 1 create a physics joint


    // get sdf settings


    // create subscriberand publicher
    this->node->Subscribe<ControllerPlugin,gz::msgs::StringMsg>(
            "hand/set",
            &ControllerPlugin::onHandStateMsg,
            this
    );

    pub = this->node->Advertise<gz::msgs::StringMsg>("hand/get");

    auto handStatePublisher = this->node->Advertise<gz::msgs::StringMsg>("vrsim/hand/get");

}

std::vector<std::string> split(std::string s, std::string delimiter) {
    size_t pos_start = 0, pos_end, delim_len = delimiter.length();
    std::string token;
    std::vector<std::string> res;

    while ((pos_end = s.find(delimiter, pos_start)) != std::string::npos) {
        token = s.substr (pos_start, pos_end - pos_start);
        pos_start = pos_end + delim_len;
        res.push_back (token);
    }

    res.push_back (s.substr (pos_start));
    return res;
}

void ControllerPlugin::PreUpdate(const gz::sim::UpdateInfo &_info,
                gz::sim::EntityComponentManager &_ecm)
{

    this->mocapLink.SetLinearVelocity(_ecm, gz::math::Vector3d::Zero);

    if (_info.paused) {return;}

    math::Pose3d currentPose = worldPose(this->model.Entity(), _ecm);

    math::Vector3d delta = (targetPose - currentPose).Pos() * 2;

    gz::math::Pose3d rotationPose(currentPose.Pos(), targetPose.Rot());
    _ecm.SetComponentData<gz::sim::components::WorldPoseCmd>(this->model.Entity(), rotationPose);
    this->mocapLink.SetLinearVelocity(_ecm,delta);


    // ===== Starting Grab =====
    if (this->shouldGrab && !this->isGrabbing){

        // First Option, grabed a Model

        this->grabedEntity = sim::kNullEntity;

        std::vector<std::string> names = split(grabedModelName,"::");

        auto e = _ecm.EntityByComponents(sim::components::Name(names[0]));
        auto grabedModel = sim::Model(e);
        if (grabedModel.Valid(_ecm)){
            std::cout << "Grabbing ["<<grabedModelName<<"]"<<std::endl;
            this->grabedEntity = grabedModel.CanonicalLink(_ecm);
            createJoint(_ecm,this->grabedEntity);
            return;
        }

        if (this->grabedEntity == sim::kNullEntity){
            std::cerr << "Error finding grabed Entity ["<<grabedModelName<<"]" << std::endl;
        }
    }

    // ===== Stopping Grab =====
    else if (!this->shouldGrab && this->isGrabbing){

        if (sim::kNullEntity == this->grabedEntity || sim::kNullEntity == this->grabJoint){
            std::cerr << "Cant detach from null entities [Grab Entity] or [Grab Joint]" << std::endl;
        }

        _ecm.RequestRemoveEntity(this->grabJoint);
        this->grabJoint = sim::kNullEntity;
        this->grabedEntity = sim::kNullEntity;

        this->isGrabbing = false;
    }


}

void ControllerPlugin::createJoint(gz::sim::EntityComponentManager &_ecm, gz::sim::Entity entity) {
    this->grabJoint = _ecm.CreateEntity();
    _ecm.CreateComponent(
        this->grabJoint,
        sim::components::DetachableJoint({
                this->collisionLink.Entity(), 
                entity,
                "fixed"}
            )
        );
    this->isGrabbing = true;
    initGrabPose = worldPose(entity, _ecm);
}

void ControllerPlugin::PostUpdate(const gz::sim::UpdateInfo &_info,
            const gz::sim::EntityComponentManager &_ecm){

    handPose = worldPose(this->model.Entity(), _ecm);

    if (this->isGrabbing){
        grabPose = worldPose(this->grabedEntity, _ecm);
    }

    sendHandStateMsg();

}


void ControllerPlugin::onHandStateMsg(const gz::msgs::StringMsg& msg) {
    
    
    // std::cout << msg.data() << std::endl;
    json j = json::parse(msg.data());
    
    if (
        // j["userID"].get<int>() != userId || 
        j["right"].get<bool>() != is_right) {return;}
    
    ignition::math::Vector3d posePosition1(
        j["pose"]["position"]["x"].get<double>(),
        j["pose"]["position"]["y"].get<double>(),
        j["pose"]["position"]["z"].get<double>()
    );
    ignition::math::Quaterniond poseOrientation1(
        j["pose"]["orientation"]["w"].get<double>(),
        j["pose"]["orientation"]["x"].get<double>(),
        j["pose"]["orientation"]["y"].get<double>(),
        j["pose"]["orientation"]["z"].get<double>()
    );
    this->targetPose = ignition::math::Pose3d(posePosition1, poseOrientation1);

	shouldGrab = j["grabbing"].get<bool>();
    grabedModelName = j["grabedObject"].get<std::string>();

}


void ControllerPlugin::sendHandStateMsg(){
    json j;

    j["right"] = is_right;

    j["userID"] = userID;

    j["pose"]["position"]["x"] = handPose.Pos().X();
    j["pose"]["position"]["y"] = handPose.Pos().Y();
    j["pose"]["position"]["z"] = handPose.Pos().Z();

    j["pose"]["orientation"]["w"] = handPose.Rot().W();
    j["pose"]["orientation"]["x"] = handPose.Rot().X();
    j["pose"]["orientation"]["y"] = handPose.Rot().Y();
    j["pose"]["orientation"]["z"] = handPose.Rot().Z();

    // Populate the anchor JSON object
    if (this->isGrabbing) {
        
        j["anchor"]["position"]["x"] = grabPose.Pos().X();
        j["anchor"]["position"]["y"] = grabPose.Pos().Y();
        j["anchor"]["position"]["z"] = grabPose.Pos().Z();

        j["anchor"]["orientation"]["w"] = grabPose.Rot().W();
        j["anchor"]["orientation"]["x"] = grabPose.Rot().X();
        j["anchor"]["orientation"]["y"] = grabPose.Rot().Y();
        j["anchor"]["orientation"]["z"] = grabPose.Rot().Z();
    }

    gz::msgs::StringMsg out_msg;
    out_msg.set_data(j.dump(4));

    this->pub.Publish(out_msg);

}