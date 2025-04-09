import time
import threading
from EventManager import EventManager
# from typing import TypeAlias
from pprint import pprint
import json
class Signals:
    _signals = {}

    @staticmethod
    def on(name, cb):
        if name in Signals._signals:
            Signals._signals[name].append(cb)
        else:
            Signals._signals[name] = [cb]

    @staticmethod
    def emit(name, args = None):
        if name not in Signals._signals:
            return
        print(f"[{time.time():4.4f}] Event: {name}")
        for cb in Signals._signal._events[name]:
            if args:
                cb(args)
            else:
                cb()

# class Score:

#     def 

class Conditional:

    name = ""
    _on_callbacks = []

    def __init__(self):
        self._on_callbacks.append(self.on)

    def precond(self,args):
        return True

    def _call(self,args):
        for func in self._on_callbacks:
            func(args)

    def on(self,args):
        pass


class CollisionConditional(Conditional):
    
    model1 = None
    model2 = None
    
    def __init__(self, model1, model2 = None):
        super().__init__()
        if model1 == None:
            print("CollisionConditional requires at least model1")
        self.model1 = model1
        self.model2 = model2
        self.name = f"Collision [{self.model1}]-[{self.model2}]"
        _cm.register(self)
        # EventManager.subscribe("Collision/Get", self._cb, True)
    
    def _condition(self,n1,n2):
            if self.model2 == None and (self.model1 == n1 or self.model1 == n2):
                return True
            if self.model1 == n1 and self.model2 == n2:
                return True
            if self.model1 == n2 and self.model2 == n1:
                return True
            return False


class PositionConditional(Conditional):
    
    model = ""

    def __init__(self,model):
        super().__init__()
        self.model = model
        _pm.register(self)

    # def precond(self, args):
    #     return True

    # def on(self,args):
    #     pprint(args)

class TimerConditional(Conditional):

    _cond = None
    _ts = []
    timeout = 0
    startat = []
    def __init__(self,conditonal,timeout=0):
        super().__init__()
        self.conditional = conditonal
        self.timeout = timeout
        # print("Timer on: ", self._cond, "->", timeout)
        if self._cond == None:
            self.start()
        else:
            self.conditional._on_callbacks.append(self._on_cond)

    def _on_cond(self,args):
        self.start()

    def _cb(self,index = 0):
        self.on_timeout()

    def start(self):
        # print(f"Timer [{len(self._ts)}] Started")
        self._ts.append(threading.Timer(self.timeout,self._cb,[len(self._ts)]))
        self.startat.append(time.time())
        self._ts[-1].start()
        
    def on_timeout(self):
        pass
        # print("Old on Timeout")


# class BinaryConditional(Conditional):



class ConditionalManager:

    conditionals = []

    def register(self,conditional : Conditional):
        self.registerd(conditional)
        self.conditionals.append(conditional)

    # === Virtual Functions === #
    def registerd(self,conditional : Conditional):
        pass
    
class CollisionConditionalManager(ConditionalManager):

    _collisionMap = {}
    

    def __init__(self):
        super().__init__()
        EventManager.subscribe("Collision/Get", self._cb, True)

    def registerd(self, conditional):
        print("Register conditional: ", conditional.name)
        if not conditional.model1 in self._collisionMap:
            self._collisionMap[conditional.model1] = []
        self._collisionMap[conditional.model1].append(conditional)

        if not conditional.model2 in self._collisionMap:
            self._collisionMap[conditional.model2] = []
        self._collisionMap[conditional.model2].append(conditional)

        # if not conditional.model2 in self._collisionMap2:
        #     self._collisionMap2[conditional.model2] = []
        # self._collisionMap2[conditional.model2].append(conditional)

        # pprint(self._collisionMap)
        # pprint(self._collisionMap2)


    def _cb(self, smessage):
        message = json.loads(smessage)
        for collision in message["collision"]:
            n1 :str = collision["model1"]["name"]
            n2 :str = collision["model2"]["name"]
            # print("\t", n1, " <-> ", n2)

            # if n1.startswith("Pot"):
            #     print("\t",n1,"->", n2)
            #     # pprint(collision)
            # elif n2.startswith("Pot"):
            #     print("\t",n2,"->", n1)
            #     # pprint(collision)

            if n1 in self._collisionMap:
                for cond in self._collisionMap[n1]:
                    if cond._condition(n1,n2) and cond.precond(collision):
                        cond._call(collision)
            if n2 in self._collisionMap:
                for cond in self._collisionMap[n2]:
                    if cond._condition(n1,n2) and cond.precond(collision):
                        cond._call(collision)



class PositionConditionalManager(ConditionalManager):

    _trackerMap = {}

    def __init__(self):
        super().__init__()
        EventManager.subscribe("PoseArray/Get", self._cb, True)

    def registerd(self, conditional):
        if not conditional.model in self._trackerMap:
            self._trackerMap[conditional.model] = []
        self._trackerMap[conditional.model].append(conditional)


    def _cb(self,smessage):
        message = json.loads(smessage)
        for pose in message["poses"]:
            # print(pose["name"])
            if pose["name"] in self._trackerMap:
                for cond in self._trackerMap[pose["name"]]:
                    if cond.precond(pose):
                        # print("Found: ", pose["name"])
                        cond._call(pose)


_cm = CollisionConditionalManager()
_pm = PositionConditionalManager()