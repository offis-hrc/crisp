# import os
# os.environ["QT_API"] = "pyside2"
# import matplotlib
# matplotlib.use('Qt5Agg')  # Compatible with PySide2
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
from matplotlib.animation import FFMpegWriter
import numpy as np
from EventManager import *
from time import time
# plt.ion()

# Create the figure and 3D axes
# fig = plt.figure()
# ax = fig.add_subplot(111, projection='3d')
# plot_shown = False  # This is important when embedding

# # Dictionary to hold scatter plot points by object name
scatter_objects = {}

start = time()

def render_video(scatter_objects, output_file="output.mp4", hz=60):
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')

    # Get the number of frames based on the longest trajectory
    max_frames = max(len(poses) for poses in scatter_objects.values())
    writer = FFMpegWriter(fps=hz, metadata=dict(artist='callback recorder'), bitrate=1800)
    
    print("Start rendering")

    with writer.saving(fig, output_file, dpi=100):
        for i in range(max_frames):
            ax.clear()
            for name, trajectory in scatter_objects.items():
                if i < len(trajectory):
                    x, y, z = trajectory[i]
                    ax.scatter(x, y, z, label=name)
                    # optional: show full trail up to this point
                    trail = np.array(trajectory[:i+1])
                    ax.plot(trail[:, 0], trail[:, 1], trail[:, 2], alpha=0.3)

            # ax.legend(loc='upper right')
            ax.set_title(f"Frame {i}")
            ax.set_xlim(-1, 1)  # adjust based on expected data range
            ax.set_ylim(-1, 1)
            ax.set_zlim(-1, 1)
            writer.grab_frame()
            print(i)

    print(f"Video saved to: {output_file}")

def _cb(msgs):
    global scatter_objects, plot_shown

    new_labels_added = False
    for msg in msgs["poses"]:
        name :str = msg['name']
        if name.startswith("vrsim"):
            continue
        pos = msg['position']
        x, y, z = pos['x'], pos['y'], pos['z']
        if not name in scatter_objects:
            scatter_objects[name] = []
        scatter_objects[name].append([x,y,z])
        
        # if name in scatter_objects:
            # scatter = scatter_objects[name]
        #     scatter._offsets3d = ([x], [y], [z])
        # else:
        #     scatter = ax.scatter([x], [y], [z], label=name)
        #     scatter_objects[name] = scatter
        #     new_labels_added = True
    print("Now: " , time()-start)
    if time()-start > 34.3:
        render_video(scatter_objects)

    # if new_labels_added:
    #     ax.legend()
    # ax.relim()
    # ax.autoscale_view()

    # if not plot_shown:
    #     plt.show(block=False)
    #     plot_shown = True

    # plt.draw()
    # plt.pause(0.01)  # Pause to allow plot update


# print("=======================")
# print("IM STARTED")
EventManager.subscribe("PoseArray/Get",_cb,True)
# EventManager.subscribe("Hand/Set",echo)
# EventManager.subscribe("Hand/Left/Get",echo,True)

# while True:
#     time.sleep(1)
#     print("Hello")
    # print(SceneGraph.tree())
