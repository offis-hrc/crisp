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

#include <gazebo/physics/BoxShape.hh>
#include <gazebo/physics/Collision.hh>
#include <gazebo/physics/Link.hh>
#include <gazebo/physics/Model.hh>
#include <gazebo/physics/World.hh>
#include <gazebo/physics/physics.hh>
#include <gazebo/transport/transport.hh>
#include <gazebo/msgs/msgs.hh>

#include "ControllerPlugin.hpp"

#include <chrono> 

using json = nlohmann::json;

using namespace gazebo;
GZ_REGISTER_MODEL_PLUGIN(ControllerPlugin)

/////////////////////////////////////////////////
void ControllerPlugin::Load(physics::ModelPtr _model, sdf::ElementPtr _sdf)
{
    this->model = _model;
    this->world = _model->GetWorld();
    this->physics = this->world->Physics();
    this->fixedJoint = physics->CreateJoint("fixed");

	this->palmLink = this->model->GetLink();

    userId = -1;
    if (_sdf->HasElement("ID")){
        userId = _sdf->Get<double>("ID");
    }

    handSide = "right";
    if (_sdf->HasElement("Hand")){
        handSide = _sdf->Get<std::string>("Hand");
    }
    this->is_right = (handSide.compare("right") == 0);

    if (_sdf->HasElement("maxForce")){
        maxForce = _sdf->Get<double>("maxForce");
    }

    // if (_sdf->HasElement("lerpThreshold")){
    //     lerpThresh = _sdf->Get<double>("lerpThreshold");
    // }

    if (_sdf->HasElement("stopThreshold")){
        stopThresh = _sdf->Get<double>("stopThreshold");
    }

    // std::cout << "------" << std::endl;
    // mass = this->model->GetLink()->GetInertial()->Mass();

    // Update Mass and Inertia for the desired maxForce

    // const double delta = this->physics->GetMaxStepSize();
    // const double d_max = 1.1;
    // mass = (maxForce * delta * delta)/(2*d_max);
    this->model->GetLink()->GetInertial()->SetMass(mass);
    
    // equation ixx = 0.083 * mass * (y*y + z*z)
    // double inertia = 0.083 * mass * (0.0128);
    // this->model->GetLink()->GetInertial()->SetIXX(inertia);
    // this->model->GetLink()->GetInertial()->SetIYY(inertia);
    // this->model->GetLink()->GetInertial()->SetIZZ(inertia);

    // std::cout << "Mass " << this->model->GetLink()->GetInertial()->Mass() << std::endl;
    // std::cout << "------" << std::endl;

    this->node = transport::NodePtr(new transport::Node());
    this->node->Init();

    this->updateStartConnection = event::Events::ConnectWorldUpdateEnd(
        std::bind(&ControllerPlugin::onWorldUpdateStart, this));
    this->updateEndConnection = event::Events::ConnectWorldUpdateEnd(
        std::bind(&ControllerPlugin::onWorldUpdateEnd, this));

    this->handStatetSubscriber = this->node->Subscribe(
        "~/hand/set",
        &ControllerPlugin::onHandStateMsg, this);
    this->handStatePublischer = this->node->Advertise<gazebo::msgs::GzString>("~/hand/get");

    std::string topic_name = "~/" + this->model->GetName() + "/contact";
    this->contactSubsriber = this->node->Subscribe(
            topic_name,
            &ControllerPlugin::onCollisionMsg, this);
    
    // for (auto collisionPtr : this->model->GetLink()->GetCollisions()){
    //     collisionPtr->GetSurface()->collideWithoutContact = true;
    //     std::cout << collisionPtr->GetName() << "  " << std::endl;
    // }
}


