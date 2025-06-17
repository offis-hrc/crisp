import time

import mujoco
import mujoco.viewer


class ContactTracker():

    steps = 200
    count = 0
    contacts = []
    _prev = []

    debug_c = 0

    def getGeomName(self,m,d):
        pass

    def gather(self,d):

        self.count += 1

        for i in range(d.ncon):
           
            c = d.contact[i]

            if (c.geom1 == -1 or c.geom2 == -1):
               continue

            geom1 = max(c.geom1, c.geom2)
            geom2 = min(c.geom1, c.geom2)

            p = (geom1,geom2)
            if p not in self.contacts:
               self.contacts.append(p)

        # if len(self.contacts) > 0 and len(self.contacts) == len(self._prev):
        #     print(self.count , " : ", self.contacts, self._prev)

        if self.count >= self.steps:
            self.count = 0
        
            started = []
            updated = []
            endend = []
            mask = [False] * len(self._prev)

            # print(self.contacts, self._prev)

            for i in range(len(self.contacts)):
                try:
                    index = self._prev.index(self.contacts[i])
                
                    updated.append(self.contacts[i])
                    mask[index] = True
                except:
                    started.append(self.contacts[i])

            for i,found in enumerate(mask):
                if not found:
                    endend.append(self._prev[i])
                    

            if len(started) > 0:
                print(f"Started {self.debug_c} - {(self.debug_c + len(started))}", started)
                self.debug_c += len(started)

            if len(endend) > 0:
                print(f"Endend {self.debug_c} - {(self.debug_c + len(endend))}", endend)
                self.debug_c += len(endend)


            self._prev = self.contacts.copy()
            self.contacts.clear()

    def report_contacts(self,m, d):

        contacts = []
        started = []
        updated = []
        endend = []
        mask = [False] * len(self._prev)

        for i in range(d.ncon):
           
            c = d.contact[i]

            if (c.geom1 == -1 or c.geom2 == -1):
               continue

            geom1 = max(c.geom1, c.geom2)
            geom2 = min(c.geom1, c.geom2)

            p = (geom1,geom2)
            if p not in contacts:
               contacts.append(p)

        for i in range(len(contacts)):
            try:
                index = self._prev.index(contacts[i])
            
                updated.append(contacts[i])
                mask[index] = True
            except:
                started.append(contacts[i])

        for i,found in enumerate(mask):
            if not found:
                endend.append(self._prev[i])
                

        if len(started) > 0:
            print("Started ", started)

        if len(endend) > 0:
            print("Ended ", endend)

        self._prev = contacts


m = mujoco.MjModel.from_xml_path('test.xml')
d = mujoco.MjData(m)
tracker = ContactTracker()

with mujoco.viewer.launch_passive(m, d) as viewer:
  # Close the viewer automatically after 30 wall-seconds.
  while viewer.is_running():
    step_start = time.time()
    # mj_step can be replaced with code that also evaluates
    # a policy and applies a control signal before stepping the physics.
    mujoco.mj_step(m, d)
    viewer.sync()

    tracker.gather(d)

    # print("step")

    # Rudimentary time keeping, will drift relative to wall clock.
    # time_until_next_step = m.opt.timestep - (time.time() - step_start)
    # if time_until_next_step > 0:
    #   time.sleep(time_until_next_step)