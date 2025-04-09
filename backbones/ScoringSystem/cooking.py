from pprint import pprint
from EventManager import EventManager
from System import * 
import numpy as np

class PotOnStove(PositionConditional):

    stove = np.array([1.30,0.53,1.14])

    onstove = False

    def precond(self, args):
        pos = np.array([args["position"]["x"],args["position"]["y"],args["position"]["z"]])
        dist = np.linalg.norm(self.stove - pos)
        if dist < 0.04:
            self.onstove = True
        else:
            self.onstove = False
        return self.onstove
    

    once = False
    def on(self,args):
        if not self.once:
            print("Stove on Pot")
            self.once = True


class BurntTimer(TimerConditional):

    def on(self):
        if self.conditional.onstove == False:
            return
        now = time.time()
        print("Upps its burnt now: ", now-self.startat)


class VegtableInPot(CollisionConditional):
    
    def __init__(self,model=None):
        super().__init__("Pot::Kitchen_Pot_Pot::geom_Kitchen_Pot_In_Pot",model)
        # print("=======================")
        # print("Looking for")
        # print("\t", self.model1)
        # print("\t", self.model2)
        # print("=======================")
    
    in_pot = []
    counter = 0

    def precond(self, args):

        n1 = args["model1"]["name"]
        n2 = args["model2"]["name"]
        if n1 == self.model1:
            name : str = n2
        else:
            name : str = n1

        if not name.startswith("carrot"):
            return False
        
        if name in self.in_pot:
            return False
        self.in_pot.append(name)
        return True
    
    def on(self,args):
        self.counter += 1

        n1 = args["model1"]["name"]
        n2 = args["model2"]["name"]
        if n1 == self.model1:
            name = n2
        else:
            name = n1

        print(f"[{name}] in Pot {self.counter}/3")
        print(f"[SCORE] in Pot +1")

c1 = PotOnStove("Pot")
c2 = BurntTimer(c1,10)
c3 = VegtableInPot()
# c4 = CarrotInPot(
#     "Carrot2::Vegtable_Carrot2_Carrot::Vegtable_Carrot2_collision::Vegtable_Carrot2_collision_geom_0"
# )
# c5 = CarrotInPot(
#     "Carrot3::Vegtable_Carrot3_Carrot::Vegtable_Carrot3_collision::Vegtable_Carrot3_collision_geom_0"
# )
# c6 = CarrotInPot(
#     "Carrot4::Vegtable_Carrot4_Carrot::Vegtable_Carrot4_collision::Vegtable_Carrot4_collision_geom_0"
# )

# once = True
# def echo(msg):
#     global once
#     if once:
#         def _recurse_print(model,depth):
#             print(" "*depth,model["name"])
#             for m in model["models"]:
#                 _recurse_print(m,depth+1)
            
#         for model in msg["models"]:
#             _recurse_print(model,0)
#         once = False

# EventManager.subscribe("Scene/Get", echo, True)