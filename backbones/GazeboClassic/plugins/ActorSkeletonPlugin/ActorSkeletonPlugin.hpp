#pragma once

#include <gazebo/common/Plugin.hh>
#include <gazebo/common/common.hh>
#include <memory>
#include <ignition/math/Matrix4.hh>
#include <ignition/math/Quaternion.hh>

namespace gazebo
{

class ActorSkeletonPlugin : public ModelPlugin
{
  /// \brief Constructor
public: 
    ActorSkeletonPlugin();

    /// \brief Load the actor plugin.
    /// \param[in] _model Pointer to the parent model.
    /// \param[in] _sdf Pointer to the plugin's SDF elements.
    void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf);

    // boost::shared_ptr<physics::Actor> actor;
    physics::ActorPtr actor;
    physics::ModelPtr model;

private:

    void OnUpdateBegin();
    void ConsumeSkeletonPoseMsg(ConstPose_VPtr& msg);

    std::map<std::string,ignition::math::Matrix4d> boneTargetsMap;
    std::map<std::string,bool> globalTargetMap;
    std::vector<std::string> nodesToUpdate;

    transport::NodePtr node;
    transport::PublisherPtr pub;

    std::string subTopic;
    transport::SubscriberPtr skeletonMsgSubscriber;
    
    event::ConnectionPtr updateConnection;

    std::unique_ptr<common::Skeleton> skeleton;
    
    // ignition::math::Matrix4d currentRotation = ignition::math::Matrix4d::Identity;
};
}
