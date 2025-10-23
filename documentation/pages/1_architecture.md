\page architecture System Architecture
\ingroup documentation
[Table of Content](@ref index)
# System Architecture

The **Bridge** acts as a communication layer between the **Physics Engine** and the **VR implementation**.  
It connects VR clients via a WebSocket interface, with each client assigned a unique ID.  
Backends (simulation-side implementations) are derived from the [`BaseBackbone`](@ref Backbone::BaseBackbone) class, which handles message processing and data exchange with the clients.  

Messages are serialized as **protobuf** objects or as **JSON** strings, depending on the connection type.

![Architecture Overview](assets/ArchitectureOverview.png)

## Message Routing

All messages are transmitted through the [**Router**](messages.md#router) interface message.  
The Router indicates which endpoint a message belongs to, while the serialized payload is stored in the `byte data` field.

![Message Routing Diagram](assets/MessageRouting.png)

To receive data, a VR environment must first **subscribe** to a specific endpoint by sending a `Request` message:

```python
msg = Request()
msg.id = 99
msg.type = "Subscribe"
msg.ask = "Endpoint/To/Subscribe"
```

## Model Hierarchy


Physics engines often use a hierarchical model structure. 
To standardize this, the bridge represents model names as fully scoped identifiers, where each child is separated by `::`, which mimics to Gazebo’s naming convention.

For example `Model::Link1::EndEffector` refers to the `EndEffector` model. This ensures that models with similar names, but different parents remain unambiguous.

## Multi-User  
The architecture is build on a non-blocking Websocket architecture, a new user can join as either a spectator or a participant. When any client joints the websocket assigns them a unique ID, this client ID is used to identify each client and can be used by the Backbone to send messages to only one receiver. Furthermore, a `UserConfig` struct is added to a map, this datastructure holds all information on this users settings, first and foremost, the connection status and if the user has joined the VR session (`inVR`). Setting the `inVR` flag is the responsibility of the physics engine, after it initialized the physics objects necessary for the client.  

The bridge is built on a non-blocking WebSocket architecture, allowing multiple concurrent users.
Each client can join as a spectator or participant. When a new client connects, the WebSocket assigns them a unique ID, which is used to identify their messages.
Each connected user is represented by a [`UserConfig`](@ref UserConfig) data structure. It stores connection details, message type, and the user’s VR session state (`UserConfig::inVR`).
The physics engine is responsible for setting the `inVR` flag once the simulation objects required for that user are initialized.

## Endpoints
The bridge services multiple endpoints that send data with different messages. They are grouped by the direction of communication.

---

### VR Client to Simulation

| **Endpoint(s)** | **Message Type** | **Description** |
|------------------|------------------|-----------------|
| **VR/Enter**, **VR/Exit** | [Config](messages.md#config) | Sent when the VR environment enters or exits. Used to notify the backend of connected users and prepare simulation resources. |
| **Request** | [Request](messages.md#request) | General-purpose request endpoint for communicating with a simulation environment (implementation-specific). |
| **Pose/Set**, **PoseArray/Set** | [Pose](messages.md#pose) | Sets the pose of simulation objects directly. |
| **Scene/Change** | [Request](messages.md#request/response) | Modifies scene aspects such as color or visibility. <br> **Fields:**<br> • `id`: modification type (0: set color, 1: relative color, 2: set visibility)<br> • `type`: target model name<br> • `ask`: new value (`0/1` for bool or `"r,g,b,a"` for color) |
| **Skeleton/Set** | [Skeleton](messages.md#skeleton) | Communicates skeleton poses for animated models (e.g., user avatars or motion-tracked bodies). |
| **Hand/Set** | [HandState](messages.md#handstate) | Sends target hand states for the physics engine to reach. |
| **Factory/Create** | [Model](messages.md#model) | Creates new models in the simulation with data from the `Model` message. *(Not supported by MuJoCo.)* |

---

### Simulation to VR Client

| **Endpoint(s)** | **Message Type** | **Description** |
|------------------|------------------|-----------------|
| **Time** | [Time](messages.md#time) | Publishes simulation timestamps. |
| **Scene/Get** | [Scene](messages.md#scene) | Sends the current scene (models, lights, etc.) to clients for world synchronization. |
| **Scene/Get** | [Request](messages.md#request/response) | Keeps the scene definition in sync between VR and simulation. |
| **Pose/Get**, **PoseArray/Get** | [Pose](messages.md#pose) | Sends model pose updates from the simulation to VR clients. |
| **Hand/Get** <br> **Hand/Right/Get**, **Hand/Left/Get** | [HandState](messages.md#handstate) | Returns the actual hand state(s) of the simulation to the client. |
| **Skeleton/Get** | [Skeleton](messages.md#skeleton) | Sends animated skeleton data from the backend to VR clients. |
| **Collision/...** | [CollisionArray](messages.md#collision) | Collision-related events:<br> • `Collision/Started` — triggered on initial contact<br> • `Collision/Update` — sent while objects remain in contact<br> • `Collision/Ended` — sent when contact stops |
| **CollisionAvg/...** | [CollisionArray](messages.md#collision) | Same endpoints as **Collision/...**, but averaged over short time intervals to smooth out rapid contact fluctuations. |

---

<!-- ## Endpoints
The bridge services multiple Endpoints that send data with different messages. These endpoints are as follows:

### VR -> Simulation
- **VR/Enter** & **VR/Exit** \[[Config](messages.md#config)]
  - The VR environment sends these messages when entering or exiting the VR Environment, they are used to notify the Backbone on the amount of concurrent users and to prepare the simulation for a new user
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
### Simulation -> VR
- **Time** \[[Time](messages.md#time)]
  - publishes simulation time stamp messages
- **Scene/Get** \[[Scene](messages.md#scene)]
  - On this endpoint the Backbone sends the information on the current scene to a user. The scene contains all Models and Light sources in the simulation world. It is used to dynamically clone the simulation world
- **Scene/Get** \[[Request](messages.md#request/response)] 
  - The same as from VR -> Simulation to keep both parts in sync
- **Pose/Get** & **PoseArray/Get** \[[Pose](messages.md#pose)]
  - On this endpoint the Backbone sends the poses of individual models.
- **Hand/Get** \[[HandState](messages.md#handstate)]
  - This endpoint returns the actual state of the hand model back to the VR User
  - It also has two further endpoints **Hand/Right/Get** & **Hand/Left/Get** which only send the hand state for the respective hand
- **Skeleton/Get** \[[Skeleton](messages.md#skeleton)]
  - This sends information of animated models from the backbone to the VR environment
- **Collision/...** \[[CollisionArray](messages.md#Collision)]
  - has the endpoints **Collision/Started** called once when a new collision is registered
  - **Collision/Update** called continuously whilst two objects are colliding 
  - **Collision/Ended** called once when two objects are no longer colliding
- **CollisionAvg/...** \[[CollisionArray](messages.md#Collision)]
  - has the same endpoints as **Collision/..** but is averaged over a small time frame, since collisions can start and end multiple times in a short time window -->
