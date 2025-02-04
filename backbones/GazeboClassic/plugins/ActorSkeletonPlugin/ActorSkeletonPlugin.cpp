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

#include <gazebo/physics/Actor.hh>
#include <gazebo/physics/BoxShape.hh>
#include <gazebo/physics/Collision.hh>
#include <gazebo/physics/Link.hh>
#include <gazebo/transport/transport.hh>
#include <gazebo/msgs/msgs.hh>

#include "ActorSkeletonPlugin.hpp"

using namespace gazebo;
GZ_REGISTER_MODEL_PLUGIN(ActorSkeletonPlugin)

// void TraverseTree(common::SkeletonNode* node)
// {
//     // Print the name of the node
//     // std::cout << "Node: " << node->GetName();

//     // Check if the node has a parent
//     // if (node->GetParent() != nullptr)
//     // {
//     //     // Print the name of the parent node
//     //     std::cout << ", Parent: " << node->GetParent()->GetName();
//     // }
//     // else
//     // {
//     //     // If the node doesn't have a parent, print "None"
//     //     std::cout << ", Parent: None";
//     // }

//     double angle = 0.1; // Angle in radians
//     ignition::math::Quaternion<double> rotateByQuat(angle, angle, angle, 1.0); // Rotation around Z-axis by angle
//     rotateByQuat.Normalize();
//     ignition::math::Matrix4d rotateBy = ignition::math::Matrix4d(rotateByQuat);
//     node->SetTransform(node->Transform() * rotateBy, true);
//     for (unsigned int i = 0; i < node->GetChildCount(); ++i)
//     {
//         TraverseTree(node->GetChild(i));
//     }
// }

/////////////////////////////////////////////////
ActorSkeletonPlugin::ActorSkeletonPlugin()
{
}

/////////////////////////////////////////////////
void ActorSkeletonPlugin::Load(physics::ModelPtr _model, sdf::ElementPtr _sdf)
{
    this->model = _model;
    this->actor = boost::dynamic_pointer_cast<physics::Actor>(_model);
    
    this->node = transport::NodePtr(new transport::Node());
    this->node->Init();
    // physics::WorldPtr w = this->model->GetWorld();
    // // w->Init();
    // this->node->Init(w->Name());

    // Get a pointer to the actor

    std::cout << "this model is named " << this->actor->GetName() << std::endl;

    this->actor->StopAnimation();
    this->actor->Stop();
    const common::Mesh* mesh = this->actor->Mesh();
    if (mesh->HasSkeleton()) {
        this->skeleton.reset(mesh->GetSkeleton());
        printf("The Skeleton has %d nodes\n",this->skeleton->GetNumNodes());
        std::cout << "The Root Node is " << this->skeleton->GetRootNode()->GetName() << std::endl;
    }
    else {
        printf("No skeleton could be found\n");
    }

    // this->node.reset(new transport::Node());
    this->updateConnection = event::Events::ConnectWorldUpdateBegin(
        std::bind(&ActorSkeletonPlugin::OnUpdateBegin, this));
    
    // TODO Skeleton is advertised on /gazebo/default/skeleton_pose/info, 
    // need to check how multiple actors would work, since they might publish the same bone name
    // this->pub = this->node->Advertise<gazebo::msgs::PoseAnimation>("~/Skeleton/Get");
    subTopic = std::string("~/") + this->actor->GetName()+ "/Skeleton/Set";
    this->skeletonMsgSubscriber = this->node->Subscribe(subTopic, &ActorSkeletonPlugin::ConsumeSkeletonPoseMsg, this);
}

void ActorSkeletonPlugin::OnUpdateBegin() {
    // this->actor->StopAnimation();
    // this->actor->Stop();
    // TraverseTree(this->skeleton->GetRootNode());
    // std::cout << "Checkpoint 1" << std::endl;
    for (std::string nodeName : nodesToUpdate) {
        // std::cout << nodeName << std::endl;
        // std::cout << "Checkpoint 2" << std::endl;
        // common::NodeMap map = this->skeleton->GetNodes();
        common::SkeletonNode* node = this->skeleton->GetNodeByName(nodeName);
        // auto node = map.find(nodeName); 
        if (node == nullptr) {
            std::cout << "could not find bone ["<< nodeName << "]" << std::endl;
            continue;
        }

        // std::cout << "Checkpoint 3" << std::endl;

        ignition::math::Matrix4d& t = boneTargetsMap[nodeName];

        // if (globalTargetMap[nodeName]) {
        // std::cout << "Checkpoint 4" << std::endl;
        node->SetTransform(t, true);
        // }
        // else {
        //     // only the new rotation is send so we need to rotate the 
        //     t->Transform().	SetTranslation()
        // }

        // if (t != ignition::math::Matrix4d::Zero()){
        // }
    }
    // std::cout << "Checkpoint 5" << std::endl;
    if (!this->nodesToUpdate.empty()){
        this->actor->Update();
    }
    this->nodesToUpdate.clear();
    // std::cout << "Checkpoint 6" << std::endl;
}

void ActorSkeletonPlugin::ConsumeSkeletonPoseMsg(ConstPose_VPtr& msg) {
    // std::cout << "Received message" << std::endl;
    for (auto bonePose : msg->pose()){
        ignition::math::Vector3d position = msgs::ConvertIgn(bonePose.position());
        ignition::math::Quaterniond quaternion = msgs::ConvertIgn(bonePose.orientation());
        boneTargetsMap[bonePose.name()] = ignition::math::Matrix4d(quaternion);
        boneTargetsMap[bonePose.name()].Translate(position);
        globalTargetMap[bonePose.name()] = (bool)bonePose.id();
        nodesToUpdate.push_back(bonePose.name());
    }
    // std::cout << msg->DebugString() << std::endl;


}