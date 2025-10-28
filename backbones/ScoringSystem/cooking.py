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

class Mushroom:
    timeInPan = 0
    timeInPot = 0

class Carrot:
    timeInPot = 0

class Plate:
    position = np.array
    onPosition = -1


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
        
        for i in range(4):
            table_pos = self.positions[i]
            dist = np.linalg.dist(table_pos-pos)
            if dist <= 0.05:
                if occupied[i] == -1:
                    occupied[i] = num
                    print(f"Plate {num} placed on index {i}")
                    score(f"Plate_{num}_set", 5)
                else:
                    print(f"Plate {num} placed on index {i} but already occupied by {occupied[i]}")


class OnStoveCondition(crisp.PositionConditonal):

    
    class StoveTimer(crisp.TimerConditional):
        def __init__(self, timeout = 1000):
            super().__init__()
            self.timeout = timeout
            self.burned = False

        def on_start(self,args):
            self.start_time = crisp.time()

        def on_timeout(self):
            self.time = self.timeout
            self.ratio = 1
            print("Pot content Burned")

        def on_end(self):
            self.time = crisp.time() - self.start_time
            self.ratio = self.time/self.timeout
            print("Stove Timer ended")
        

    stovePos = np.array([1.30,0.53,1.14])
    onStove = False
    
    def __init__(self):
        super().__init__()
        self.model = "Pot"
        self.timer = StoveTimer(5000) 

    def on_update(self,msg):
        pos = np.array([msg["position"]["x"],msg["position"]["y"],msg["position"]["z"]])
        dist = np.linalg.dist(stovePos - pos)
        if dist <= 0.05 and not onStove:
            onStove = True
            timer.start()
            print("Pot on stove")
        elif onStove:
            timer.end()
            print(f"Pot of stove: {self.timer.time} | {self.timer.ratio}")

            

state = {
    "Mushroom1" : Mushroom(),
    "Mushroom2" : Mushroom(),
    "Mushroom3" : Mushroom(),
    "Carrot1" : Carrot(),
    "Carrot2" : Carrot(),
    "Carrot3" : Carrot(),
    "Carrot4" : Carrot(),
    "Plate_1" : Plate(),
    "Plate_2" : Plate(),
    "Plate_3" : Plate(),
    "Plate_4" : Plate()
}

onFloor = OnFloorCondition()
crisp.register("onFloor", onFloor)

inPot = InPotCondition()
crisp.register("inPot", inPot)

# inPotDebug = InPotConditionDebug()
# crisp.register("inPotDebug", inPotDebug)

tableSet = TableSetPosition()

