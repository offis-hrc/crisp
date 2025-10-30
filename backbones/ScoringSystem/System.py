import time
import threading
import crisp
import numpy as np
import json
import os
from datetime import datetime
from pathlib import Path

class Scoring:
    def __init__(self):
        self.data = {
            "score": 0.0,
            "history": []
        }
        self.start_time = time.time()
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        path = Path(os.path.join(os.path.dirname(os.path.realpath(__file__)),"log"))
        path.mkdir(parents=True, exist_ok=True)
        self.filepath = os.path.join(path,f"score_{timestamp}.json")
        print(f"SCORING FILE : {self.filepath}")
        self._write_file()

    def __call__(self, event: str, num: float):            
        elapsed = time.time() - self.start_time
        self.data["history"].append({
            "event": event, 
            "value": num,
            "time": round(elapsed, 3)}
        )

        self.data["score"] += num
        self._write_file()

    def _write_file(self):
        with open(self.filepath, "w") as f:
            json.dump(self.data, f, indent=2)

score = Scoring()

# === Systems === #
# class CollisionCheck():

#     model1 = ""
#     model2 = None

#     def __init__(self,model1,model2=None):
        
#         self.model1 = model1
#         self.model2 = model2

#         if self.model2 == None:
#             crisp.subscribe("Collision/Get", self._cbNone)
#         else:
#             crisp.subscribe("Collision/Get", self._cb)

#     def _cb(self,msg):
#         for collision in msg["collision"]:
#             print(collision)
#         #     n1 :str= collision["model1"]["name"]
#         #     n2 :str= collision["model2"]["name"]
#         #     if n1.startswith("vrsim") or n2.startswith("vrsim"):
#         #         continue

#         #     if n1.startswith(self.model1) and n2.startswith(self.model2):
#         #         if self.precond(n1,n2,collision):
#         #             self.on(n1,n2,collision)
#         #     elif n2.startswith(self.model1) and n2.startswith(self.model1):
#         #         if self.precond(n2,n1,collision):
#                     # self.on(n2,n2,collision)

#     def _cbNone(self,msg):
#         for collision in msg["collision"]:
#             n1 :str= collision["model1"]["name"]
#             n2 :str= collision["model2"]["name"]
#             if n1.startswith("vrsim") or n2.startswith("vrsim"):
#                 continue
#             if n1.startswith(self.model1):
#                 # print("Model found ", n1 , "=>", n2)
#                 if self.precond(n1,n2,collision):
#                     self.on(n1,n2,collision)
#             elif n2.startswith(self.model1):
#                 # print("Model found ", n2 , "=>", n1)
#                 if self.precond(n2,n1,collision):
#                     self.on(n2,n1,collision)

#     def precond(self,n1,n2,kwargs = {}):
#         return True

#     def on(self,n1,n2,kwargs = {}):
#         pass

# class CollisionCheck():
    
#     model1 = ""
#     model2 = None

#     def __init__(self, model1, model2=None):
#         self.model1 = model1
#         self.model2 = model2


# class PositionCheck():
#     model1 = ""
#     model2 = None

#     def __init__(self,model1,model2=None):
#         self.model1 = model1
#         self.model2 = model2

#         if self.model2 == None:
#             crisp.subscribe("PoseArray/Get", self._cbNone)
#         else:
#             crisp.subscribe("PoseArray/Get", self._cb)

#     last_pos1 = np.array([0,0,0])
#     last_pos2 = np.array([0,0,0])

#     def _cb(self,msg):
#         for pose in msg["poses"]:
#             n :str= pose["name"]
#             if n == self.model1:
#                 self.last_pos1 = np.array([pose["position"]["x"],pose["position"]["y"],pose["position"]["z"]])
#                 if self.potential(self.last_pos1,self.last_pos2):
#                     self.on(self.last_pos1,self.last_pos2)
#             elif n == self.model2:
#                 self.last_pos2 = np.array([pose["position"]["x"],pose["position"]["y"],pose["position"]["z"]])
#                 if self.potential(self.last_pos1,self.last_pos2):
#                     self.on(self.last_pos1,self.last_pos2)


#     def _cbNone(self,msg):
#         for pose in msg["poses"]:
#             n :str= pose["name"]
#             if n == self.model1:
#                 self.last_pos1 = np.array([pose["position"]["x"],pose["position"]["y"],pose["position"]["z"]])
#                 if self.potential(self.last_pos1,None):
#                     self.on(self.last_pos1)

#     def potential(self,pose1,pose2=None) -> bool:
#         # print("potential ", self.model1)
#         return True

#     def on(self,pose1,pose2=None):
#         pass

# class TimerCheck():
    
#     thread = None

#     def __init__(self, timeout = 1):
#         self.timeout = timeout
#         self.thread = threading.Timer(self.timeout, self._on_timeout)

#     def start(self):
#         self.onStart()
#         if self.thread and self.thread.is_alive():
#             self.thread.cancel()

#         self.thread = threading.Timer(self.timeout, self._on_timeout)
#         self.thread.start()

#     def stop(self):
#         self.thread.cancel()
#         self.onEarlyStop()

#     def _on_timeout(self):
#         print("TIMEOUT")
#         if self.potential():
#             self.on()

#     def potential(self) -> bool:
#         return True

#     def onStart(self):
#         pass

#     def onEarlyStop(self):
#         pass

#     def on(self):
#         pass