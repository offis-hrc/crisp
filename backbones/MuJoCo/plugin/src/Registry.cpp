#include <mujoco/mjplugin.h>
#include "Plugin.hpp"

namespace mujoco::plugin::sensor {

mjPLUGIN_LIB_INIT { WebsocketPlugin::RegisterPlugin(); }

}  // namespace mujoco::plugin::sensor