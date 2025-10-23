# System Architecture

The Physics Engine & the VR Implementation Communicate over a bridged. The bridge connects the VR clients via a websocket, with each client having a unique ID attached to its messages. The Backends are implemented via a [BaseBackbone](@ref Backbone::BaseBackbone) class that is responsible to process and send data to the client. The communication is facilitated through protobuf messages or in a corresponding Json format as strings. 

![Architecture Overview](assets/ArchitectureOverview.png)

## Message Routing 

These messages are communicated via the [**Router**](messages.md#router) **interface message**. This is used to let the implementation know which endpoint the message belongs to, the message itself is serialized in the `byte data` field. 

![Message Routing Diagramm](assets/MessageRouting.png)

To receive messages a VR Environment first needs to send a subscribe request for that endpoint, this is done via a [request](#Request) message:

```python
msg = Request()
msg.id = 99
msg.type = "Subscribe"
msg.ask = "Endpoint/To/Subscribe"
```

## Model Hierarchy

Since physics engines often have a nested model structure the framework adapts a unified representation for them in messages. The name of a model is always send as the full hierarchy where each child is separated by `::`. This is the style used in Gazebo to represent scoped models. Thus, when a pose message has the name `Model::Link1::EndEffector` the pose message intended target is the `EndEffector` model. This style is used to not confuse models with the same structure.

## Multi-User  
The architecture is build on a non-blocking Websocket architecture, a new user can join as either a spectator or a participant. When any client joints the websocket assigns them a unique ID, this client ID is used to identify each client and can be used by the Backbone to send messages to only one receiver. Furthermore, a `UserConfig` struct is added to a map, this datastructure holds all information on this users settings, first and foremost, the connection status and if the user has joined the VR session (`inVR`). Setting the `inVR` flag is the responsibility of the physics engine, after it initialized the physics objects necessary for the client.  

## Endpoints
The bridge services multiple Endpoints that send data with different messages. These endpoints are as follows:

- **VR -> Simulation**
  - **VR/Enter** & **VR/Exit** \[[Config](messages.md#config)]
    - The VR environment sends these messages when entering or exiting the VR Environment, they are used to notify the Backend on the amount of concurrent users and to prepare the simulation for a new user
  - **Request** \[[Request](messages.md#request)]
    - This endpoint is for general request to a simulation environment, this can be different for each implemented backend
  - **Pose/Set** & **PoseArray/Set** \[[Pose](messages.md#pose)]
    - These endpoints are used by the VR Environment to set the Pose of a simulation object directly
  - **Scene/Change** \[[Request](messages.md#request/response)] 	
    - This is an endpoint which allows changing some aspects of a scene. For example changing the color of an object or toggling visibility. The Request message fields is used as follows:
      - ***id*** 
        - The type of modification 0: Change color, 1: relative change to color, 2: set visibility 		
      - ***type***
        - The model name that the effect should be applied to 		
      - ***ask***
        - the value which the parameter should be changed to, can be 0/1 as bool, or "r,g,b,a" for color
  - **Skeleton/Set** \[[Skeleton](messages.md#skeleton)]
    - This endpoint allows the communication of Skeleton poses for animated models, this allows for example the embodiment of a user, by sending the bone poses of the users upper body to the simulation. This is implemented in a way to allow external programs (like motion tracking suite) to supply this data for a given user.
  - **Hand/Set** \[[HandState](messages.md#handstate)]
    - On this endpoint the user sends their desired Hand state for the physics engine to reach
  - **Factory/Create** \[[Model](messages.md#model)]
    - This message allows the User to create new models with the given information in the `Model` message. The MuJoCo interface does not support this.
- **Simulation -> VR**
  - **Time** \[[Time](messages.md#time)]
    - publishes simulation time stamp messages
  - **Scene/Get** \[[Scene](messages.md#scene)]
    - On this endpoint the Backend sends the information on the current scene to a user. The scene contains all Models and Light sources in the simulation world. It is used to dynamically clone the simulation world
  - **Scene/Get** \[[Request](messages.md#request/response)] 
    - The same as from VR -> Simulation to keep both parts in sync
  - **Pose/Get** & **PoseArray/Get** \[[Pose](messages.md#pose)]
    - On this endpoint the Backend sends the poses of individual models.
  - **Hand/Get** \[[HandState](messages.md#handstate)]
    - This endpoint returns the actual state of the hand model back to the VR User
    - It also has two further endpoints **Hand/Right/Get** & **Hand/Left/Get** which only send the hand state for the respective hand
  - **Skeleton/Get** \[[Skeleton](messages.md#skeleton)]
    - This sends information of animated models from the backend to the VR environment
  - **Collision/...** \[[CollisionArray](messages.md#Collision)]
    - has the endpoints **Collision/Started** called once when a new collision is registered
    - **Collision/Update** called continuously whilst two objects are colliding 
    - **Collision/Ended** called once when two objects are no longer colliding
  - **CollisionAvg/...** \[[CollisionArray](messages.md#Collision)]
    - has the same endpoints as **Collision/..** but is averaged over a small time frame, since collisions can start and end multiple times in a short time window
