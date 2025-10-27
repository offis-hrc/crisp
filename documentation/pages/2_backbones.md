\page backbones Backbones
\ingroup documentation
[Table of Content](@ref index)

\anchor physics-backbones
# Physics Backbones

Currently, there are three physics backbones, but only the **MuJoCo Backbone** is fully integrated with the current architecture.

### MuJoCo physics Backbones

> [!IMPORTANT]
> Requires MuJoCo 3.2.5.

To use the MuJoCo Backbone:

1. Build the plugin at `backbones/MuJoCo/plugin`.  
2. Move the shared library (`libMJVRSimPlugin.so` or `MJVRSimPlugin.dll`) to the MuJoCo library directory for your distribution.  
3. Include the plugin as an extension in the world XML:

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
</mujoco>
```
- The backbone does not allow runtime spawning of models, so the Factory/Create endpoint is not implemented. 
- Hand and body models are located under `models/MuJoCo`.  
- The models provided are the `(left/right)Hand/interaction.xml` which are used for the button based interaction scheme and the `(left/right)Hand/model_0.xml` which are used for the visualizing the finger tracking. 
- The `humanoid/humanoid_0.xml` model is the body representation.  
For the model_0.xml and humanoid_0.xml have 3 versions with different IDs to allow up to 3 simultaneous users, due to limitations we made separate models for those, the only difference is the naming scheme `vrsim_0_...` to `vrsim_n_...` and models for further users can be made relatively easy. 
- The backbone uses an internal mapping from the client ID to a simulation ID for each participant, this mapping is done bidirectionally and ensures a client is associated with an existing physics model.  
To include the different models use:  

**Include user specific models**  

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

**Hand & Body representation**

```xml
  <include file="vrsimmodels/MuJoCo/humanoid/assets.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_0.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_1.xml"/>
  <include file="vrsimmodels/MuJoCo/RightHand/model_0.xml"/>
  <include file="vrsimmodels/MuJoCo/LeftHand/model_0.xml"/>
```

\anchor auxiliary-systems
# Auxiliary Systems
Auxiliary systems are backbones that are not a physics engine but handle some other functionality:
- Recording System
- Python Interface
- Scoring System

## Recording System

A simple recording and replay system is added to make the later development and testing of the Scoring system or other system easier. The recorder supports three recording and one replay mode:

```c++
enum Mode {
	REPLAY,
	RECORD_ENGINE,
	RECORD_CLIENT,
	RECORD_BOTH,
};
```

When replaying the behavior changes based on if an active physics engine is connected. If no engine is connected all recorded messages are replayed based on the system time. If an engine is connected the messages are replayed in sync with the physics engines simulation time and recorded messages going from engine to the client are blocked as to not double broadcast messages from the recording and the running physics' engine. The recorder utilizes the existing message infrastructure and thus any backend/client that works with the normal system should be automatically working with the replaying messages.
A recording\\replay is controlled with the `cmd` commands

- `--record "file_to_record_to.bin"`
- `--record-engine "file_to_record_to.bin"`
- `--record-client "file_to_record_to.bin"`
- `--replay "file_to_replay.bin"`

## Python Interface

To facilitate an easy way to implement and test backbones that might be changed frequently a python interface is introduced. It utilizes the pybind11 embedded mode to allow the bridge to start a python file. 
A python file is started with the (repeatable) `cmd` argument:  
` -s "./relative/path/to/script.py`  
The python interface currently has access to the functionalities to subscribe to a topic and send messages.
Messages are passed from and to the python script as dictionaries and converted internally in the bindings to the `protobuf` equivalent.
The python interface can be used as follows:

```python
# script.py
import crisp

def echo(msg):
    
    outmsg = {
        "id" : 1,
        "type" : "Mushroom1",
        "ask" : "-0.05,-0.05,-0.05,0"
    }
    crisp.send("Scene/Change", outmsg)
    
crisp.subscribe("Scene/Get", echo)
```

## Scoring System

The Scoring System is implemented on top of the python interface and uses an global class that can track the score as "events", where an "event" can be triggered with a certain name and the effect on the score. This will than be saved to a log file that records the total score and the event history of that run. The Scoring class is implemented in Systems.py and a new event is added to the score history via `score("Event" , 5)`.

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

Various Conditional logic classes are provided to make interaction with the simulation easier. They inherit from the base Conditional class. This provides fout functions that can be overriden in python:
- `condition(args : dict) -> bool` this is called when the base condition is met and filters for the specific conditions of the child class. `Args` is a dict of the message that triggerd the base conditional
- `on_start(args: dict)` this is called when the condition is first fulfilled
- `on_update(args: dict)` this is called continuously whilst the condition is met
- `on_ebd(args: dict)` this is called when the condition is not met anymore

The user can take one of the predefined Conditions and override them as a child class:  

- `PositionCondition` 
  - every time the position of the model `self.model` is updated the Condition triggers, this can for example be used to check if a model is on or near a certain point. In the demonstration scenario it is used to check if the Pot is currently on the Stove
- `CollisionConditon` 
  - every time the models `self.model` collides with `self.model2` the condition is triggered. If `self.model2` is not set it will trigger on any collision with `self.model`. In the example scenario this is used to check if anything hit the ground floor.
- `TimerConditional`
  - This conditional can start a timer with `start()`, after `self.timeout` milliseconds the `on_timeout()` function is called. If `end()` is called the timer is stopped
- `BooleanConditional`
  - This conditional takes in two other conditionals and compares them with a boolean 

```python
class OnFloorCondition(crisp.CollisionAvgConditional):

    def __init__(self):
        super().__init__()
        self.model = "floor"

    def on_start(self, msg):
        if msg["model1"]["name"].startswith("floor"):
            name = msg["model2"]["name"]
        else:
            name = msg["model1"]["name"]
        print("["  ,name , "] Fell on Floor condition: ")
```

The history of the scores can later be plotted with the "timeline.py" script in the ScoringSystem folder. An example history can look like this:

![ScoringPlot.png](assets/ScoringPlot.png)
