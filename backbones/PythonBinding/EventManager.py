import numpy as np
from pprint import pprint
class EventManager:
    internalSubscribers = {}
    externalSubscribers = {}
    internalMsgBuffer = []
    externalMsgBuffer = []

    @staticmethod
    def subscribe(endpoint, cb, internal = False):
        if internal:
            if not endpoint in EventManager.internalSubscribers:
                EventManager.internalSubscribers[endpoint] = []
            EventManager.internalSubscribers[endpoint].append(cb)
        else:
            if not endpoint in EventManager.externalSubscribers:
                EventManager.externalSubscribers[endpoint] = []
            EventManager.externalSubscribers[endpoint].append(cb)

    @staticmethod
    def send(endpoint, msg, intenal = True):
        if intenal:
            EventManager.internalMsgBuffer.append(msg)
        else:
            EventManager.externalMsgBuffer.append(msg)


# class SceneGraph:

#     class Entity:
#         name = ""
#         position = np.array([0,0,0])
#         orientation = np.array([0,0,0])
#         parent = None
#         children = []
#         _raw = {}

#         def __repr__(self):
#             return self.name


#     _entities = {}

    
#     def get(self,name):
#         if name in self._entities:
#             return self._entities[name]
#         return None
    
#     def tree(self):
#         return self._entities

#     def dumpTree(self):
#         print("===== Tree =====")
#         for key in self._entities:
#             entity = self._entities[key]
#             print(key, type(entity.parent))
#             if entity.parent == None:
#                 print("|- ", entity.name)
#                 # print("├─ ", entity.name)
#                 self._dumpBranch(entity,1)


#     def _dumpBranch(self,entity,depth=0):
#         print("_dumpBranch", entity.children)
#         for child in entity.children:
#             print("| "*depth, "|- ", child.name)
#             if len(child.children) > 0:
#                 self._dumpBranch(child,depth+1)

#     def __init__(self):
#         EventManager.subscribe("Scene/Get",self._cb,True)

#     once = True

#     def _cb(self,msg):
#         # print(msg)
#         for model in msg["models"]:
#             self._handle(model)

#         # print(self._entities)

#         # if self.once:
#         #     self.dumpTree()
#         #     self.once = False
    

#     def _handle(self,model,parent=None):
        
#         _pos = model["position"]
#         _pos = np.array([_pos["x"],_pos["y"],_pos["z"]])
#         _orientation = model["orientation"]
#         _orientation = np.array([_orientation["x"],_orientation["y"],_orientation["z"],_orientation["w"]])
        
#         if not model["name"] in self._entities:
#             print("New: ", model["name"])
#             self._entities[model["name"]] = SceneGraph.Entity()
#             self._entities[model["name"]].name = model["name"]
#             if parent != None:
#                 print("\tParent: ", parent)
#                 self._entities[model["name"]].parent = parent
#                 parent.children.append(self._entities[model["name"]])
#                 print("\tParent Children: ", parent.children)

#         self._entities[model["name"]].position = _pos
#         self._entities[model["name"]].orientation = _orientation
#         self._entities[model["name"]]._raw = model

#         # print(model["name"], model["models"])
#         for _model in model["models"]:
#             # print(_model["name"])
#             self._handle(_model, self._entities[model["name"]]) 

# sceneGraph = SceneGraph()