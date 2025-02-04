#include <ignition/math/Pose3.hh>
#include "gazebo/physics/physics.hh"
#include "gazebo/common/common.hh"
#include "gazebo/gazebo.hh"
#include "gazebo/msgs/MsgFactory.hh"
#include <ignition/math/Matrix4.hh>
#include <ignition/math/Quaternion.hh>
#include <gazebo/physics/World.hh>
#include <gazebo/physics/physics.hh>

#include "PhysicsInterfacePlugin.hpp"

#include <nlohmann/json.hpp>

using namespace gazebo;
using json = nlohmann::json;

// TODO Functionality:
//  - [x] Apply Force
//  - [x] Clear Force
//  - [] Create/Destory Joints


void PhysicsInterface::Load(physics::WorldPtr _parent, sdf::ElementPtr /*_sdf*/)
{
    this->world = _parent;
    this->physics = this->world->Physics();
    this->node = transport::NodePtr(new transport::Node());
    this->node->Init();

    this->clearForceSub = this->node->Subscribe(
        "~/force/clear",
        &PhysicsInterface::_onClearForce, this);

    this->applyForceSub = this->node->Subscribe(
        "~/force/apply",
        &PhysicsInterface::_onClearForce, this);

    this->createJointSub = this->node->Subscribe(
        "~/joint/create",
        &PhysicsInterface::_onCreateJoint, this);


    this->destroyJointSub = this->node->Subscribe(
        "~/joint/destroy",
        &PhysicsInterface::_onDestroyJoint, this);

    std::cout << ">> Started Physics Interface" << std::endl;
}
//     printf("Hello World!\n");


//     this->updateConnection = event::Events::ConnectWorldUpdateBegin(
//         std::bind(&PhysicsInterface::OnUpdate, this));
//     pub = node->Advertise<gazebo::msgs::Pose>("~/pose_example");

// }

// void PhysicsInterface::OnUpdate() {
//     // Generate a pose
//     ignition::math::Pose3d pose(1, 2, 3, 4, 5, 6);

//     // Convert to a pose message
//     gazebo::msgs::Pose msg;
//     gazebo::msgs::Set(&msg, pose);

//     pub->Publish(msg);
// }

void PhysicsInterface::_onCreateJoint(ConstGzStringPtr& s_msg) {
    
    auto joint_array = this->parseMsg(s_msg);
    std::vector<physics::LinkPtr> links;
    for (auto msg : joint_array) {
        const auto ret = getLinks(msg);

        ret[0]->GetParentModel()->SetStatic(true);
        ret[1]->GetParentModel()->SetStatic(true);
        ret[0]->ResetPhysicsStates();
        ret[0]->GetParentModel()->ResetPhysicsStates();
        ret[1]->ResetPhysicsStates();
        ret[1]->GetParentModel()->ResetPhysicsStates();

        processJointMsg(ret[0],ret[1],msg);

        links.push_back(ret[0]);
        links.push_back(ret[1]);
    }

    // We dont know how the joint creation effects the physics, so we reset the 
    // state multiple times to be sure no unexpected behavior occurse
    for (auto link : links) {
        if (link) {
            link->ResetPhysicsStates();
            link->GetParentModel()->ResetPhysicsStates();
            link->GetParentModel()->SetStatic(false);
        }
    } 
}

std::vector<physics::LinkPtr> PhysicsInterface::getLinks(const msgs::Joint &msg){


    physics::EntityPtr parent_entity = this->world->EntityByName(msg.parent());

    if (!parent_entity) {
        std::cout << "Child Link [" << msg.parent() <<"] not found" << std::endl;
        return {nullptr, nullptr};
    }

    physics::LinkPtr parent_link;


    if (parent_entity->HasType(physics::Entity::EntityType::LINK)) {
        parent_link = boost::dynamic_pointer_cast<physics::Link>(parent_entity);
    }
    else if (parent_entity->HasType(physics::Entity::EntityType::MODEL)){
        parent_link = boost::dynamic_pointer_cast<physics::Model>(parent_entity)->GetLinks()[0];
    }
    else {
        std::cout << "Parent Link [" << msg.parent() <<"] not found" << std::endl;
        return {nullptr, nullptr};
    }


    physics::EntityPtr child_entity = this->world->EntityByName(msg.child());
    if (!child_entity) {
        std::cout << "Child Link [" << msg.child() <<"] not found" << std::endl;
        return {nullptr, nullptr};
    }
    
    physics::LinkPtr child_link;

    if (child_entity->HasType(physics::Entity::EntityType::LINK)) {
        child_link = boost::dynamic_pointer_cast<physics::Link>(child_entity);
    }
    else if (child_entity->HasType(physics::Entity::EntityType::MODEL)){
        child_link = boost::dynamic_pointer_cast<physics::Model>(child_entity)->GetLinks()[0];
    }
    else {
        std::cout << "Child Link [" << msg.child() <<"] not found" << std::endl;
        return {nullptr, nullptr};
    }

    return {parent_link,child_link};

}

