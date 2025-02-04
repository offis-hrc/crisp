#!/usr/bin/env python


import asyncio
from VRSimBindings import messages
# from VRSimBindings.VRSimBindings import VRSimWebSocket
# from time import sleep
# from random import randint
# subRequest = messages.Request()
# subRequest.id = 1
# subRequest.type = "Subscribe"
# subRequest.ask = "Scene/Get"
# msg = messages.Router()
# msg.endpoint = "Request"
# msg.data = subRequest.SerializeToString()

def printer_and_request(message):
    for model in message.models:
        try:
            print(model.mesh.filename)
            socket.requestFile(model.mesh.filename)
        except:
            pass
def printer(msg):
    print(msg)

# from scipy.spatial.transform import Rotation as R
# import numpy as np

# currentR = R.from_quat([0, 0, 0, 1])
# deltaR = R.from_quat([0, 0, 0.03 ,1])

PoseMessage = messages.Pose()
PoseMessage.name = "PythonUser"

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
        "userName" : "PythonUser",
        "actorModel" : "Hands.dae",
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