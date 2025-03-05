import time

import mujoco
import mujoco.viewer
import json
import numpy as np

m = mujoco.MjModel.from_xml_path('test.xml')
d = mujoco.MjData(m)

with open("hand_right.json", "r") as f:
  data = json.load(f)

keys = []
for bone in data["rest"]["bones"]:
  keys.append(bone["name"])
  # px = bone["position"]["x"]
  # py = bone["position"]["y"]
  # pz = bone["position"]["z"]
  # qx = bone["orientation"]["x"]
  # qy = bone["orientation"]["y"]
  # qz = bone["orientation"]["z"]
  # qw = bone["orientation"]["w"]
  # print(bone["name"])
  # print(f"{px:.2f} , {py:.2f} , {pz:.2f}")
  # print(f"{qw:.2f} , {qx:.2f} , {qy:.2f} , {qz:.2f}")
  # print("-----------------")

mocap_ids = {}
for i in range(m.nbody):
  name = mujoco.mj_id2name(m,1,i)
  if not name in keys:
    continue
  mocap_ids[name] = m.body_mocapid[i]

# print(keys)
PERIOD = 1/9
last_t = time.time()
start_index = 245
direction = 1
end_index = 295#len(data["poses"])
index = start_index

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

        pose = data["poses"][index]
        for bone in pose["bones"]:
          # keys.append(bone["name"])
          if not bone["name"] in mocap_ids:
            continue 
          mocapid = mocap_ids[bone["name"]]
          p = np.array([bone["position"]["x"],bone["position"]["y"],bone["position"]["z"]])
          q = np.array([bone["orientation"]["w"],bone["orientation"]["x"],bone["orientation"]["y"],bone["orientation"]["z"]])
          
          d.mocap_pos[mocapid,:] = p
          d.mocap_quat[mocapid,:] = q
        #   print(bone["name"])
        # print(index)
        if index >= end_index-1:
          direction = -1
        elif index <= start_index:
          direction = +1
        index += direction
          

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
