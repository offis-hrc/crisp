from pprint import pprint
import crisp
# import numpy as np
# from EventManager import *
# from time import time

# import pkgutil

# pprint(list(pkgutil.iter_modules()))

# start = time()
# once = True

class CustomCond(crisp.CollisionConditional):
    
    def __init__(self):
        super().__init__()
        self.model = "box1"


    def start(self,args):
        print("START ", args)
        

    def end(self,args):
        print("END ", args)
        

cond = CustomCond()
crisp.register("Condition1", cond)

# val = True

# def echo1(msg):
#     # global val
#     # print("==== I am in Python ====")
#     print("START")
#     pprint(msg)

# def echo2(msg):
#     # global val
#     # print("==== I am in Python ====")
#     print("END")
#     pprint(msg)


# crisp.subscribe("CollisionAvg/Start", echo1)
# crisp.subscribe("CollisionAvg/End", echo2)

# def _cb(msgs):

#     for collision in msgs["collision"]:
#         n1 :str= collision["model1"]["name"]
#         n2 :str= collision["model2"]["name"]
#         if n1.startswith("crisp") or n2.startswith("crisp"):
#             continue
#         if n1.startswith("floor"):
#             print(n1," => ",n2)
#         elif n2.startswith("floor"):
#             print(n2," => ",n1) 

# print("=======================")
# print("IM STARTED")
# EventManager.subscribe("Collision/Get",echo,True)
# EventManager.subscribe("Hand/Set",echo)
# EventManager.subscribe("Hand/Left/Get",echo,True)

# while True:
#     time.sleep(1)
#     print("Hello")
    # print(SceneGraph.tree())
