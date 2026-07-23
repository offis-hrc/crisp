# CRISP - Collaborative Robotics and Interactive Simulation Platform

Local exchange and interaction is essential to competitions in robotics. However, hosting such competitions also involves a great deal of organisational work. In addition to the long journeys to the venue, any necessary hardware must either be provided or brought along. The CRISP project's targeted delivery platform reduces the costs and hurdles for participating in a robotics competition, since it relies on simulated robots that can be virtually interacted with from a distance. The feeling of presence is conveyed by the virtual reality used.

The goal of the project is to develop an interactive and immersive competitive environment for performing tasks in the field of human-robot interaction. The environment is based on a physics simulation so that the interactions with the robot that are carried out virtually are modelled on reality. Through a multi-user integration, it should be possible to experience the competitions in real time and with a sense of immersion.

![CRISP - Kitchen Demo Scenario](documentation/pages/assets/MuJoCo-Google-Robot.png)

The platform uses ROS2 for robotics applications, MuJoCo for underlying physics simulation and a VR client for user interaction. A central high-performance computer from the competition operator ensures smooth operation and connectivity for multiple users.

## Citation
Stratmann, T. C., Lödige, M., Kowalski, C.& Nguyen, G. (2025). CRISP - Collaborative Robotics and Interactive Simulation Platform [Computer software]. Zenodo. https://doi.org/10.5281/zenodo.17651751

## Change of Architecture
This branch changes the signaling endpoint (using rocket previously) to a pure virtual function setup  

![Architecture](documentation/pages/assets/NewArchitecture.png)

Each backbone has a set of virtual function that are named after the endpoint ("/" replaced with "_", Pose/Set is the function receive_Pose\_Set())

## Running Step by Step
1. install docker
2. run docker compose
3. build crisp
4. build MuJoCo demo
5. test connection establishment
6. install Godot 4.4 and import Godot project
7. Test MuJoCo demo world with Godot interaction
8. run on VR-Headset through Godot 

This project provides a structured bridge between various simulation environments and virtual reality environments. The goal is to provide a unified interface on both sides, creating a cohesive way to simulate human-robot interaction.

## Supported Interfaces

**Physics Engine**
- [Gazebo-Classic](https://classic.gazebosim.org/)
- [GZ-Sim](https://gazebosim.org/docs/latest/getstarted/)
    - Version : Harmonic
    - currently not fully implemented
- [MuJoCo](https://mujoco.readthedocs.io/en/stable/overview.html)
    - Version : 3.3.2 

**Virtual Reality**
- Godot VR Export
    - Version : 4.4.1

## Installation

By default, CMake will install each backbone that can be built in the current environment. But an individual installation can be made by specifying each backbone to be installed separately. Available are:
- `-DBUILD_GAZEBO_CLASSIC`
- `-DBUILD_MUJOCO`
- `-DBUILD_GZ_SIM`
- `-DBUILD_PYTHON`
- `-DBUILD_RECORDER`
Multiple physics engine interfaces can be installed at the same time, but only one can run concurrently.

```bash
git submodule update --init --recursive
cmake -Bbuild
cmake --build build -j12
```

## Running
The following command line arguments can be used:
- `-e`, `--engine`
    - string corresponding to the physics engine ("mujoco","gazeboclassic" or "gzsim"), default is "mujoco"
- `-p`, `--port`
    - specify the port the client facing Websocket is hosted on, default 8000
- `-r`, `--root-path`
    - (repeatable) specify a root path where other systems (python interpreter, finding recorded message files)
- `-s`,`--python-script`
    - (repeatable) specify a python script to execute

## Documentation

The documentation is build with Doxygen:
```bash
cd documentation
doxygen
```

## Docker support

For windows based systems the nginx server needs to be enabled in the docker compose file to facilitate the communication between a VR-Headset and the crisp docker. On Linux based systems `network_mode: 'host'` can be used instead.  
Furthermore, the environment settings for the containers utilizing the display need to be changed for Windows and Linux.

**Windows**
```yaml
    environment:
      - 'DISPLAY=:0'
      - 'QT_X11_NO_MITSHM=1'
      - 'XDG_RUNTIME_DIR=/mnt/wslg/runtime-dir'
      - 'PULSE_SERVER=/mnt/wslg/PulseServer'
      - 'WAYLAND_DISPLAY=wayland-0'
    volumes:
      - /run/desktop/mnt/host/wslg/.X11-unix:/tmp/.X11-unix
      - /run/desktop/mnt/host/wslg:/mnt/wslg'
```
**Linux**
```yaml
    environment:
      - 'DISPLAY=$DISPLAY'
      - 'QT_X11_NO_MITSHM=1'

    volumes: 
      - '/tmp/.X11-unix:/tmp/.X11-unix'
```
and `xhost local:root` needs to be called in the cmd before going into the docker image


### Run Demo

```bash
docker compose up
```

```bash
docker exec -it crisp bash
cmake -Bbuild
cd build
make -j12
./Crisp
```


### Build and run standalone MuJoCo demo

```bash
docker exec -it mujoco bash
cmake -B plugin/build
cmake --build plugin/build
cd demo
python run.py
```


### Building the mujoco-ros demo

```bash
#on linux
xhost +

docker exec -it mujoco-ros bash
```

Currently building the mujoco plugin as a ros package is a work in progress, thus it needs to be manulay build and copied into the colcon build directory.
The docker uses a custom implementation of [mujoco_ros2_control](https://github.com/moveit/mujoco_ros2_control/tree/main) that adds plugin loading to load the Crisp-Mujoco plugin.

building the plugin
```bash
# docker compose is set up with volumes, if a previous plugin/build directory exists it needs to be deleted first
cd plugin
rm -d -r build
cmake -Bbuild 
cmake --build build -j12
cd ..
```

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

A demo behavior tree controller is implemented in the ros-controller docker, it is only a simple demo on how the robots could be controlled

```bash
cd root/workdir
apt update -y && apt upgrade -y
rosdep fix-permissions
rosdep update
rosdep install --from-paths src --ignore-src -y
source /opt/ros/humble/setup.bash
colcon build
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
