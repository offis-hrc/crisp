# Installation

```bash
git submodule update --init --recursive
```

# Run Demo

In Linux it is possible to take out the nginx container and set the  network mode to host

```bash
docker compose up
```

```bash
docker exec -it vr2gazebo bash
cmake -Bbuild
cd build
make -j12
./VRSim --interface "mujoco"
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

# Documentation

More detailed documentation can be found in [documentation/Documentation.md](documentation/Documentation.md)

# Run ros-franka Demo


In Linux it is possible to take out the nginx container and set the  network mode to host

```bash
docker compose up
```

```bash
docker exec -it vr2gazebo bash
cmake -Bbuild
cd build
make -j12
./VRSim --interface "mujoco"
```

## ros-mujoco-franka container

```bash
docker exec -it ros-mujoco-franka bash
```


the mujoco plugin is not yet buildable through colcon and is manualy build and copied over 
```bash
colcon build --packages-ignore MJVRSimPlugin
mkdir /root/workdir/install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin
cd plugin
cmake -Bbuild && cmake --build build -j12
cd ..
cp plugin/build/libMJVRSimPlugin.so install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin/libMJVRSimPlugin.so
cp mujoco/mujoco-3.2.5/bin/mujoco_plugin/libsdf.so install/mujoco_ros2_control/lib/mujoco_ros2_control/mujoco_plugin/libsdf.so
```

# Interfaces

- Mujoco
    - Version : 3.2.5 

- GZ Sim
    - Version : Harmonic

- Ros 2 
    - Version : Humble
