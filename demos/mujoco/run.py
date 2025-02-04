import mujoco
# import mujoco_viewer
import pathlib

import shutil
import subprocess
import sys

VISUALIZE = True

root = pathlib.Path(__file__).absolute().parent
print(root)
plugin_build = root / "plugin/build/libMJVRSimPlugin.so"  # Replace with the actual source path
plugin_dest = [
    "/usr/local/lib/python3.10/site-packages/mujoco/plugin/libMJVRSimPlugin.so",
    ]
for p in plugin_dest:
    try:
        # Copy the file from path_a to path_b, overwriting if it exists
        shutil.copyfile(plugin_build, p)
        print(f"Copied {plugin_build} to {p}")
    except Exception as e:
        print(f"Error copying file: {e}")
        # exit(1)


# if VISUALIZE:
try:
    python_executable = sys.executable  # Gets the current Python interpreter path
    subprocess.run([python_executable, "-m", "mujoco.viewer", "-mjcf=handarbeitsplatz.xml"], check=True)
except FileNotFoundError:
    print("MuJoCo viewer not found. Ensure MuJoCo is installed and accessible.")
except subprocess.CalledProcessError as e:
    print(f"MuJoCo viewer exited with an error: {e}")
# else:

    
#     model = mujoco.MjModel.from_xml_path("world.xml")
#     data = mujoco.MjData(model)

#     # # create the viewer object
#     # # viewer = mujoco_viewer.MujocoViewer(model, data)

#     try:
#         while True:
#             mujoco.mj_step(model, data)
#     except KeyboardInterrupt as e:
#         print("Breakin")
