\page frontend_dev Frontend Development
\ingroup documentation
[Table of Content](@ref index)
# Frontend

## Architecture

The frontend connects to the CRISP bridge via an (unsecured) **WebSocket**.  
To receive messages from the simulation, the frontend must **subscribe to each endpoint** of interest.  
The WebSocket handshake allows the frontend to specify:

```python
handshake_headers = [ 
    "Encoding: Json",
    "Interaction: Participant"
]
```

## Interaction Type

- **Participant:** Can interact with the VR environment.  
- **Spectator:** Recognized as joined but **cannot interact**.

## Encoding Options

- **Protobuf:** Messages are serialized as bytes.  
- **JSON:** Messages are serialized to JSON strings using the same field names as the protobuf messages.  
  - This works **bidirectionally**: the frontend can also send JSON messages to the bridge.  

Example: a [Pose message](#Pose) received in JSON format:

```json
{
    "endpoint" : "Pose/Get",
    "data" : {
        "name" : "model",
        "position" : {
            "x" : 0,
            "y" : -0.1,
            "z" : 1.2
        },
        "orientation" : {
            "x" : 0,
            "y" : 0,
            "z" : 0,
            "w" : 1
        }
    }
}
```


## Hand State Communication

Hand movements use a **two-way synchronization process**:

1. The VR environment sends a **desired hand state** to the physics engine.  
2. The engine sends back the **actual hand state** after physics simulation.  

This ensures:

- Collisions and interactions are simulated on the physics engine side.  
- The VR user sees a **ghost hand** following the controller, while the actual hand follows the simulated state.

![Ghost Hand & Simulated Hand](assets/GhostHandRepr.png)

<!-- 
There are currently multiple "features" that a frontend needs to implement to properly interact with the Bridge. -->

## WebSocket Connection & Message Parsing

**Handshake Arguments**:

- `"Encoding"`: `"Json"` / `"Protobuf"`  
- `"Interaction"`: `"Spectator"` / `"Participant"`  

**Message Parsing**:

- Messages are received as either JSON or Protobuf.  
- JSON messages can be converted to a dictionary/map representation.  
- Protobuf messages require platform-specific deserialization.  


When utilizing the Protobuf encoding there are two decoding steps that utilize the platform specific Protobuf implementation
```python
msgContainer = Router()
msgContainer.ParseFromString(string_message)

if msgContainer.endpoint == "Pose/Array":
    msg = PoseArray()
    msg.ParseFromString(msgContainer.data)
...
```
**Client Initialization**:

- Subscribe to the `"Info"` endpoint to receive a **client ID**, which identifies messages intended for this client.  


**Subscribing Example**:

```python
subRequest = Request()
subRequest.id = 99
subRequest.type = "Subscribe"
subRequest.ask = "endpoint/to/subscribe/to"

msg = Router()
msg.endpoint = "Request"
msg.data = message.SerializeToString()
```
Only after subscribing will messages be sent on that endpoint.

## World Cloning and Synchronization
The frontend receives the scene via the `"Scene/Get"` endpoint.  
Each scene message must be parsed, and corresponding models created in the VR environment. Models are identified by **unique hierarchical names**, which are used consistently in both `"Scene"` and `"Pose"` messages.

### General Workflow

1. **Subscribe to `"Scene/Get"`**
    1. Create a new model based on geometry and material.  
    2. Define model type:
        - `is_collision` — collision-only model  
        - `is_visual` — visible model  
    3. Optionally mark model as `is_static` (does not move during simulation).  
    4. Add the model to the world.  
    5. Recursively repeat for each child model.

2. **Subscribe to `"PoseArray/Get"`**
    1. For each pose in the message, find the corresponding model by name.  
    2. Ignore internal models with `"vrsim_"` prefix (e.g., hand models handled by `"HandState/Get"`).  
    3. Update the model pose.


## World Interaction

Interaction methods depend on the VR environment and physics engine capabilities.

### Simple Interaction

The basic implementation uses **two-way synchronized hands**:

- Desired hand state is sent via `"Hand/Set"`.  
- Actual hand state is returned via `"Hand/(Left|Right)/Get"`.

The client communicates interaction through these attributes:
```    
bool grabbing = 4;
string grabedObject = 5;
```
That are send from the client to the engine. how and when an object is grasped needs to be implemented on the client side themselves. When grabbing is set to true and grabedObject is a vaild model, i.e. with the proper hierachial designation Parent::Child1::model, the engine will attach the model to the hand, when grabbing is set to false the model is again detached.

**Finger Tracking**  
Finger-level interaction is supported only in some physics engines (currently MuJoCo):

- Hand root position is still communicated via "Hand/Set" and "Hand/(Left|Right)/Get".
- Finger bone positions are sent via "Skeleton/Set" and returned via "Skeleton/Get".
- Each bone’s global pose is named "mocap_" + bone_name.

### Bone Name convention
- **Thumb**: Metacarpal, Proximal, Distal, Tip (R|L)
- **Index**: Metacarpal, Proximal, Intermediate, Distal, Tip (R|L)
- **Middle**: Metacarpal, Proximal, Intermediate, Distal, Tip (R|L)
- **Ring**: Metacarpal, Proximal, Intermediate, Distal, Tip (R|L)
- **Little**: Metacarpal, Proximal, Intermediate, Distal, Tip (R|L)
- **Palm**: (R|L)