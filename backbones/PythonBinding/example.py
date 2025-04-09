from pprint import pprint
import vrsim
# import numpy as np
# from EventManager import *
# from time import time

# start = time()
# once = True

def echo(msg):
    print("==== I am in Python ====")
    pprint(msg)

vrsim.subscribe("Collision/Get", echo)

# def _cb(msgs):

#     for collision in msgs["collision"]:
#         n1 :str= collision["model1"]["name"]
#         n2 :str= collision["model2"]["name"]
#         if n1.startswith("vrsim") or n2.startswith("vrsim"):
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