// On the start of the world update we caluclate the needed Force to reach our targ
void ControllerPlugin::onWorldUpdateStart(){

    // if (this->is_right) {std::system("clear");}

    this->model->GetLink()->SetTorque(ignition::math::Vector3d::Zero);
    this->model->GetLink()->SetForce(ignition::math::Vector3d::Zero);
    // ignition::math::Vector3d vel = this->model->GetLink()->WorldLinearVel ()
    // this->model->GetLink()->SetAngularVel(ignition::math::Vector3d::Zero);
    // this->model->GetLink()->SetLinearVel(ignition::math::Vector3d::Zero);

    ignition::math::Pose3d currentPose = this->model->WorldPose();

    // ========================
    // Update Force
    // ========================

    const ignition::math::Vector3d direction = (this->targetPose.Pos() - currentPose.Pos()).Normalized();
    distance = currentPose.Pos().Distance(this->targetPose.Pos());
    

    const double delta = this->physics->GetMaxStepSize();
    // double magnitude = (((2*mass*distance)/(delta*delta)))/5000;
    // const double magnitude = (2*mass*distance)/(delta*delta);
    // ignition::math::Vector3d force = magnitude * direction; 
    // magnitude = std::min(maxForce,magnitude);
    double magnitude = 2.0 * distance;
    ignition::math::Vector3d force = magnitude * direction;

    if (distance < this->stopThresh) {
        this->model->ResetPhysicsStates();
    }
    // else if (distance < lerpThresh) {
    //     // if (this->is_right) {std::cout << "Under Lerp distance" << std::endl;}
    //     this->model->GetLink()->SetForce((force * (distance)));
    // }
    else {
        // if (this->is_right) {std::cout << "Over Lerp distance" << std::endl;}
        this->model->GetLink()->SetForce(force);
    }


    // if (this->is_right) {
    //     std::cout << this->model->WorldPose().Pos() << " == " << this->targetPose.Pos() << std::endl;
    //     std::cout << distance << std::endl;
    //     std::cout << force << std::endl;
    //     std::cout << this->model->GetLink()->WorldForce() << std::endl;;
    // }

    ignition::math::Pose3d rotationPose(this->model->WorldPose().Pos(), this->targetPose.Rot());
    this->model->SetWorldPose(rotationPose);

    // ========================
    // Update Velocity
    // ========================
    // double delta = 1/this->physics->GetMaxStepSize(); 
    // ignition::math::Vector3d targetLinearVelocity = delta*(this->targetPose.Pos() - currentPose.Pos());

    // targetLinearVelocity.Min(ignition::math::Vector3d(this->moveLimit,this->moveLimit,this->moveLimit));
    // targetLinearVelocity.Max(ignition::math::Vector3d(-this->moveLimit,-this->moveLimit,-this->moveLimit));
    // // This, with the fixed joint, creates a strong force on any attached models
    // // To fix this maybe dont create a fixed joint but rather try to move the other object
    // // with an applied velocity?
    // this->model->SetLinearVel(targetLinearVelocity);///this->moveLimit);

}

void ControllerPlugin::onWorldUpdateEnd() {
    
    if (this->shouldGrab && !this->isGrabbing){
        auto timenow = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()); 
        // std::cout << ctime(&timenow) << " Should now be grabbing [" << this->grabedModelName << "]" <<std::endl;
        this->handleStartGrab();
    }
    else if (!this->shouldGrab && this->isGrabbing){
        auto timenow = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()); 
        // std::cout << ctime(&timenow) << " Should now let go [" << this->grabedModelName << "]" << std::endl;
        this->handleStopGrab();
    }

    // Snap real model back if it is to far from the controller
    double dist = this->model->WorldPose().Pos().Distance(this->targetPose.Pos());
    if (dist >= 0.5) {
        this->model->ResetPhysicsStates();
        this->model->SetWorldPose(this->targetPose);
    }

    // TODO, this is a bit of a hack as it resets the physics state when it notices, that the current
    // trajectory is not on track to reach the desired pose. A better solution would be to nudge the
    // velocity in the direction of the tagrget pose
    else {
        ignition::math::Vector3d targetDir = this->targetPose.Pos() - this->model->WorldPose().Pos();
        ignition::math::Vector3d currentDir = this->model->GetLink()->WorldLinearVel();
        if (targetDir.Dot(currentDir) < 0) {
            this->model->ResetPhysicsStates();
        }
    }

    // this->model->ResetPhysicsStates();
    // TODO test again if this can be in apply Force
    // if (contactResponse.dirty ){       
    //     contactResponse.link->ResetPhysicsStates();
    //     contactResponse.link->GetParentModel()->ResetPhysicsStates();
    //     contactResponse.link->SetForce(contactResponse.force);
    //     contactResponse.dirty = false;
    // }

    if (this->isGrabbing) {
        this->handleMoveGrab();
    }

    // TODO if Velocity or Forces get out of hand due to some weird interaction, restrict them here
    // Force normal behavior, if it gets to bad set velocities to 0 and set target position manualy.

    // TODO use current Position to send back a pose message to Client to set their visual hand position
    sendHandStateMsg();

    // ========================
    // Reset Current Forces
    // ========================

    // this->model->GetLink()->SetTorque(ignition::math::Vector3d::Zero);
    // this->model->GetLink()->SetForce(ignition::math::Vector3d::Zero);
    // this->model->ResetPhysicsStates();
    // this->model->GetLink()->ResetPhysicsStates();

}

