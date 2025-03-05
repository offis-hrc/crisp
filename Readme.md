# Installation

git submodule update --init --recursive

# Error
 Xinerama headers not found; install libxinerama development package

# Build in ros-mujoco-franka

```bash
colcon build --packages-ignore MJVRSimPlugin
mkdir /root/workdir/install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin
cd plugin
cmake -Bbuild && cmake --build build -j12
cd ..
cp plugin/build/libMJVRSimPlugin.so install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin/libMJVRSimPlugin.so
cp mujoco/mujoco-3.2.5/bin/mujoco_plugin/libsdf.so install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin/libsdf.so
```

# Run Demo

## Linux

In Linux it is possible to take out the nginx container and set the  network mode to host

```bash
docker compose -f docker-compose.yaml -f ../../Ros2-MuJoCo-Docker/docker-compose.yaml up
```

```bash
docker exec -it vr2gazebo bash
cmake -Bbuild
cd build
make -j12
./VRSim --interface "mujoco" --port"8080"
```

```bash
docker exec -it mujoco bash
cd plugin./
cmake -Bbuild 
cd build
make -j12
cd ../..
python3 run.py
```


# Interfaces

- Mujoco
    - Version : 3.2.5 

- GZ Sim
    - Version : Harmonic

- Ros 2 
    - Version : Jazzy