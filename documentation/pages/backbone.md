# Backbone

<!-- A Backbone is implemented as a child class of `Backbone`. The The parent class provides the receiving endpoints as virtual functions: -->

A Backbone component inherits from the [BaseBackbone](@ref Backbone::BaseBackbone) class.  

Configuration is done with the virtual functions
[`initialize()`](@ref Backbone::BaseBackbone::initialize),
[`start()`](@ref Backbone::BaseBackbone::start),
and [`deinitialize()`](@ref Backbone::BaseBackbone::deinitialize).

- [`initialize()`](@ref Backbone::BaseBackbone::initialize) is called on construction.
  Here, a physics engine should set [`is_physics_engine`](@ref Backbone::BaseBackbone::is_physics_engine) = true.
- [`start()`](@ref Backbone::BaseBackbone::start) is called when all backbones are initialized.
- [`deinitialize()`](@ref Backbone::BaseBackbone::deinitialize) is called when the program is terminated.

Every backbone must implement
[`getName()`](@ref Backbone::BaseBackbone::getName), and
a physics engine should override
[`isConnected()`](@ref Backbone::BaseBackbone::isConnected)
to indicate if the simulation is running.

To run the backbone needs to be registered with the websocket class in the `main.cpp` file

```c++
#include "Vizualizer.hpp"
...
std::shared_ptr<Backbone::Visualizer> visualizer = std::make_shared<Backbone::Visualizer>(fileServer, socket);
socket->registerBackbone(visualizer);
```


The endpoint callbacks are provided as virtual functions in the form of `receive_{ENDPOINT}`. The `UserConfigPtr` contains information on the user that send the message. 
This system receives ingoing messages from users and also outgoing messages from other Backbones. This can be used for example to hook into the Pose messages of the physics backend. A physics engine should include the required logic to provide a client with physics objects in "VR/Enter" and utilize the `UserConfig::inVR` flag to prevent double initilization. 

```c++
...
// ingoing Endpoint [VR/Enter]
virtual void receive_VR_Enter(UserConfigPtr user, std::shared_ptr<Request> msg){};

// outgoing Endpoint [PoseArray/Set]
virtual void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg){};

...
```

The `BaseBackbone` class provides helper functions to publish messages in the form of `publish_{ENDPOINT}`. It takes an optional `UserConfigPtr` as the target receiver of the message, if it is null the message is broadcast to all users.

```c++
...
// Enpoint [PoseArray/Get]
void publish_PoseArray_Get(std::shared_ptr<Pose> msg);
// Enpoint [Scene/Get]
void publish_Scene_Get(std::shared_ptr<PoseArray> msg);
...
```

The 'BaseBackbone' has special internal functions:

- `receive_Client_Open_Connection(UserConfigPtr)` and `receive_Client_Close_Connection(UserConfigPtr)`
  - callback for the websocket connection and disconnection events
- `receive_Engine_Open_Connection` and `receive_Engine_Close_Connection`
  - callback for the connection and disconnection events of the physics Backbone
- `publish_Engine_Open_Connection` and `publish_Engine_Close_Connection`
  - functions to signify other backbones that the physics engine has started or stopped
- `info(std::string_view)`, `warn(std::string_view)` and `error(std::string_view)` for logging under the correct namespace

## MuJoCo physics Backbones

> [!IMPORTANT]
> Requires MuJoCo 3.2.5.

To use the MujoCo Backbone the plugin (backbones/MuJoCo/plugin) needs to be build and the shared library (libMJVRSimPlugin.so/MJVRSimPlugin.dll) needs to be moved to the MujoCo library for the distribution used.
The Plugin needs to be included as an extension in the world xml
```xml
<mujoco model="example">
...
  <extension>
    <plugin plugin="mujoco.vrsim.websocket">
      <instance name="websocket">
        <config key="url" value="0.0.0.0"/>
        <config key="port" value="3003"/>
      </instance>
    </plugin>
  </extension>
  ...
```

The backbone does not allow for runtime spawning of models, so the "Factory/Create" endpoint is not implemented.
The hand and body models are located under models/MuJoCo. The models provided are the (left/right)Hand/interaction.xml which are used for the button based interaction scheme and the (left/right)Hand/model_0.xml which are used for the visualizing the finger tracking. Furthermore the humanoid/humanoid_0.xml model is the mody representation.
For the model_0.xml and humanoid_0.xml have 3 versions with different IDs to allow up to 3 simultanious users, due to limitations we made seperate models for those, the only difference is the naming scheme "vrsim_0_..." -> vrsim_1_..." and models for further users can be made relatively easy. The backbone uses an internal mapping from the client ID to a simulation ID for each participant, this mapping is done bidirectionally and ensures a client is associated with an existing physics model.

To include the different models use:
**interaction.xml**  

For each user change the prefix and world name from "vrsim_0_" to "vrsim_$n$_"

```xml

  <asset>
    <model name="LeftHand" file="vrsimmodels/MuJoCo/LeftHand/interaction.xml"/>
    <model name="RightHand" file="vrsimmodels/MuJoCo/RightHand/interaction.xml"/>
  </asset>

...

  <worldbody>
    <attach model="LeftHand" body="controller_left_mocap" prefix="vrsim_0_"/>
    <attach model="LeftHand" body="controller_left_collision" prefix="vrsim_0_"/>

    <attach model="RightHand" body="controller_right_mocap" prefix="vrsim_0_"/>
    <attach model="RightHand" body="controller_right_collision" prefix="vrsim_0_"/>
  </worldbody>

  <equality>
    <weld name="vrsim_0_hand_left"   body1="vrsim_0_controller_left_mocap" body2= "vrsim_0_controller_left_collision" torquescale="500"/>
    <weld name="vrsim_0_hand_right"   body1="vrsim_0_controller_right_mocap" body2= "vrsim_0_controller_right_collision" torquescale="500"/>
  </equality>

```

**Hand / Body representation**

The hand and body representation use the include feature respectivly

Include on or more body representations:  
```xml
  <include file="vrsimmodels/MuJoCo/humanoid/assets.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_0.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_1.xml"/>
```

Include the hand representations:  
```xml
  <include file="vrsimmodels/MuJoCo/RightHand/model_0.xml"/>
  <include file="vrsimmodels/MuJoCo/LeftHand/model_0.xml"/>
```