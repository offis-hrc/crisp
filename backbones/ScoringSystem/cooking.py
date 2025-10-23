from pprint import pprint
import time
import threading
import crisp
import numpy as np
import json
import os
from datetime import datetime
from pathlib import Path
from System import *


# def debugPrint(msgs):
#     for msg in msgs["collision"]:
#         n1 = msg["model1"]["name"]
#         n2 = msg["model2"]["name"]
#         if n1.startswith("f") or n2.startswith("f"):
#             print("Python ATTENTION::::::")
#             print("collision: ", n1, " <-> ", n2)

# crisp.subscribe("CollisionAvg/Started", debugPrint)

## ===== Conditionals ===== ##

# - [ ] on floor condition
# - [ ] in pot condition
# - [ ] on stove condition
# - [ ] on stove timer
# - [ ] table set condition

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


class InPotCondition(crisp.CollisionAvgConditional):
    
    def __init__(self):
        super().__init__()
        self.model = "Pot"
        self.vegtables = [
            "Carrot1","Carrot2","Carrot3","Carrot4",
            "Mushroom1","Mushroom2","Mushroom3"
        ]
        self.inpot = [False,False,False,False,False,False,False]

    def on_start(self, msg):
        if msg["model1"]["name"].startswith("Pot"):
            name = msg["model2"]["name"].split("::")[0]
            other = msg["model1"]["name"]
        else:
            name = msg["model1"]["name"].split("::")[0]
            other = msg["model1"]["name"]
        try:
            index = self.vegtables.index(name)
            if not self.inpot[index]:
                print(f"{name} now in pot")
            self.inpot[index] = True
        except:
            index = -1

    def on_end(self,msg):
        if msg["model1"]["name"].startswith("Pot"):
            name = msg["model2"]["name"].split("::")[0]
            other = msg["model1"]["name"]
        else:
            name = msg["model1"]["name"].split("::")[0]
            other = msg["model1"]["name"]
        try:
            index = self.vegtables.index(name)
            if self.inpot[index]:
                print(f"{name} now not it pot")
            self.inpot[index] = False
        except:
            index = -1

        # print(f"[{name}] in Pot with [{other}]")

class TableSetPosition():

    class PositionTracker(crisp.PositionConditonal):

        def __init__(self,num, parent):
            super().__init__()
            self.model = "Plate_" + str(num)
            self.num = num
            self.parent = parent
            print("TRACKING: ", self.model)

        def on_update(self,msg):
            pos = np.array([msg["position"]["x"],msg["position"]["y"],msg["position"]["z"]])
            # print("Num: ", pos)
            self.parent.on_update(self.num, pos)

    occupied = [-1,-1,-1,-1]
    positions = np.array([[0,0,0],[0,0,0],[0,0,0],[0,0,0]])

    def __init__(self):
        self.tracker = [
            self.PositionTracker(1,self),
            self.PositionTracker(2,self),
            self.PositionTracker(3,self),
            self.PositionTracker(4,self)
        ]
        for i in range(4):
            crisp.register(f"Plate_{i}_tracker", self.tracker[i])
    
    def on_update(self, num , pos):
        pass

class OnStoveCondition():
    stove_pos = np.array([0,0,0])
    pass

onFloor = OnFloorCondition()
crisp.register("onFloor", onFloor)

inPot = InPotCondition()
crisp.register("inPot", inPot)

# inPotDebug = InPotConditionDebug()
# crisp.register("inPotDebug", inPotDebug)

tableSet = TableSetPosition()