void PhysicsInterface::processJointMsg(physics::LinkPtr parent_link, physics::LinkPtr child_link, const msgs::Joint &msg) {

    std::cout << "Received msg: " << msg.DebugString() << std::endl;

    physics::JointPtr joint;

    switch (msg.type())
    {
    case msgs::Joint::REVOLUTE:
        std::cout << "REVOLUTE not supported yet" << std::endl;
        return;
        break;

    case msgs::Joint::REVOLUTE2:
        std::cout << "REVOLUTE2 not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::PRISMATIC:
        std::cout << "PRISMATIC not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::UNIVERSAL:
        std::cout << "UNIVERSAL not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::BALL:
        std::cout << "BALL not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::SCREW:
        std::cout << "SCREW not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::GEARBOX:
        std::cout << "GEARBOX not supported yet" << std::endl;
        return ;
        break;

    case msgs::Joint::FIXED:
        joint = physics->CreateJoint("fixed");
        break;

    default:
        break;
    }

    joint->SetName(msg.name());
    joint->Attach(parent_link, child_link);
    
    // joint->SetAnchor(parent_link->WorldPose().Pos());

    // reset resulting physics State
    parent_link->ResetPhysicsStates();
    parent_link->GetParentModel()->ResetPhysicsStates();
    child_link->ResetPhysicsStates();
    child_link->GetParentModel()->ResetPhysicsStates();

    jointMap.emplace(msg.name(),joint);

    return;

}

std::vector<msgs::Joint> PhysicsInterface::parseMsg(ConstGzStringPtr& s_msg) {
    
    json data = json::parse(s_msg->data());

    std::vector<msgs::Joint> joint_array;

    for (auto& [key, j] : data.items()) {

        msgs::Joint msg;
        // parent name
        msg.set_parent(j["parent"]);
        // child name
        msg.set_child(j["child"]);
        // type
        if (j["type"] == "REVOLUTE") {
            msg.set_type(msgs::Joint::REVOLUTE);
        }
        else if (j["type"] == "REVOLUTE2") {
            msg.set_type(msgs::Joint::REVOLUTE2);
        }
        else if (j["type"] == "PRISMATIC") {
            msg.set_type(msgs::Joint::PRISMATIC);
        }
        else if (j["type"] == "UNIVERSAL") {
            msg.set_type(msgs::Joint::UNIVERSAL);
        }
        else if (j["type"] == "BALL") {
            msg.set_type(msgs::Joint::BALL);
        }
        else if (j["type"] == "GEARBOX") {
            msg.set_type(msgs::Joint::GEARBOX);
        }
        else if (j["type"] == "FIXED") {
            msg.set_type(msgs::Joint::FIXED);
        }
        else {
            msg.set_type(msgs::Joint::FIXED);
        }

        // name
        msg.set_name(key);
        joint_array.push_back(msg);
    }

    return joint_array;
}

void PhysicsInterface::_onDestroyJoint(ConstGzStringPtr& msg) {
    // String encoding joint_name::parent_name::child_name
    //boost::dynamic_pointer_cast<physics::Joint>(this->world->EntityByName(msg->data()));
    physics::JointPtr joint = jointMap[msg->data()] ;
    if (joint) {
        joint->Detach();
    }
    else {
        std::cout << "[PI] " << "Cant find joint " << msg->data() << std::endl;
    }

}



void PhysicsInterface::_onClearForce(ConstGzStringPtr& msg) {
    std::string link_name = msg->data();
    physics::LinkPtr link =  boost::dynamic_pointer_cast<physics::Link>(this->world->EntityByName(link_name));
    if (!link) {
        std::cout << "[PI] " << "Cant find link " << link_name << std::endl;
        return;
    }
    link->ResetPhysicsStates();
} 

void PhysicsInterface::_onApplyForce(ConstTwistPtr& msg){
    if (!msg->has_header()) {
        std::cout << "[PI] " << msg->DebugString() << std::endl; 
        return;
    }
    std::string link_name = msg->header().str_id();
    physics::LinkPtr link =  boost::dynamic_pointer_cast<physics::Link>(this->world->EntityByName(link_name));
    if (!link) {
        std::cout << "[PI] " << "Cant find link " << link_name << std::endl;
        return;
    }


    ignition::math::Vector3d linear  = msgs::ConvertIgn(msg->linear());
    ignition::math::Vector3d angular = msgs::ConvertIgn(msg->angular());

    link->SetWorldTwist(linear,angular, true);
    
}