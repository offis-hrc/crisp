from pprint import pprint
from System import *
import numpy as np

class CarrotInPot(PositionCheck):
    
    inPot = False
    
    def __init__(self, num):
        super().__init__("Carrot"+str(num), "Pot")
    
    def potential(self, pose1, pose2=None):
        dist = np.linalg.norm(pose1-pose2)
        val = dist <= 0.13
        if dist >= 0.2 and self.inPot:
            print(self.model1,"Out of Pot")
            self.inPot = False
        return val
    
    def on(self,pose1,pose2=None):
        if not self.inPot:
            print(self.model1," in Pot")
            self.inPot = True
            score(f"InPot [{self.model1}]" , 5)

class PotOnStove(PositionCheck):

    onStove = False
    stove = np.array([1.30,0.53,1.14])

    def __init__(self):
        super().__init__("Pot")

    def potential(self, pose1, pose2=None):
        dist = np.linalg.norm(pose1-self.stove)
        val = dist < 0.1
        # print("Pot Dist: ", dist)
        if not val and self.onStove:
            # print("Pot off Stove")
            self.onStove = False
            self.off()
        return val
    
    def on(self,pose1,pose2=None):
        if not self.onStove:
            # print("Pot On Stove")
            self.onStove = True

    def off(self):
        pass

class PotCondition():

    class PotStoveTimer(TimerCheck):

        remainingTime = 0
        active = False
        lastScore = 0
        isBurnt = False

        maxPoints = 15
        pointsLeft = 15

        def __init__(self, pot, timeout=16):
            self.pot = pot
            self.remainingTime = timeout
            self.perfectPoint = 5

            super().__init__(timeout)

        def onStart(self):
            self.start_time = time.time()
            self.active = True
            print("Start at ", self.start_time)

        def onEarlyStop(self):
            if not self.active:
                return
            self.active = False
            self.stop_time = time.time()
            delta = self.stop_time - self.start_time
            print(f"Early stop with {delta:.2}")
            print(self.remainingTime , " -- ", delta)
            if delta > self.remainingTime:
                self.setBurned()
            else:
                self.remainingTime -= delta

            if (self.remainingTime < self.timeout*0.2):
                return
            
            points = (self.remainingTime - self.perfectPoint/self.timeout) * self.pointsLeft
            points = min(points,self.maxPoints)
            points = max(points,0)
            if points == 0:
                return
            self.lastScore = points
            # score("Pot on Stove [Perfect]", points)



        def on(self):
            self.setBurned()

        def setBurned(self):
            if self.isBurnt:
                return
            self.isBurnt = True
            # print("POT was on the stove for too long")
            # if self.lastScore != 0:
            #     score("Pot on Stove correction", -self.lastScore)



    def __init__(self, mushrooms):
        self.carrot1 = CarrotInPot(1)
        self.carrot2 = CarrotInPot(2)
        self.carrot3 = CarrotInPot(3)
        self.carrot4 = CarrotInPot(4)
        self.mushrooms = mushrooms
        self.pot = PotOnStove()
        self.potTimer = self.PotStoveTimer(self.pot)
        self.pot.on = self.PotOnStove_on
        self.pot.off = self.PotOnStove_off

    def numInPot(self):
        return self.carrot1.inPot + self.carrot2.inPot + self.carrot3.inPot + self.carrot4.inPot 

    def mushroomsInPot(self):
        num = 0
        for m in self.mushrooms:
            num += m.inPot
        return num 

    def PotOnStove_on(self,pose1=None):
        if not self.pot.onStove:
            print("Pot On Stove override")
            print(f"\tWith \n\t{self.numInPot()}/4 Carrots\n\t{self.mushroomsInPot()}/3 Mushrooms")
            self.pot.onStove = True
            self.potTimer.start()

    def PotOnStove_off(self):
        print("Pot off Stove")
        self.potTimer.stop()
        print(f"\tWith \n\t{self.numInPot()}/4 Carrots\n\t{self.mushroomsInPot()}/3 Mushrooms")

        if self.potTimer.isBurnt:
            score("Stew Burned" , -12)
        else:
            score("Stew cooked", 7)

class FellOnFloor(CollisionCheck):

    onFloor = []
    timer = []

    class onFloorTimer(TimerCheck):
        def __init__(self, timeout, name):
            self.name = name
            print(f"Timer [{name}] started")
            super().__init__(timeout)

        def on(self):
            # print(f"TIMEOUT [{self.name}]")
            try:
                n = self.name.split("::")[0]
            except Exception as e:
                print("Exception ", e)
                n = self.name
            score(f"FellOnFloor Timeout [{n}]" , -5)

    def __init__(self, timeout = 5):
        self.timeout = timeout
        super().__init__("floor")
    
    def precond(self, n1, n2, kwargs={}):
        # print(n1 , " => ", n2 , "\n\t-> ", kwargs["ended"])
        
        if not  n2.startswith("Carrot"):
            return

        if kwargs["ended"]:
            # print(kwargs)
            # print("Just ended TODO find index of n2 and stop timer")
            self.justEnded(n1, n2, kwargs)

        elif n2 not in self.onFloor:
            self.onFloor.append(n2)
            self.timer.append(self.onFloorTimer(self.timeout, n2))
            self.timer[-1].start()

            self.justHit(n1, n2, kwargs)
            

        return False

    def justHit(self, n1, n2, kwargs={}):
        try:
            n = n2.split("::")[0]
        except Exception as e:
            print("Exception ", e)
            n = n2
        score(f"FellOnFloor [{n}]" , 0)

        # print(print(n1 , " => ", n2 , "\n\t-> ", "JUST HIT"))

    # TODO
    def justEnded(self, n1, n2, kwargs={}):
        # print(print(n1 , " => ", n2 , "\n\t-> ", "ENDED"))
        pass

    # def on(self,n1,n2,kwargs):
    #     print("FellOnFloor ", n1, "=>" ,n2)

