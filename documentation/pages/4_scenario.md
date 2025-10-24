\page scenario Example Scenario
\ingroup documentation
[Table of Content](@ref index)
# Example Scenario

This scenario demonstrates a **cooperative kitchen environment**, where a human and a robot work together to **cook a stew and set a table** within a time constraint.

The cooking process currently involves **two ingredients**: carrots and mushrooms.  

- **Mushrooms** must be seared first, then combined with the carrots in the pot.  
- The duo must manage timing carefully:
  - Mushrooms should be seared for **optimal time** (1–1.5 minutes) to avoid burning.  
  - The stew must simmer for a **minimum duration** before plating; longer cooking yields a higher score.  

Simultaneously, the table must be set with **4 bowls** and the pot of stew.

The faster the task is completed, the better the score.

## Task Steps

1. **Cooking the Stew**
    1. Sear mushrooms for 1 minute (burned after 1.5 minutes).  
    2. Combine mushrooms and carrots in the pot.  
    3. Let the stew simmer for at least 1 minute before plating.

2. **Setting the Table**
    1. Place 4 plated bowls on each of the 4 mats.

3. **Plating**
    1. Bring the pot to the center of the table.

4. **Finished**
    - Time stops once the stew and all plates are on the table.

## Scoring

- **Carrots added to pot:** 10 points each  
- **Mushrooms added to pot:**
  - 10 points if seared < 1 minute  
  - 20 points if seared between 1–1.5 minutes  
  - 5 points if seared > 1.5 minutes  
- **Stew simmering:**  
  - 5 points for minimum 1 minute  
  - +1 point for every additional 30 seconds  
- **Plates on table:** 3 points each  
- **Time penalty:** -2 points every 30 seconds


# Demos

A **MuJoCo demo world** is implemented according to the scenario above. It can be run:

- **Standalone**  
- **Integrated with ROS2 Humble**  

The ROS2 environment uses:  
- [Franka FR3 robot](https://github.com/google-deepmind/mujoco_menagerie/tree/main/franka_fr3)  
- [Google Robot](https://github.com/google-deepmind/mujoco_menagerie/tree/main/google_robot)  

The demos are packaged via **Docker Compose**, which includes:  

- Crsip bridge container  
- Nginx server (Windows)  
- Demo container

**Crisp Bridge**

ensure the all subdirectories are pulled
```bash
git submodule update --init --recursive
```

building all relevant container  
```bash
docker compose up
```

running crisp from its container
```bash
docker exec -it crisp bash
cmake -Bbuild
cd build
make -j12
./Crisp
```


**Demo World only**
The demo world is implemented as the standalone 'mujoco-container' in docker compose. It uses a python-3.10 environment. In the python run.py the single user or multi user world can be selected. The multi user world supports three concurent participants.

```bash
docker compose up
docker exec -it mujoco bash

# docker compose is set up with volumes, if a previous plugin/build directory exists it needs to be deleted first
rm -d -r build

cmake -B plugin/build
cmake --build plugin/build
cd demo
python run.py
```


**Ros2 Environment**

Ros2 and MuJoCo are integrated with the [mujoco_ros2_control](https://github.com/moveit/mujoco_ros2_control/tree/main) package, this does not support MuJoCo plugins as of yet. For this reason a custom fork is used and the plugin files need to be manually copied to the colcon install directory.  
The MuJoCo world currently has phyiscs objects for one user, but this can be adjusted in the `demos/Ros2-MuJoCo-Docker/combined/src/mujoco/worlds/google_robot_scene.xml` or `demos/Ros2-MuJoCo-Docker/combined/src/mujoco/worlds/panda_robot_scene.xml` world files. When adjusting the world files `colcon build` needs to be called again.

```bash
docker compose up
docker exec -it mujoco-ros bash
```

building the plugin
```bash
# docker compose is set up with volumes, if a previous plugin/build directory exists it needs to be deleted first
cd plugin
rm -d -r build
cmake -Bbuild 
cmake --build build -j12
cd ..
```

building the colcon environment
```bash
cd ros
colcon build
mkdir /root/workdir/ros/install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin
cp /root/workdir/plugin/build/libMJVRSimPlugin.so /root/workdir/ros/install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin/libMJVRSimPlugin.so
source install/setup.bash
```

launching the desired robot
```bash
# Panda Robot
ros2 launch interactive_marker panda_robot.launch.py
# or Google Robot
ros2 launch interactive_marker google_robot.launch.py
```

connecting with the crisp bridge might take a bit longer for the ros environment

### Behavior Tree
A demo behavior tree controller is implemented in the ros-controller docker, it is only a simple demo on how the robots could be controlled

```bash
cd root/workdir
apt update -y && apt upgrade -y
source /opt/ros/humble/setup.bash
apt-get install libboost-all-dev -y
rosdep fix-permissions
rosdep update
rosdep install --from-paths src --ignore-src -y
```

```bash
source install/setup.bash
ros2 launch robot_controller bt_controller.launch.py
```

in another cmd
```bash
source install/setup.bash

# for panda
ros2 run robot_controller panda_controller

#for google robot
ros2 run robot_controller google_controller
```