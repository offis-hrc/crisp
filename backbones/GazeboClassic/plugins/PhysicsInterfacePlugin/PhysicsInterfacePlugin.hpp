#pragma once

#include "gazebo/physics/physics.hh"
#include "gazebo/common/common.hh"
#include "gazebo/gazebo.hh"
#include <map>

namespace gazebo
{

class PhysicsInterface : public WorldPlugin
{
public: 
  /// \brief Constructor
	PhysicsInterface() {};

	/// \brief Load the actor plugin.
	/// \param[in] _model Pointer to the parent model.
	/// \param[in] _sdf Pointer to the plugin's SDF elements.
	void Load(physics::WorldPtr _parent, sdf::ElementPtr /*_sdf*/);

private:
	physics::WorldPtr world;
	physics::PhysicsEnginePtr physics;
	double threshold = 0.001;

	transport::NodePtr node;
	transport::SubscriberPtr clearForceSub;
	transport::SubscriberPtr applyForceSub;
	transport::SubscriberPtr createJointSub;
	transport::SubscriberPtr destroyJointSub;


 
	void _onCreateJoint(ConstGzStringPtr& msg);
	
	std::vector<msgs::Joint> parseMsg(ConstGzStringPtr& msg);

	std::vector<physics::LinkPtr> getLinks(const msgs::Joint &msg);
	void processJointMsg(physics::LinkPtr parent_link, physics::LinkPtr child_link, const msgs::Joint &msg);
	
	std::map<std::string,physics::JointPtr> jointMap;

	void _onDestroyJoint(ConstGzStringPtr& msg); 
	void _onClearForce(ConstGzStringPtr& msg); 
	void _onApplyForce(ConstTwistPtr& msg);


	// event::ConnectionPtr updateConnection;
	// gazebo::transport::PublisherPtr pub;
	// void OnUpdate();

};

GZ_REGISTER_WORLD_PLUGIN(PhysicsInterface)
}