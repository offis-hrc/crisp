#pragma once

#include <gazebo/common/Plugin.hh>
#include <gazebo/common/common.hh>

namespace gazebo
{

class PayloadPlugin : public ModelPlugin
{
public: 
  /// \brief Constructor
	PayloadPlugin() {};

	/// \brief Load the actor plugin.
	/// \param[in] _model Pointer to the parent model.
	/// \param[in] _sdf Pointer to the plugin's SDF elements.
	void Load(physics::ModelPtr _model, sdf::ElementPtr _sdf);

private:

	physics::ModelPtr model;
	physics::WorldPtr world;

	void _delete_self();
};
}
