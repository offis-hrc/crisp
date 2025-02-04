
#pragma once


#include <gz/sim/System.hh>
#include <ignition/msgs.hh>
#include <gz/transport.hh>

#include <gz/sim/Model.hh>
#include <gz/sim/components/PoseCmd.hh>
#include <gz/sim/components/LinearVelocityCmd.hh>
#include <gz/sim/components/DetachableJoint.hh>
#include <gz/sim/components/Link.hh>
#include <gz/sim/components/Model.hh>
#include <gz/sim/components/Name.hh>
#include <gz/sim/components/ParentEntity.hh>
#include <gz/sim/components/Pose.hh>
// #include <gz/sim/components/PhysicsStepSize.hh>

#include <gz/math.hh>
#include <gz/sim.hh>

// It's good practice to use a custom namespace for your project.
namespace VRSimPlugin
{

class ControllerPlugin:
  public gz::sim::System,
  public gz::sim::ISystemConfigure,
  public gz::sim::ISystemPreUpdate,
  public gz::sim::ISystemPostUpdate
{

public:

    void Configure(const gz::sim::Entity &_id,
                            const std::shared_ptr<const sdf::Element> &_sdf,
                            gz::sim::EntityComponentManager &_ecm,
                            gz::sim::EventManager &_eventMgr) final;

    void PreUpdate(const gz::sim::UpdateInfo &_info,
                gz::sim::EntityComponentManager &_ecm) override;

    void PostUpdate(const gz::sim::UpdateInfo &_info,
            const gz::sim::EntityComponentManager &_ecm) override;

private:

    // SDF Parameters
    bool is_right = false;
    int userID = -1;

    gz::transport::Node::Publisher pub;
    bool initilized = false;

    gz::sim::World world;

    gz::sim::Model model;
    gz::sim::Link mocapLink;

    gz::sim::Link collisionLink;
    gz::math::Pose3d handPose;

    std::unique_ptr<gz::transport::Node> node;


    bool shouldGrab = false;
    std::string grabedModelName;

    bool isGrabbing = false;
    gz::sim::Entity grabJoint;
    gz::sim::Entity grabedEntity;
    gz::math::Pose3d grabPose;
    gz::math::Pose3d initGrabPose;
    // gz::sim::Model grabedModel;

    gz::math::Pose3d targetPose;

    gz::math::Vector3d lastForce = {0, 0 ,0};

    void onHandStateMsg(const gz::msgs::StringMsg& msg);
    void sendHandStateMsg();

    void createJoint(gz::sim::EntityComponentManager &_ecm, gz::sim::Entity child);

};
}

