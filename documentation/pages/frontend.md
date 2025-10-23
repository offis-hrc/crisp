# Frontend

## Architecture

The frontend needs to connect to the bridge via an (unsecured) websocket. Each endpoint that the user wants to receive needs to be subscribed to. A caveat here is that in the websocket handshake headers the frontend can define what type of encoding it wants to use and how to participate:

```python
handshake_headers = [ 
    "Encoding: Json",
    "Interaction: Participant"
]
```

**Interaction**
Interaction type is either "Participant" or "Spectator". Spectators are recognised as joining the VR Environment but cant interact with it

**Encoding**

- **Protobuf**, receive the messages as serialized bytes
- **Json**, the messages can also be received as Json text dumps. This string is created from the protobuf message format so it has the same field names. This works both ways the frontend would send Json string to the bridge to communicate. For example a [Pose message](#Pose) would be received as:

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

## Communicating Hand States

Hand movement is done as a two way process, where the VR environment sends a desired state to the simulation environment which tries to manipulate a physical body to reach that state. The simulation sends a message back with the actual state of the physical body. This allows that collisions and physical interactions are simulated entirely on the physics engine site. On the VR Site this is shown as a ghost hand following the controller directly and the actual hand following the simulated hand state: 

![Ghost Hand & simulated Hand](assets/GhostHandRepr.png)


## Implementing a Frontend
There are currently multiplie "features" that a frontend needs to implement to porperly interact with the Bridge.

### Connecting the websocket & Parsing Messages
The engine needs to be capable of connecting a Websocket with crisp, the websocket is unsecured. as stated above crisp expects and Encoding style and a Participation style as handshake arguments.
**Hand Shake Arguments**  
- "Encoding": "Json" / "Protobuf"  
- "Interaction" : "Spectator" / "Participant"  

**Message Parsing**  
The Messages received and send are either Json or Protobuf encoded. If they are Json encoded the message needs to be converted from a string to the relevant dictionary/map representation
```python
import json
msg = json.loads(string_message)
```
When utilizing the Protobuf encoding there are two decoding steps that utilize the platform specific Protobuf implementation
```python
msgContainer = Router()
msgContainer.ParseFromString(string_message)

if msgContainer.endpoint == "Pose/Array":
    msg = PoseArray()
    msg.ParseFromString(msgContainer.data)
...
```

When a client connects they should subscribe to "Info" endpoint on which a message with the client ID will be sent. This client ID can be used to identify if a message was intended to be received by this client.

**Subscribing**
Subscribing is done by sending a Request message in the form of
```python
subRequest = Request()
subRequest.id = 99
subRequest.type = "Subscribe"
subRequest.ask = "endpoint/to/subscribe/to"

msg = Router()
msg.endpoint = "Request"
msg.data = message.SerializeToString()
```
Only after subscribing will the server send messages on that endpoint.

### World Cloning and Synchronization
The scene endpoint "Scene/Get" is used to receive scene messages. The scene message needs to be parsed and the appropriate model needs to be created. Furthermore, models will be identified by the unique hierarchical name. This name is used both in the Pose messages and Scene messages. So the general process can be:
1. Subscribe to Scene/Get  
    1.1 Create a new model based on the geometry and material  
    1.2 models are strictly collision or visual, which is defined by the "is_collision" attribute  
    1.2 A model can have the attribute is_static which signifies that they will never move during the simulation  
    1.3 Add the model to the world  
    1.4 for each child model repeat  
2. Subscribe to PoseArray/Get  
    2.1 For each pose in the message find the model based on the name  
    2.2 if the name begins with "vrsim_" they are internal models and might not be needed, i.e. poses for the hands which are handled by the seperate HandState/Get endpoint  
    2.3 set the new pose for the model  

### World Interaction
World interaction can be done in multiple ways, depending on the VR Environment and the Physics Engine capabilities. 
**Simple Interaction**
The simplest implementation is a two way syncronised hand representation. The user sends a desired hand position with the HandState message over "Hand/Set" and receives an actual hand position over "Hand/(Left|Right)/Get".  
The actual interaction with the world is handled over the message attributes:
```    
bool grabbing = 4;
string grabedObject = 5;
```
that are send from the client to the engine. how and when an object is grasped needs to be implemented on the client side themselves. When grabbing is set to true and grabedObject is a vaild model, i.e. with the proper hierachial designation Parent::Child1::model, the engine will attach the model to the hand, when grabbing is set to false the model is again detached.

**Finger Tracking**
A more complex interaction can be done directly with controlling the fingers to interact physicaly with the environment. This is not supported by all physics engine (currently only muJoCo). 
The hand root position is still communicated through the "Hand/Set" and "Hand/(Left|Right)/Get" channels. In addition to this the finger positions are send over "Skeleton/Set".
For this the global pose of the bone needs with the name "mocap_" + bone_name where the bone names follows this naming scheme´
- Thumb_Metacarpal_L
- ...
- Thumb_Tip_L
Subsequently the actual reached poses for each bone are send back over "Skeleton/Get" 

#### Bone Names
- Thumb_Metacarpal_(R|L)
- Thumb_Proximal_(R|L)
- Thumb_Distal_(R|L)
- Thumb_Tip_(R|L)
- Index_Metacarpal_(R|L)
- Index_Proximal_(R|L)
- Index_Intermediate_(R|L)
- Index_Distal_(R|L)
- Index_Tip_(R|L)
- Middle_Metacarpal_(R|L)
- Middle_Proximal_(R|L)
- Middle_Intermediate_(R|L)
- Middle_Distal_(R|L)
- Middle_Tip_(R|L)
- Ring_Metacarpal_(R|L)
- Ring_Proximal_(R|L)
- Ring_Intermediate_(R|L)
- Ring_Distal_(R|L)
- Ring_Tip_(R|L)
- Little_Metacarpal_(R|L)
- Little_Proximal_(R|L)
- Little_Intermediate_(R|L)
- Little_Distal_(R|L)
- Little_Tip_(R|L)
- Palm_(R|L)