class PanOnStove(PositionCheck):

    onStove = False
    stove = np.array([1.30,0.53,1.14])

    def __init__(self):
        super().__init__("Pan")

    def potential(self, pose1, pose2=None):
        dist = np.linalg.norm(pose1-self.stove)
        val = dist < 0.1
        # print("Pot Dist: ", dist)
        if not val and self.onStove:
            # print("Pot off Stove")
            self.onStove = False
            self.off()
        return val
    
    def on(self,pose1,pose2=None):
        if not self.onStove:
            print("PAN On Stove")
            self.onStove = True

    def off(self):
        print("PAN off Stove")

class MushroomCondition(PositionCheck):
    
    inPot = False
    timeSpent = 0
    
    def __init__(self, num):
        # self.mushroom = mushroom
        self.model = "Mushroom" + str(num)
        super().__init__(self.model, "Pot")
    
    def potential(self, pose1, pose2=None):
        dist = np.linalg.norm(pose1-pose2)
        val = dist <= 0.13
        if dist >= 0.2 and self.inPot:
            print(self.model1,"Out of Pot")
            self.inPot = False
        return val
    
    def on(self,pose1,pose2=None):
        if not self.inPot:
            print(self.model1," in Pot with time spent ", self.timeSpent)
            self.inPot = True
            score(f"InPot [{self.model1}]" , 5)

class PanCondition():

    class PanStoveTimer(TimerCheck):
        active = False
        timeSpent = 0
        def __init__(self, pan, timeout = 30):
            super().__init__(timeout)
            self.pan = pan
            self.val = 1

        def onStart(self):
            self.start_time = time.time()
            self.active = True
            self.colorThread = threading.Thread(target=self.colorChangeThread)
            self.colorThread.start()
            print("Pan Start at ", self.start_time)

        def colorChangeThread(self):
            
            steps = int(self.timeout / 0.01)
            decrement = (1.0 / steps) * 2
            while (self.active or self.val > 0.5):
                # print(f"-{decrement},-{decrement},-{decrement},1")
                for m in self.pan.mushrooms:
                    outmsg = {
                    "id" : 1,
                    "type" : m.model,
                    "ask" : f"-{decrement},-{decrement},-{decrement},1"
                    }
                    vrsim.send("Scene/Change", outmsg)
                    time.sleep(0.01)
                self.val -= decrement
                if not self.active:
                    print("Breaking because the pan timer is not active anymore")
                    break
            

        def onEarlyStop(self):
            print("early stop")
            self.on_end()

        def on(self):
            print("timeout")
            self.on_end()
            self.isBurned = True
            for m in self.pan.mushrooms:
                outmsg = {
                    "id" : 0,
                    "type" : m.model,
                    "ask" : "0.05,0.05,0.05,1"
                }

                vrsim.send("Scene/Change", outmsg)

        def on_end(self):
            print("On end called")
            if not self.active:
                return
            self.active = False
            # self.colorThread.cancel()
            self.stop_time = time.time()
            delta = self.stop_time - self.start_time
            print(f"Pan stop with {delta}")
            self.timeSpent += delta


    def __init__(self):
        self.mushrooms = [
            MushroomCondition(1),
            MushroomCondition(2),
            MushroomCondition(3)
        ]
        self.panOnStove = PanOnStove()
        self.panOnStove.on = self.OnStove_on
        self.panOnStove.off = self.OnStove_off
        self.panTimer = self.PanStoveTimer(self)
        

    def OnStove_on(self,pose1=None):
        if not self.panOnStove.onStove:
            self.panOnStove.onStove = True
            self.panTimer.start()

    def OnStove_off(self):
        print("Pan off Stove override")
        self.panTimer.stop()

        for mushroom in self.mushrooms:
            mushroom.timeSpent = self.panTimer.timeSpent
            print(mushroom.model , "  ->  ", mushroom.timeSpent)
        
        if self.panTimer.timeSpent > self.panTimer.timeout:
            score(f"Mushrooms burned" , -7)
        else:
            score(f"Mushrooms cooked" , 5)

    def numInPot(self):
        num = 0
        for m in self.mushrooms:
            num += m.inPot
        return num 

        # print(f"\tWith {self.numInPot()}/4 Carrots")


panCondition = PanCondition()
condition = PotCondition(panCondition.mushrooms)
# TODO Collision (probably mujoco side)
c6 = FellOnFloor()
# def echo(msg):

#     print("==== 2 I am in Python ====")
#     # pprint(msg)

# vrsim.subscribe("Scene/Get", echo)
# c1 = CarrotInPot(1)
# c2 = CarrotInPot(2)
# c3 = CarrotInPot(3)
# c4 = CarrotInPot(4)
# c5 = PotOnStove()