/*
 * Copyright (C) 2018 Open Source Robotics Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
*/

#include <ignition/math/Vector3.hh>
#include <nlohmann/json.hpp>

#include <gazebo/physics/Actor.hh>
#include <gazebo/physics/BoxShape.hh>
#include <gazebo/physics/Collision.hh>
#include <gazebo/physics/Link.hh>
#include <gazebo/physics/Model.hh>
#include <gazebo/physics/World.hh>
#include <gazebo/physics/physics.hh>
#include <gazebo/transport/transport.hh>
#include <gazebo/msgs/msgs.hh>

#include "BodyPlugin.hpp"

#include <chrono> 

using json = nlohmann::json;

using namespace gazebo;
GZ_REGISTER_MODEL_PLUGIN(BodyPlugin)

/////////////////////////////////////////////////
BodyPlugin::BodyPlugin()
{
}

/////////////////////////////////////////////////
void BodyPlugin::Load(physics::ModelPtr _model, sdf::ElementPtr _sdf)
{
    this->model = _model;
    this->world = _model->GetWorld();
    this->physics = this->world->Physics();

    userId = "default";
    if (_sdf->HasElement("ID")){
        userId = _sdf->Get<std::string>("ID");
    }
    // std::cout << "My user ID " << userId << std::endl; 

    for (auto linkPtr : this->model->GetLinks()){
        for (auto collisionPtr : linkPtr->GetCollisions()){
            collisionPtr->GetSurface()->collideWithoutContact = true;
            // std::cout << collisionPtr->GetName() << "  " << std::endl;
        }
    }


    this->node = transport::NodePtr(new transport::Node());
    this->node->Init();


    this->updateStartConnection = event::Events::ConnectWorldUpdateEnd(
        std::bind(&BodyPlugin::onWorldUpdateStart, this));
    this->updateEndConnection = event::Events::ConnectWorldUpdateEnd(
        std::bind(&BodyPlugin::onWorldUpdateEnd, this));

    this->bodyStatetSubscriber = this->node->Subscribe(
        "~/"+userId+"/body/set",
        &BodyPlugin::onBodyMsg, this);

    std::string topic_name = "~/" + this->model->GetName() + "/contact";
    this->contactSubsriber = this->node->Subscribe(
            topic_name,
            &BodyPlugin::onCollisionMsg, this);

    // for (auto link : this->model->GetLinks()) {
    //     std::string topic_name = "~/" + this->model->GetName() + "/" + link->GetName() + "/" + link->GetName() + "_contact";
    //     auto contactSubsriber = this->node->Subscribe(
    //         topic_name,
    //         &BodyPlugin::onCollisionMsg, this);
    //     this->contactSubsribers.push_back(contactSubsriber);
    // }
    // this->handStatePublischer = this->node->Advertise<gazebo::msgs::GzString>("~/hand/get");
}


void BodyPlugin::onWorldUpdateEnd() {
}


void BodyPlugin::onWorldUpdateStart(){

    ignition::math::Pose3d currentPose = this->model->WorldPose();

    poseMapMutex.lock();
    std::map<std::string,ignition::math::Pose3d> tmpMap(this->targetPoseMap);
    poseMapMutex.unlock();

    for (auto it = tmpMap.begin(); it!=tmpMap.end(); it++){
        physics::LinkPtr link = this->model->GetLink(it->first);
        if (!link) {std::cout << "cant find " << it->first << std::endl;continue;}
        link->SetWorldPose(it->second);
    }

    // ignition::math::Pose3d rotationPose(currentPose.Pos(), this->targetPose.Rot());
    // this->model->SetWorldPose(rotationPose);

    // // update linear velocity
    // double delta = 1/this->model->GetWorld()->Physics()->GetMaxStepSize();
    // ignition::math::Vector3d lin_velocity = delta*(this->targetPose.Pos() - currentPose.Pos());
    // this->model->SetLinearVel(lin_velocity/this->velocityDempaning);

    // // update angular velocity
    // // https://mariogc.com/post/angular-velocity-quaternions/
    // double x = currentPose.Rot().X();
    // double y = currentPose.Rot().Y();
    // double z = currentPose.Rot().Z();
    // double w = currentPose.Rot().W();
    // double dx = this->targetPose.Rot().X();
    // double dy = this->targetPose.Rot().Y();
    // double dz = this->targetPose.Rot().Z();
    // double dw = this->targetPose.Rot().W();
    // ignition::math::Vector3d ang_velocity(
    //     2*delta * (w*dx - x*dw - y*dz + z*dy),
    //     2*delta * (w*dy + x*dz - y*dw - z*dx),
    //     2*delta * (w*dz - x*dy + y*dx - z*dw)
    // );
    // this->model->SetAngularVel(ang_velocity/this->velocityDempaning);
    
}

void BodyPlugin::onBodyMsg(ConstPose_VPtr& msg){
    // std::cout << msg->DebugString() << std::endl;
    poseMapMutex.lock();
    for (auto pose_msg : msg->pose()){
        ignition::math::Pose3d pose = msgs::ConvertIgn(pose_msg);
        this->targetPoseMap[pose_msg.name()] = pose;
    }
    poseMapMutex.unlock();
    // std::cout << msg->pose(0).name() << " -- " << std::endl;
}

void BodyPlugin::onCollisionMsg(ConstContactsPtr & msg) {
    // std::cout << msg->contact() << std::endl;
    for (auto contact : msg->contact()) {
        if (isSelfCollide(contact)){
            continue;
        }
        handleContact(contact);
    }
}

bool BodyPlugin::isSelfCollide(const msgs::Contact &msg) {
    const std::string col1 = msg.collision1();
    const std::string col2 = msg.collision2();
    return (col1.find("hand_Left_" + userId) != std::string::npos ||
            col2.find("hand_Left_" + userId) != std::string::npos ||
            col1.find("hand_Right_" + userId) != std::string::npos ||
            col2.find("hand_Right_" + userId) != std::string::npos
        );
}

void BodyPlugin::handleContact(const msgs::Contact &msg) {
    std::string col1 = msg.collision1();
    std::string col2 = msg.collision2();
    //std::cout << "col1 ["<< col1 << "]\tcol2 ["<< col2 <<"]" << std::endl;
}