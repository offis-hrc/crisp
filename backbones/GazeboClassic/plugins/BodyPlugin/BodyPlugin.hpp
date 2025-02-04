#pragma once
#include <gazebo/common/Plugin.hh>
#include <gazebo/common/common.hh>
#include <memory>
#include <ignition/math/Matrix4.hh>
#include <ignition/math/Quaternion.hh>

namespace gazebo
{

class BodyPlugin : public ModelPlugin
{
  /// \brief Constructor
public: 
	BodyPlugin();

	/// \brief Load the actor plugin.
	/// \param[in] _model Pointer to the parent model.
	/// \param[in] _sdf Pointer to the plugin's SDF elements.
	void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf);

private:

	physics::ModelPtr model;
	physics::PhysicsEnginePtr physics;
	physics::WorldPtr world;

	std::string userId;



	void onBodyMsg(ConstPose_VPtr& msg);

	transport::NodePtr node;

	transport::SubscriberPtr bodyStatetSubscriber;
	std::mutex poseMapMutex;
	std::map<std::string,ignition::math::Pose3d> targetPoseMap;
	
	double velocityDempaning = 50.0;
	
	void onWorldUpdateStart();
	void onWorldUpdateEnd();
	event::ConnectionPtr updateEndConnection;
	event::ConnectionPtr updateStartConnection;

	transport::SubscriberPtr contactSubsriber;
	void onCollisionMsg(ConstContactsPtr & msg);
	bool isSelfCollide(const msgs::Contact &msg);
	void handleContact(const msgs::Contact &msg);
};
}
