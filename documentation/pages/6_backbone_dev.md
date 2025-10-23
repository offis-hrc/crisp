\page backbone_dev Backbone Development
\ingroup documentation
[Table of Content](@ref index)
# Backbone

<!-- A Backbone is implemented as a child class of `Backbone`. The The parent class provides the receiving endpoints as virtual functions: -->

A **Backbone** is implemented as a child class of the [`BaseBackbone`](@ref Backbone::BaseBackbone).  
This base class provides the fundamental communication interfaces and lifecycle hooks used by all backend components, including physics engines and auxiliary systems.


## Lifecycle Functions

Each Backbone must implement or override the following virtual functions to control its lifecycle:

- [`initialize()`](@ref Backbone::BaseBackbone::initialize)  
  Called during construction.  
  A physics engine should set [`is_physics_engine`](@ref Backbone::BaseBackbone::is_physics_engine) = `true` here.

- [`start()`](@ref Backbone::BaseBackbone::start)  
  Invoked once all backbones have been initialized.  
  This function is used to start threads, begin simulations, or register necessary subscriptions.

- [`deinitialize()`](@ref Backbone::BaseBackbone::deinitialize)  
  Called when the program is shutting down.  
  Use this to release resources and perform cleanup.

Each Backbone must also implement:

- [`getName()`](@ref Backbone::BaseBackbone::getName) — returns a human-readable name for the backbone.  
- Physics backbones should additionally override [`isConnected()`](@ref Backbone::BaseBackbone::isConnected) — this should return `true` if the physics simulation is active.

To activate a Backbone, it must be **registered with the WebSocket class** inside the `main.cpp` file.

```c++
#include "Vizualizer.hpp"
...
std::shared_ptr<Backbone::Visualizer> visualizer = std::make_shared<Backbone::Visualizer>(fileServer, socket);
socket->registerBackbone(visualizer);
```


The endpoint callbacks are provided as virtual functions in the form of `receive_{ENDPOINT}`. The [`UserConfigPtr`](@ref UserConfig) contains information on the user that send the message. 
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

Additional internal functions provided are:

- `receive_Client_Open_Connection(UserConfigPtr)` and `receive_Client_Close_Connection(UserConfigPtr)`
  - callback for the websocket connection and disconnection events
- `receive_Engine_Open_Connection` and `receive_Engine_Close_Connection`
  - callback for the connection and disconnection events of the physics Backbone
- `publish_Engine_Open_Connection` and `publish_Engine_Close_Connection`
  - functions to signify other backbones that the physics engine has started or stopped
- `info(std::string_view)`, `warn(std::string_view)` and `error(std::string_view)` for logging under the correct namespace
