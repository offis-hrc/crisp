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
        

    def on_end(self,args):
        print("END ", args)
        
class CustomTimer(crisp.TimerConditional):

    def __init__(self, timeout = 1000):
        super().__init__()
        self.timeout = timeout

    def on_start(self,args):
        print("Starting", self.name)
        self.start_time = crisp.time()

    def on_update(self,args):
        pass
        # print("update at ", (crisp.time() - self.start_time)*1e-6)

    def on_timeout(self):
        print(self.name,"PYTHON TIMEOUT")
        self.setActive(True)

class CustomBool(crisp.BooleanConditional):

    def __init__(self,cond1,cond2):
        super().__init__()
        self.condition1 = cond1
        self.condition2 = cond2
        self.boolType = "XOR"

    def on_start(self,args):
        print("Boolean Condition started")
    
    def on_end(self,args):
        print("Boolean condition ended")

condition1 = CustomTimer(2000)
condition2 = CustomTimer(5000)

crisp.register("Condition1", condition1)
crisp.register("Condition2", condition2)

b = CustomBool(condition1,condition2)
crisp.register("bool", b)
condition1.start()
condition2.start()

# crisp.register("boolen", b)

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
