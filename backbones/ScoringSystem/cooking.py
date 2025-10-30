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

# - [x] on floor condition
# - [x] in pot condition
# - [x] on stove condition
# - [x] on stove timer
# - [x] table set condition

# determines the threshold if an object is in a certain position
# used for the stove condition and table set condition
IN_POSITION_DISTANCE_THRESHOLD = 0.05
BURNED_TIMER_MS = 5000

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
        score(f"FloorCondition [{name}]", -5)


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
        else:
            name = msg["model1"]["name"].split("::")[0]
        try:
            index = self.vegtables.index(name)
            if not self.inpot[index]:
                print(f"{name} now in pot")
                score(f"InPot [{name}]" , 5)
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
        self.burned = True
        print("Content Burned")

    def on_end(self):
        self.time = crisp.time() - self.start_time
        self.ratio = self.time/self.timeout
        print("Stove Timer stopped")

class PotOnStoveCondition(crisp.PositionConditonal):


    stovePos = np.array([1.30,0.53,1.14])
    onStove = False
    
    def __init__(self, potContent):
        super().__init__()
        self.model = "Pot"
        self.timer = StoveTimer(BURNED_TIMER_MS)
        self.burned = False
        self.potContent = potContent

    def on_update(self,msg):

        # check if timer timedout and have early exit if the content is burned
        if not self.burned and self.timer.burned:
            self.burned = True
            score("PotStove Burned ", -5)
        if self.burned:
            return

        pos = np.array([msg["position"]["x"],msg["position"]["y"],msg["position"]["z"]])
        dist = np.linalg.dist(self.stovePos - pos)
        if dist <= IN_POSITION_DISTANCE_THRESHOLD and not onStove:
            onStove = True
            self.timer.start()
            print("Pot on stove")
        elif onStove:
            self.timer.end()
            print(f"Pot of stove: {self.timer.time} | {self.timer.ratio}")
            
            # score based on the number of ingredients in the pot
            s = sum(self.potContent.inPot) * 3
            score("PotStove done", s)

class PanOnStoveCondition(crisp.PositionConditonal):


    stovePos = np.array([1.30,0.53,1.14])
    onStove = False
    
    def __init__(self):
        super().__init__()
        self.model = "Pan"
        self.timer = StoveTimer(BURNED_TIMER_MS) 
        self.burned = False

    def on_update(self,msg):

        if not self.burned and self.timer.burned:
            self.burned = True
            score("PanStove Burned ", -5)
        if self.burned:
            return

        pos = np.array([msg["position"]["x"],msg["position"]["y"],msg["position"]["z"]])
        dist = np.linalg.dist(self.stovePos - pos)
        if dist <= IN_POSITION_DISTANCE_THRESHOLD and not onStove:
            onStove = True
            self.timer.start()
            print("Pan on stove")
        elif onStove:
            onStove = False
            self.timer.end()
            print(f"Pan of stove: {self.timer.time} | {self.timer.ratio}")
            score("PanStove ", 5)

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
    # TODO find out the exact table positions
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
            if dist <= IN_POSITION_DISTANCE_THRESHOLD:
                if self.occupied[i] == -1:
                    self.occupied[i] = num
                    print(f"Plate {num} placed on index {i}")
                    score(f"TableSet [Plate_{num}]", 5)
                elif self.occupied[i] != num:
                    print(f"Plate {num} placed on index {i} but already occupied by {self.occupied[i]}")


onFloor = OnFloorCondition()
crisp.register("onFloor", onFloor)

inPot = InPotCondition()
crisp.register("inPot", inPot)

potOnStove = PotOnStoveCondition()
crisp.register("potOnStove", potOnStove)

panOnStove = PanOnStoveCondition()
crisp.register("panOnStove", panOnStove)


# inPotDebug = InPotConditionDebug()
# crisp.register("inPotDebug", inPotDebug)

tableSet = TableSetPosition()

