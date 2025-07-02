# Auxiliary Systems

These are some predefined backbones, that handle various additional functions. This includes a system to record messages send from both client and physics engine, an interface to run a python script as a backbone and and an individualised scoring system made for a Human Robot Collaboration Scenario

## Recording System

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

## Python Interface

To facilitate an easy way to implement and test backbones that might be changed frequently a python interface is introduced. It utilizes the pybind11 embedded mode to allow the bridge to start a python file. 
A python file is started with the (repeatable) `cmd` argument:  
` -s "./relative/path/to/script.py`  
The python interface currently has access to the functionalities to subscribe to a topic and send messages. This allows the backbone the same capabilities as a c++ backend, but will be further expanded with helper classes as currently the implementation is a bit bare bone.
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

![ScoringPlot.png](assets/ScoringPlot.png)
