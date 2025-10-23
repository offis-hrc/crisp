\page bindings Bindings
\ingroup documentation
[Table of Content](@ref index)
# Bindings

the frontend is fully implemented as a Godot VR application and a python package are provided as bindings

## Godot

> Godot Version: 4.4.1 

The Godot bindings are packaged as an **add-on**, but a ready-to-run project is available under `bindings/Godot`.  
You can launch it by importing the `project.godot` file from the Godot editor.
The project is pre-configured to start in a **lobby scene**, where users can:

- Configure the **IP address and port** of the CRISP bridge.
- Adjust other VR settings before entering the simulation.

![ScoringPlot.png](assets/Lobby.PNG)

### VR Interaction

- **Hand Tracking:** The virtual hands follow the trajectory of the simulated hands.  
- **Object Interaction:** Pick up objects using the trigger button on the respective controller.  
- **Camera Control:** Left joystick adjusts the camera angle.  
- **Player Movement:** Right joystick moves the user within the virtual environment.

### Running the Project

- From the editor: Use **Run Project (F5)** to start directly in SteamVR.  
- Exporting to Android-based VR (e.g., Pico 4) requires an **Android export template**. [Tutorial](https://youtu.be/ZckQ-6ocHrI?si=opR9ugClmjwLetFe).

## Python

The Python package is a **thin wrapper** around the [websockets](https://websockets.readthedocs.io/en/stable/) library.  

It provides:

- Easy **subscription** to endpoints.
- Sending messages to the bridge.
- Automatic **callback invocation** when messages are received.

```python

from CrispBindings import messages
from time import sleep
from scipy.spatial.transform import Rotation as R


def printer(msg):
    print(msg)


# import numpy as np

currentR = R.from_quat([0, 0, 0, 1])
deltaR = R.from_quat([0, 0, 0.03 ,1])

PoseMessage = messages.Pose()
PoseMessage.name = "Box1"
RouterMessage = messages.Router()
RouterMessage.ParseFromString(b'\n\x07Request\x12\x17\x08c\x12\tSubscribe\x1a\x08Hand/Get')

print(RouterMessage)
exit()

if __name__ == "__main__":
    socket = VRSimWebSocket()
    socket.connect()

    while (not socket.isConnected):
        sleep(0.5)

    socket.configure({
        "throttle" : "1",
        "throttle-Scene/Get" : "100" 
    })
    socket.setVRMode(True)
    sleep(1)
    socket.subscribe("Pose/Get",printer)
    # socket.send("Pose/Set", PoseMessage)

    try:
        while True:
            currentR = currentR * deltaR
            quatArr = currentR.as_quat()
            PoseMessage.position.x = randint(0,100)/100
            PoseMessage.position.y = randint(0,100)/100
            PoseMessage.position.z = randint(0,100)/100
            PoseMessage.orientation.x = quatArr[0]
            PoseMessage.orientation.z = quatArr[2]
            PoseMessage.orientation.w = quatArr[3]
            print(PoseMessage)
            socket.send("Pose/Set", PoseMessage)
            sleep(1)
    except KeyboardInterrupt:
        pass

    socket.setVRMode(False)
```