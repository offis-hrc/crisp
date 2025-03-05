import json
import numpy as np

FROM = "hand_right.json"
TO = "hand_right.xml"

INDEX = 0

TOP = """
<mujoco model="humanoid">
  <!-- Worldbody -->
  <worldbody>

"""

#   </equality>
BOTTOM ="""
    </equality>
</mujoco>
"""

text = TOP

def get_pose(bone):
    px = bone["position"]["x"]
    py = bone["position"]["y"]
    pz = bone["position"]["z"]
    qx = bone["orientation"]["x"]
    qy = bone["orientation"]["y"]
    qz = bone["orientation"]["z"]
    qw = bone["orientation"]["w"]
    pos = f"{px:.2f} {py:.2f} {pz:.2f}"
    quat = f"{qw:.2f} {qx:.2f} {qy:.2f} {qz:.2f}"
    return pos,quat, np.array([px,py,pz])

def make_mocap(bone):

    name = bone["name"]
    site_name = "vrsim_0_mocap_site" + name.split("mocap")[-1]

    pos,quat,_ = get_pose(bone)

    s = f"""
    <body name="{name}" mocap="true" pos="{pos}" quat="{quat}">
        <site name="{site_name}"/>
        <geom type="sphere" size="0.005" rgba="0 1 0 0.5" contype="0" conaffinity="0"/>
    </body>
    """
    return s


with open(FROM, "r") as f:
    data = json.load(f)

for n,bone in enumerate(data["rest"]["bones"]):
    # print(n, bone["name"])
    text += "\n"
    text += make_mocap(bone)

# Palm & Wrist
wrist = data["rest"]["bones"][0]
# palm = data["rest"]["bones"][-1]
wrist_name = "vrsim_0" + wrist["name"].split("mocap")[-1]
# palm_name = "vrsim_0" + palm["name"].split("mocap")[-1]
wrist_site = "vrsim_0_site" + wrist["name"].split("mocap")[-1]
# palm_site = "vrsim_0_palm" + palm["name"].split("mocap")[-1]
wpos,wquat,_ = get_pose(wrist)
# ppos,pquat = get_pose(palm)
# <body name="hand">
#     <freejoint/>
PART = f"""
    <body name="{wrist_name}" pos="{wpos}" quat="{wquat}">
        <freejoint/>
        <site name="{wrist_site}"/>
        <geom type="box" size="0.018 0.022 0.028" pos="0 0.015 0" rgba="0 0 1 0.7" contype="0" conaffinity="1"/>
    </body>
"""
    # <body name="{palm_name}" pos="{ppos}" quat="{pquat}">
    #   <site name="{palm_site}"/>
    #   <geom type="box" size="0.01 0.01 0.01" rgba="1 0 0 0.7" contype="0" conaffinity="1"/>
    # </body>

text += PART

for finger in range(5):
    add_one = finger > 0
    for index in range(3 + add_one):
        indent = "    " * index
        
        
        prev_bone = data["rest"]["bones"][(finger*5)+index - 1  - add_one]
        bone = data["rest"]["bones"][finger*5+index +1 - add_one]
        next_bone = data["rest"]["bones"][finger*5+index + 2  - add_one]

        name = "vrsim_0" + bone["name"].split("mocap")[-1]
        site_name = "vrsim_0_site" + bone["name"].split("mocap")[-1]

        pos,quat,thisb = get_pose(bone)
        _,_,nextb = get_pose(next_bone)

        t = np.linalg.norm(nextb - thisb)
        # to =  to_arr - pos_arr

        # print(name," -> ", "vrsim_0" + next_bone["name"].split("mocap")[-1], " = " , t)

            # <body pos="0 0 0" quat="0.7071068 0.7071068 0 0">
            # </body>
        s = f"""
    <body name="{name}" pos="{pos}" quat="{quat}">
        <freejoint/>
        <site name="{site_name}"/>
        <geom type="capsule"  quat="0.7071068 0.7071068 0 0" size="0.01 {t/2}" pos="0 {(t/2)} 0" rgba="0 0 1 0.7" contype="0" conaffinity="0"/>
    </body>"""
            # <geom type="sphere" size="0.01" rgba="1 0 0 0.5" contype="0" conaffinity="0"/>
        # text += "\n"
        text += s
    # if add_one:
    #     text += """
    #                 </body>
    #             </body>
    #         </body>
    #     </body>
    # """
    # else:
    #     text += """
    #             </body>
    #         </body>
    #     </body>
    # """
# text += "     </body>"


text += "\n"
text += "    </worldbody>"
text += "\n"
text += "    <equality>"
text += "\n"

for bone in data["rest"]["bones"][:-2]:
    if bone["name"].split("_")[-2] == "Tip":
        continue
    weld_name = "vrsim_0_weld" + bone["name"].split("mocap")[-1]
    mocap_site_name = "vrsim_0_mocap_site" + bone["name"].split("mocap")[-1]
    body_site_name = "vrsim_0_site" + bone["name"].split("mocap")[-1]
    # print(weld_name)
    text+= f'  <weld name="{weld_name}" site1="{mocap_site_name}" site2="{body_site_name}" torquescale="100"/>\n'

text += BOTTOM

with open(TO, "w") as f:
    f.write(text)