void ControllerPlugin::sendHandStateMsg(){
    json j;
    ignition::math::Pose3d handPose = this->model->WorldPose();
    if (this->isGrabbing) {
        grabPose = grabedModel->WorldPose();
    }

    j["right"] = is_right;

    j["userID"] = userId;

    j["pose"]["position"]["x"] = handPose.Pos().X();
    j["pose"]["position"]["y"] = handPose.Pos().Y();
    j["pose"]["position"]["z"] = handPose.Pos().Z();

    j["pose"]["orientation"]["w"] = handPose.Rot().W();
    j["pose"]["orientation"]["x"] = handPose.Rot().X();
    j["pose"]["orientation"]["y"] = handPose.Rot().Y();
    j["pose"]["orientation"]["z"] = handPose.Rot().Z();

    // Populate the anchor JSON object
    j["anchor"]["position"]["x"] = grabPose.Pos().X();
    j["anchor"]["position"]["y"] = grabPose.Pos().Y();
    j["anchor"]["position"]["z"] = grabPose.Pos().Z();

    j["anchor"]["orientation"]["w"] = grabPose.Rot().W();
    j["anchor"]["orientation"]["x"] = grabPose.Rot().X();
    j["anchor"]["orientation"]["y"] = grabPose.Rot().Y();
    j["anchor"]["orientation"]["z"] = grabPose.Rot().Z();

    gazebo::msgs::GzString out_msg;
    out_msg.set_data(j.dump(4));
    this->handStatePublischer->Publish(out_msg);

}

void ControllerPlugin::onHandStateMsg(ConstGzStringPtr& msg){
    // std::cout << msg->data() << std::endl;
    json j = json::parse(msg->data());

    if (j["userID"].get<int>() != userId || j["right"].get<bool>() != is_right) {return;}
    // if (j["right"].get<bool>() != is_right) {return;}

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


    ignition::math::Vector3d posePosition2(
        j["anchor"]["position"]["x"].get<double>(),
        j["anchor"]["position"]["y"].get<double>(),
        j["anchor"]["position"]["z"].get<double>()
    );
    ignition::math::Quaterniond poseOrientation2(
        j["anchor"]["orientation"]["w"].get<double>(),
        j["anchor"]["orientation"]["x"].get<double>(),
        j["anchor"]["orientation"]["y"].get<double>(),
        j["anchor"]["orientation"]["z"].get<double>()
    );
    this->anchorPose = ignition::math::Pose3d(posePosition2, poseOrientation2);


    // std::cout << this->targetPose << std::endl;
}


// ===============================
// Grab Logic
// ===============================

void ControllerPlugin::handleStartGrab() {
    this->grabedModel = this->world->ModelByName(grabedModelName);
    if (!this->grabedModel){
        std::cout << "Cant find model with name '"<< this->grabedModelName<< "'" << std::endl;
        return;
    }

    // Change to msg->anchor
    // ignition::math::Pose3d diff = grabedModel->GetLink()->WorldPose() - this->palmLink->WorldPose();
    // this->fixedJoint->Load(this->palmLink, grabedModel->GetLink(), diff);
    // this->fixedJoint->Init();
    // this->fixedJoint->Update();

    // TODO test without collision for
    for (auto link : this->grabedModel->GetLinks()){
        link->SetCollideMode("ghost");
        // link->SetKinematic(true);
    }

    // TODO try Attach to models plainly  
    this->fixedJoint->Attach(this->palmLink, grabedModel->GetLink());


    std::cout << handSide << " Attaching: " << grabedModel->GetName() << std::endl; 
    this->isGrabbing = true;
    initGrabPose = grabedModel->WorldPose();
}

void ControllerPlugin::handleStopGrab() {
    if (!this->isGrabbing) {return;}
    
    this->fixedJoint->Detach();

    physics::LinkPtr grabLink = this->grabedModel->GetLink();
    if (grabLink){
        ignition::math::Vector3d direction = this->model->WorldLinearVel();
        double magnitude = direction.Length();
        ignition::math::Vector3d force = direction * (std::min(magnitude,100.0)*this->maxThrowForce)/100.0;
        grabLink->ResetPhysicsStates();
        grabLink->GetParentModel()->ResetPhysicsStates();
        grabLink->SetForce(force);
    }
    this->fixedJoint->Update();

    isGrabbing = false;

    for (auto link : this->grabedModel->GetLinks()){
        link->SetCollideMode("all");
        // link->SetKinematic(false);
    }

    std::cout << handSide << " Detaching: " << grabedModel->GetName() << std::endl;
    this->isGrabbing = false;
    // grabedModel = nullptr;
}

// TODO implement
void ControllerPlugin::handleMoveGrab(){
    // TODO check if current pose is approx anchor pose
    // ignition::math::Pose3 grabPose(grabedModel->WorldPose());
    // ignition::math::Pose3 r_anchorPose(anchorPose);
    // grabPose.Round(2);
    // r_anchorPose.Round(2);
    // if (grabPose == r_anchorPose) {
    //     return;
    // }
    // std::cout << "Current Grab Pose " << grabPose << std::endl;
    if (!this->grabedModel){
        return;
    }

    ignition::math::Quaterniond delta = anchorPose.Rot();
    ignition::math::Quaterniond r_delta = anchorPose.Rot();
    r_delta.Round(3);
    ignition::math::Quaterniond zero_eq;
    zero_eq.Euler(1.570,0,0);
    if (delta == zero_eq) {
        return;
    }
    // std::cout << "Delta "   << (zero_eq - delta) << std::endl;
    ignition::math::Pose3d t_grabPose = grabedModel->WorldPose().RotatePositionAboutOrigin(delta);

    // TODO fix delta properly sending over

}


