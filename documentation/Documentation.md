# Communication

The Physics Engine & the VR Implementation Communicate over a bridged. The bridge connects the VR environments via a websocket with each Environment having a unique id attached to its messages. The Backends are implemented via a `Backbone` class that is responsible to process and send Data to the VR Users. The communication is facilitated through protobuf messages or in the corresponding Json format as text. 

![Architecture Overview](ArchitectureOverview.png)

 The bridge services multiple Endpoints that send data with different messages. These endpoints are as follows:

- **VR -> Simulation**
  - **VR/Enter** & **VR/Exit** \[[Config](#Config)]
    - The VR environment sends these messages when entering or exiting the VR Environment, they are used to notify the Backend on the amount of concurrent users and to prepare the simulation for a new user
  - **Pose/Set** & **PoseArray/Set** \[[Pose](#Pose)]
    - These endpoints are used by the VR Environment to set the Pose of a simulation object directly
  - **Scene/Change** \[Request\] 	-
    - This is a endpoint which allows to change some aspects of a scene. For example changing the color of an object or toggling visibility. The Request message fields is used as follows:
      - ***id*** 
        - The type of modification 0: Change color, 1: relative change to color, 2: set visibility 		
      - ***type***
        - The model name that the effect should be applied to 		
      - ***ask***
        - the value which the parameter should be changed to, can be 0/1 as bool, or "r,g,b,a" for color
  - **Skeleton/Set** \[[Skeleton](#Skeleton)]
    - This endpoint allows the communication of Skeleton poses for animated models, this allows for example the embodiment of a user, by sending the bone poses of the users upper body to the simulation. This is implemented in a way to allow external programs (like motion tracking suite) to supply this data for a given user.
  - **Hand/Set** \[[HandState](#HandState)]
    - On this endpoint the user sends their desired Hand state for the physics engine to reach
  - **Factory/Create** \[[Model](#Model)]
    - This message allows the User to create new models with the given information in the `Model` message. The MuJoCo interface does not support this.
  - **Request** \[[Request](#Request)]
    - This endpoint is for general request to a simulation environment, this can be different for each implemented backend
- **Simulation -> VR**
  - **Scene/Get** \[[Scene](#Scene)]
    - On this endpoint the Backend sends the information on the current scene to a user. The scene contains all Models and Light sources in the simulation world. It is used to dynamically clone the simulation world
  - **Scene/Change** \[Request]
    - The same as from VR -> Simulation to keep both parts in sync
  - **Pose/Get** & **PoseArray/Get** \[[Pose](#Pose)]
    - On this endpoint the Backend sends the poses of individual models.
  - **Hand/Get** \[[HandState](#HandState)]
    - This endpoint returns the actual state of the hand model back to the VR User
    - It also has two further endpoints **Hand/Right/Get** & **Hand/Left/Get** which only send the hand state for the respective hand
  - **Skeleton/Get** \[[Skeleton](#Skeleton)]
    - This sends information of animated models from the backend to the VR environment

These messages are communicated via the [**Router**](#Router)** interface message**. This is used to let the implementation know which endpoint the message belongs to, the message itself is serialized in the `byte data` field. 

![Message Routing Diagramm](MessageRouting.png)

To receive messages a VR Environment first needs to send a subscribe request for that endpoint, this is done via a [request](#Request) message:

```python
msg = Request()
msg.id = 99
msg.type = "Subscribe"
msg.ask = "Endpoint/To/Subscribe"
```

## Model Hierarchy

Since physics engines often have a nested model structure we adapt use a unified representation for them in the messages. The name of a model is always send as the full hierarchy where each child is separated by `::`. This is the style used in Gazebo to represent scoped models. Thus when a pose message has the name `Model::Link1::EndEffector` the pose message intended target is the `EndEffector` model. This style is used to not confuse models with the same structure.

## Communicating Hand States

Hand movement is done as a two way process, where the VR environment sends a desired state to the simulation environment which tries to manipulate a physical body to reach that state. The simulation sends a message back with the actual state of the physical body. This allows that collisions and physical interactions are simulated entirely on the physics engine site. On the VR Site this is shown as a ghost hand following the controller directly and the actual hand following the simulated hand state: 

![Ghost Hand & simulated Hand](GhostHandRepr.png)

# Implementing a Backbone

A Backbone is implemented as a child class of `Backbone`. The parent class provides the receiving endpoints as virtual functions:

```c++
...
// Endpoint [Pose/Set]
virtual void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg){};
// Endpoint [PoseArray/Set]
virtual void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg){};
...
```

and provides helper functions for the sending functions:

```c++
...
void publishPoseUpdate(std::shared_ptr<Pose> msg) {
	RouterMessagePtr outMsg = std::make_shared<Router>();
	std::string data;
	msg->SerializeToString(&data);
	outMsg->set_data(data);
	outMsg->set_endpoint("Pose/Get");
	m_manager->send(outMsg);
}
// Enpoint [PoseArray/Get]
void publishPoseArrayUpdate(std::shared_ptr<PoseArray> msg) {
	RouterMessagePtr outMsg = std::make_shared<Router>();
	std::string data;
	msg->SerializeToString(&data);
	outMsg->set_data(data);
	outMsg->set_endpoint("PoseArray/Get");
	m_manager->send(outMsg);
}
...
```

# Implementing a Frontend

The frontend needs to connect to the bridge via a (unsecured) websocket. Each endpoint that the user wants to receive needs to be subscribed to. A caveat here is that in the websocket handshake headers the frontend can define what type of encoding it wants to use and how to participate:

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

# Scene Integration

1. Start Sim World and VRSim
2. Connect the websocket and load the Mesh List 

   ![Connecting to the Websocket](.attachments.13096518/Pasted%20image%2020250213220443.png)
3. Each model shown needs to be copied into the Godot directory 
   1. models that are not supported by the engine can be imported as a different format and manually set later
4. Now pressing the "Load Scene" button, the `VRSimWorld` scene should be open and populated 

   ![Populated Scene](.attachments.13096518/Pasted%20image%2020250213220836.png)
5. the world will most likely not be cloned perfectly, this can be adjusted now. With the Create Scenes from Models button all models loaded will be saved as a `.tscn` scene under `res://addons/VRSim/tmp/Scenes`

   ![Unfinished Cloned World](.attachments.13096518/Pasted%20image%2020250213221051.png)
6. These scenes can now be manipulated to correctly represent the models in the simulation, this might include 
   - translations/rotations of the model should be done on the `MeshInstance3D` and `RemoteTransform3D` since they are not effected by pose updates. They are the nodes with "...\_visual" or "...\_remote"
   - setting custom model files can be done by setting the mesh property of the `MeshInstance3D` or creating a new Node3D as a parent under the same parent

the texture of a `MeshInstance3D` can also be changed 

![Completed integration](.attachments.13096518/Pasted%20image%2020250213225942.png)

# Recording System

A simple recording and replay system is added to make the later development and testing of the Scoring system or other system easier. It has three recording modes, that change which messages are recorded, this is either only client to engine messages, engine to client messages or both.

```c++
enum Mode {
	REPLAY,
	RECORD_ENGINE,
	RECORD_CLIENT,
	RECORD_BOTH,
};
```

When replaying the behavior changes based on if an active physics engine is connected. If no engine is connected all recorded messages are replayed based on the system time. If an engine is connected the messages are replayed in sync with the physics engines simulation time and recorded messages going from engine to the client are blocked as to not double broadcast messages from the recording and the running physics engine. The recorder utilizes the existing message infrastructure and thus any backend/client that works with the normal system should be automatically working with the replaying messages.
A recording\\replay is controlled with the `cmd` commands

- `--record "file_to_record_to.bin"`
- `--record-engine "file_to_record_to.bin"`
- `--record-client "file_to_record_to.bin"`
- `--replay "file_to_replay.bin"`

# Python Interface

To facilitate an easy way to implement and test backbones that might be changed frequently a python interface is introduced. It utilizes the pybind11 embedded mode to allow the bridge to start a python file. A python file is started with the `cmd` argument:
` -s "./relative/path/to/script.py`
The python interface currently has access to the functionalities to subscribe to a topic and send messages. This allows the backbone the same capabilities as a c++ backend, but will be further expanded with helper classes as currently the implementation is a bit bare bone.
Messages are passed from and to the python script as dictionaries and converted internally in the bindings to the `protobuf` equivalent.
The python interface can be used as follows:

```python
# script.py
import vrsim

def echo(msg):
    
    outmsg = {
        "id" : 1,
        "type" : "Mushroom1",
        "ask" : "-0.05,-0.05,-0.05,0"
    }
    vrsim.send("Scene/Change", outmsg)
    
vrsim.subscribe("Scene/Get", echo)
```

# Scoring System

The Scoring System is implemented on top of the python interface and uses an global class that can track the score as "events", where an "event" can be triggered with a certain name and the effect on the score. This will than be saved to a log file that records the total score and the event history of that run.

```json
{
	score : 5,
	history : [
		{ 
			event : "score_event",
			score: 5,
			time: 12.2
		},
		...
	]
}
```

To make tracking of certain conditions that could be scored easier some "Conditions" are implemented as base classes, these provide an interface with callbacks that trigger when a certain condition is met.
The base virtual interface for the conditions is:

```python
Condition:
	def potential(args = {}) -> bool
	def on(args = {}) -> None
```

The user can take one of the predefined Conditions and override them as a child class, every time the given condition is fulfilled the `potential` function is called where the user can have a final check if the exact conditions re fulfilled and if it returns True the `on` callback is called. The predefined Conditions currently include:

- `PositionCondition` 
  - every time the position of the model `self.model` is updated the Condition triggers, this can for example be used to check if a model is on or near a certain point. In the demonstration scenario it is used to check if the Pot is currently on the Stove
- `CollisionConditon` 
  - every time the models `self.model1` collides with `self.model2` the condition is triggered. If `self.model2` is not set it will trigger on any collision with model 1. In the example scenario this is used to check if anything hit the ground floor.

An example child class of these conditons that checks if an object fell to the ground but only triggers on the first collision can look like this:

```python
class FellOnFloor(CollisionCheck):

    onFloor = []

    def __init__(self, timeout = 5):
				# setting model1 as floor, model2 is None
				# so the condition reports any model colliding with the 	
			  # "floor" model
       super().__init__("floor")
		
		# n1/n2 are the names of the colliding models    
    def precond(self, n1, n2, kwargs={}):
        if n2 not in self.onFloor:
            self.onFloor.append(n2)
						 return True
        return False

    def on(n1,n2,kwargs):
				score(f"FellOnFloor [{n2}]" , -5)
```

The history of the scores can later be plotted with the \`\`timeline.py\`\` script in the ScoringSystem folder. An example history can look like this:

![ScoringPlot (2).png](.attachments.13096518/ScoringPlot%20%282%29.png)

# Messages

## Router

```protobuf
message Router {
  string endpoint = 1;
  bytes data = 2;
  int32 clientID =3;
}
```

## Config

```protobuf
message Config {
    map<string,string> configuration = 1;
}
```

## Request/Response

```protobuf
message Request {
    int32 id = 1;
    string type = 2;
    string ask = 3;
}

message Response {
    int32 id = 1;
    string type = 2;
    string answer = 3;
}
```

## Pose

```protobuf
message vector2 {
    float x = 1;
    float y = 2;
}

message vector3 {
    float x = 1;
    float y = 2;
    float z = 3;
}

message quaternion {
    float x = 1;
    float y = 2;
    float z = 3;
    float w = 4;
}

message Pose {
	string name = 1;
	vector3 position = 2;
    quaternion orientation = 3;
}

message PoseArray {
	repeated Pose poses = 1;
}
```

## Model

```protobuf
message Model {

  string name = 1;

  
  vector3 scale= 2;
  vector3 position = 3;
  quaternion orientation = 4;

  oneof geometry {
      BoxGeometry box = 5;
      CylinderGeometry cylinder = 6;
      CapsuleGeometry capsule = 15;
      SphereGeometry sphere = 7;
      PlaneGeometry plane = 8;
      MeshGeometry mesh = 9;
      EllipsoidGeometry elipsoid = 16;
  }
  bool empty = 10;
  
  // nested model structure is mirrored from simulation to vr
  repeated Model models = 11;
  
  // is_static denotes that a model should not move
  bool is_static = 12;
  
  // denotes that this model should be treated as a collision model only
  bool is_collision = 13;
  Material material = 14;
}

message Color {
  float r = 2;
  float g = 3;
  float b = 4;
  float a = 5;
}

message Material {
  Color ambient  = 1;
  Color diffuse  = 2;
  Color specular = 3;
  Color emissive = 4;
  bool lighting  = 5;
}

message Light {
  string name = 1;
  enum LightType
  {
    POINT       = 0;
    SPOT        = 1;
    DIRECTIONAL = 2;
  }
  LightType type = 2;

  vector3 position = 3;
  quaternion orientation = 4;
  Color diffuse  = 5;
  Color specular  = 6;
  vector3 direction  = 7;
  float range    = 8;
  bool cast_shadows   = 9;
}

message BoxGeometry {
    vector3 size = 1;
}

message CylinderGeometry {
  double radius  = 1;
  double length  = 2;
}

message CapsuleGeometry {
  double radius  = 1;
  double length  = 2;
}

message EllipsoidGeometry {
  double x = 1;
  double y = 2;
  double z = 3;
}

message SphereGeometry {
  double radius  = 1;
}

message PlaneGeometry {
  vector3 normal  = 1;
  vector2 size    = 2;
  float d         = 3;
}

message MeshGeometry {
  string filename = 1;
  vector3 scale  = 2;
}
```

## HandState

The `HandState` is intended to work as a uniform interface for multiple types of interaction styles. I.e. grabbing with a button press would set `grabbing` & `grabedObject` and a hand tracked interaction can set `skeleton` to send Bone poses to the backend. This bloats the message a bit but does not show any performance problems at the moment.

```protobuf
message HandState {
    int32 userID = 1;
    bool right = 2;
    Pose pose = 3;
    bool grabbing = 4;
    string grabedObject = 5;
    Pose anchor = 6;
    oneof skeleton {
        bool skeleton_null = 7;
        SkeletonPose skeleton_value = 8;
    }
}
```

## Scene

```protobuf
message Scene {
    repeated Model models = 1;
    repeated Light lights = 2;
}
```

## Skeleton

```protobuf
message BonePose {
    string bone = 1;
	vector3 position = 2;
    quaternion orientation = 3;
    bool global = 4;
}

message SkeletonPose {
    string model = 1;
    repeated BonePose bones = 2; 
}
```
