from pprint import pprint
from EventManager import EventManager
from System import * 
import numpy as np


class GroundCheck(CollisionConditional):
    
    def __init__(self,model=None):
        super().__init__("ground_plane::ground_plane_geom_0_visusal",model)
    
    has_hit = False
    on_ground = []
    counter = 0

    def precond(self, args):

        n1 = args["model1"]["name"]
        n2 = args["model2"]["name"]
        if n1 == self.model1:
            name = n2
        else:
            name = n1

        if name in self.on_ground:
            return False
        self.on_ground.append(name)
        return True
    
    def on(self,args):
        self.counter += 1

        n1 = args["model1"]["name"]
        n2 = args["model2"]["name"]
        if n1 == self.model1:
            name = n2
        else:
            name = n1

        print(f"[{name}] hit ground {self.counter}/3")
        print(f"[SCORE] Hit ground -1")

class PickupFast(TimerConditional):

    def on_timeout(self):
        print("[SCORE] Timeout: -2")

# 
c1 = GroundCheck()
c2 = PickupFast(c1,16)

