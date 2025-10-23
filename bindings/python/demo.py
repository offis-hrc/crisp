#!/usr/bin/env python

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