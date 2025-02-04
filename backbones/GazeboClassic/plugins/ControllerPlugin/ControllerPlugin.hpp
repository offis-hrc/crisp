#pragma once

#include <ignition/math/Vector3.hh>
#include <gazebo/msgs/msgs.hh>
#include <gazebo/common/Plugin.hh>
#include <gazebo/common/common.hh>
#include <memory>

namespace gazebo
{

class ControllerPlugin : public ModelPlugin
{
public: 
  /// \brief Constructor
	ControllerPlugin() {};

	/// \brief Load the actor plugin.
	/// \param[in] _model Pointer to the parent model.
	/// \param[in] _sdf Pointer to the plugin's SDF elements.
	void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf);

private:

	physics::ModelPtr model;
	physics::PhysicsEnginePtr physics;
	physics::WorldPtr world;

	bool isGrabbing = false;
	bool shouldGrab = false;
	std::string grabedModelName;

	physics::ModelPtr grabedModel;
	physics::JointPtr fixedJoint;
	physics::LinkPtr palmLink;

	physics::LinkPtr collideLink;
	bool grabbingByCollision;

	int userId;
	std::string handSide;
	bool is_right = false;
	void onWorldUpdateStart();
	void onWorldUpdateEnd();

	void onHandStateMsg(ConstGzStringPtr& msg);
	void sendHandStateMsg();

	// void onHandMoveMsg(ConstPosePtr& msg);
	void handleStartGrab();
	void handleStopGrab();
	void handleMoveGrab();
	// void onGrabStartMsg(ConstGzStringPtr& msg);
	// void onGrabStopMsg(ConstGzStringPtr& msg);
	// void onGrabMoveMsg(ConstPosePtr& msg);

	transport::NodePtr node;

	transport::PublisherPtr handStatePublischer;
	transport::SubscriberPtr handStatetSubscriber;
	ignition::math::Pose3d targetPose;
	ignition::math::Pose3d initGrabPose;
	ignition::math::Pose3d grabPose;
	ignition::math::Pose3d anchorPose;
	ignition::math::Quaterniond last_anchorDelta;

	double minPushForce = 0;
	double maxPushForce = 1;
	double maxThrowForce = .5;

	struct OverrideContactResponse {
		bool dirty = false;
		physics::LinkPtr link;
		ignition::math::Vector3d force;
	}  contactResponse;

	double moveDampaning = 5.0;
	double moveLimit = 50.0;
	double throwDampaning = 2500.0;

	double distance = 0.0;
	double maxForce = 15;
	double mass = 0.4;
	// double lerpThresh = 0.2;
	double stopThresh = 0.01;

	event::ConnectionPtr updateEndConnection;
	event::ConnectionPtr updateStartConnection;	


	transport::SubscriberPtr contactSubsriber;
	void onCollisionMsg(ConstContactsPtr & msg);
	bool shouldProcess(const std::string &name);
	void applyForce(
		const physics::LinkPtr link, 
		const ignition::math::Vector3d direction, 
		const double magnitude
	);
	void applyCounterForce(
		const physics::LinkPtr link, 
		const ignition::math::Vector3d direction, 
		const double magnitude
	);
	void onOtherHandCollisionMsg(ConstContactsPtr & msg);


	void onGrabedObjCollision(ConstContactsPtr & msg);

};
}
