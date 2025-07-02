# System Architecture

The Physics Engine & the VR Implementation Communicate over a bridged. The bridge connects the VR environments via a websocket with each Environment having a unique id attached to its messages. The Backends are implemented via a `Backbone` class that is responsible to process and send Data to the VR Users. The communication is facilitated through protobuf messages or in the corresponding Json format as text. 

![Architecture Overview](assets/ArchitectureOverview.png)

## Endpoints
The bridge services multiple Endpoints that send data with different messages. These endpoints are as follows:

- **VR -> Simulation**
  - **VR/Enter** & **VR/Exit** \[[Config](messages.md#config)]
    - The VR environment sends these messages when entering or exiting the VR Environment, they are used to notify the Backend on the amount of concurrent users and to prepare the simulation for a new user
  - **Pose/Set** & **PoseArray/Set** \[[Pose](messages.md#pose)]
    - These endpoints are used by the VR Environment to set the Pose of a simulation object directly
  - **Scene/Change** \[[Request](messages.md#request/response)] 	
    - This is a endpoint which allows to change some aspects of a scene. For example changing the color of an object or toggling visibility. The Request message fields is used as follows:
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
  - **Request** \[[Request](messages.md#request)]
    - This endpoint is for general request to a simulation environment, this can be different for each implemented backend
- **Simulation -> VR**
  - **Scene/Get** \[[Scene](messages.md#scene)]
    - On this endpoint the Backend sends the information on the current scene to a user. The scene contains all Models and Light sources in the simulation world. It is used to dynamically clone the simulation world
  - **Scene/Change** \[[Request](messages.md#request/response)] 
    - The same as from VR -> Simulation to keep both parts in sync
  - **Pose/Get** & **PoseArray/Get** \[[Pose](messages.md#pose)]
    - On this endpoint the Backend sends the poses of individual models.
  - **Hand/Get** \[[HandState](messages.md#handstate)]
    - This endpoint returns the actual state of the hand model back to the VR User
    - It also has two further endpoints **Hand/Right/Get** & **Hand/Left/Get** which only send the hand state for the respective hand
  - **Skeleton/Get** \[[Skeleton](messages.md#skeleton)]
    - This sends information of animated models from the backend to the VR environment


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

Since physics engines often have a nested model structure we adapt use a unified representation for them in the messages. The name of a model is always send as the full hierarchy where each child is separated by `::`. This is the style used in Gazebo to represent scoped models. Thus when a pose message has the name `Model::Link1::EndEffector` the pose message intended target is the `EndEffector` model. This style is used to not confuse models with the same structure.