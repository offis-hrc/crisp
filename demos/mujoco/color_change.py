import time

import mujoco
import mujoco.viewer
import json
import numpy as np

m = mujoco.MjModel.from_xml_path('handarbeitsplatz.xml')
d = mujoco.MjData(m)


class Entity:
    name = ""
    id = 0
    material = -1
    def get_rgba(self):
        if self.material == -1:
            return m.geom_rgba[self.id]
        else:
            return m.mat_rgba[self.material]

    def set_rgba(self,rgba):
        if self.material == -1:
            m.geom_rgba[self.id] = rgba
        else:
            m.mat_rgba[self.material] = rgba
            m.geom_rgba[self.id] = rgba

cube1 = Entity()
cube2 = Entity()

for id in range(m.ngeom):
  name = mujoco.mj_id2name(m,5,id)
  if name == "cube_geom":
    cube1.name = "cube_geom"
    cube1.id = id
    cube1.material = m.geom_matid[id]

  if name == "cube_geom2":
    cube2.name = "cube_geom2"
    cube2.id = id
    cube2.material = m.geom_matid[id]

# cube1.rgba(np.array([0,0,1,1]))

# print(name, m.geom_rgba[id])

# exit()
# print(keys)
PERIOD = 1/9
last_t = time.time()


with mujoco.viewer.launch_passive(m, d) as viewer:
  try:
    while True:
      step_start = time.time()

      # mj_step can be replaced with code that also evaluates
      # a policy and applies a control signal before stepping the physics.
      mujoco.mj_step(m, d)
      # print(step_start - last_t)
      if step_start - last_t > PERIOD:
        last_t = time.time()          
        rgba1 = cube1.get_rgba()
        rgba1[3] -= 0.03
        rgba1 = np.clip(rgba1,0,1)
        cube1.set_rgba(rgba1)

        rgba2 = cube2.get_rgba()
        rgba2[1] -= 0.03
        rgba2 = np.clip(rgba2,0,1)
        cube2.set_rgba(rgba2)


      # Example modification of a viewer option: toggle contact points every two seconds.
      with viewer.lock():
        viewer.opt.flags[mujoco.mjtVisFlag.mjVIS_CONTACTPOINT] = int(d.time % 2)


      # Pick up changes to the physics state, apply perturbations, update options from GUI.
      viewer.sync()

      # Rudimentary time keeping, will drift relative to wall clock.
      time_until_next_step = m.opt.timestep - (time.time() - step_start)
      if time_until_next_step > 0:
        time.sleep(time_until_next_step)

  except KeyboardInterrupt:
    print("End")
