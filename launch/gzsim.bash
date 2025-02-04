export GZ_SIM_SYSTEM_PLUGIN_PATH=$GZ_SIM_SYSTEM_PLUGIN_PATH:"/home/maxl/programming/vr2gazebo/interfaces/GZSim/plugins/ControllerPlugin/build"
export GZ_SIM_SYSTEM_PLUGIN_PATH=$GZ_SIM_SYSTEM_PLUGIN_PATH:"/home/maxl/programming/vr2gazebo/interfaces/GZSim/plugins/CollisionSceneBroadcaster/build"

ign gazebo world.sdf -v1 & ../build/VRSim