// ===============================
// Custom Collision Response
// ===============================


void ControllerPlugin::onCollisionMsg(ConstContactsPtr &msg) {
    for (auto contact : msg->contact()) {
        if (shouldProcess(contact.collision1())){
            physics::LinkPtr col = boost::dynamic_pointer_cast<physics::Collision>(world->EntityByName(contact.collision1()))->GetLink();
            // std::cout << "1: " << col->GetScopedName() << std::endl;
            
            if (collideLink) {
                if (collideLink->GetId() == col->GetId()) {
                    std::cout << "try to tmp attach " << collideLink->GetScopedName() << std::endl;
                }
            }
            // std::cout << this->model->GetLink()->WorldForce() << std::endl;
            ignition::math::Vector3d direction = -1 * msgs::ConvertIgn(contact.normal(0));
            // double magnitude = this->model->WorldLinearVel().Length() + 0.05;
            if (!col->IsStatic()) {
                // double magnitude = std::min(distance,maxPushForce);
                applyForce(col,direction,distance);
            }

            // applyCounterForce(col1,-1*direciton, contact.depth());
        }
        else if (shouldProcess(contact.collision2())){
            physics::LinkPtr col = boost::dynamic_pointer_cast<physics::Collision>(world->EntityByName(contact.collision2()))->GetLink();
            // std::cout << "2: " << col->GetScopedName() << std::endl;
            
            if (collideLink) {
                if (collideLink->GetId() == col->GetId()) {
                    std::cout << "try to tmp attach " << collideLink->GetScopedName() << std::endl;
                }
            }
            // std::cout << this->model->GetLink()->WorldForce() << std::endl;
            ignition::math::Vector3d direction = -1 * msgs::ConvertIgn(contact.normal(0));
            // double magnitude = this->model->WorldLinearVel().Length() + 0.05;
            if (!col->IsStatic()) {
                // double magnitude = std::min(distance,maxPushForce);
                applyForce(col,direction,distance);
            }

            // applyCounterForce(col1,-1*direciton, contact.depth());
        }
    }
}

void ControllerPlugin::onOtherHandCollisionMsg(ConstContactsPtr &msg){
    for (auto contact : msg->contact()) {
        if (shouldProcess(contact.collision1())){
            collideLink = boost::dynamic_pointer_cast<physics::Collision>(world->EntityByName(contact.collision2()))->GetLink();
        }
        else if (shouldProcess(contact.collision2())){
            collideLink = boost::dynamic_pointer_cast<physics::Collision>(world->EntityByName(contact.collision1()))->GetLink();
        }
    }
}

bool ControllerPlugin::shouldProcess(const std::string &name){
    // std::string col2 = msg.collision2();

    // TODO check if model is static ?

    // TODO Should they be able to collide woth different bodies ? 
    if (name.rfind("body_" + this->userId, 0) == 0){
        return false;
    }
    if (name.rfind("left_hand_", 0) == 0){
        return false;
    }
    if (name.rfind("right_hand_", 0) == 0){
        return false;
    }
    return true;
}

void ControllerPlugin::applyForce(
    const physics::LinkPtr link, 
    const ignition::math::Vector3d direction, 
    const double magnitude
){
    double factor = std::min(magnitude,maxPushForce);
    // double factor = this->minPushForce + (clamped*(this->maxPushForce-this->minPushForce))/100.0;
    ignition::math::Vector3d force = ((direction).Normalized() * factor);
    // std::cout << "Pushing with a force of ["<<factor<<"] => " << force << "\n" << link->WorldForce() << std::endl;
    contactResponse.dirty = true;
    contactResponse.link = link;
    contactResponse.force = force; 
    // std::cout << link->GetScopedName() << std::endl;
    // std::cout << ">>" << direction << "=" << force.Length() << std::endl;
    // link->SetAngularVel(ignition::math::Vector3d::Zero);
    // link->SetLinearVel(ignition::math::Vector3d::Zero);
}

void ControllerPlugin::applyCounterForce(
    const physics::LinkPtr link, 
    const ignition::math::Vector3d direction, 
    const double magnitude
){

    // update linear velocity
    double delta = 1/this->physics->GetMaxStepSize();
    // double delta = 1/0.01; 
    ignition::math::Vector3d targetLinearVelocity = delta*(direction*magnitude);
    this->model->SetLinearVel(targetLinearVelocity);

}