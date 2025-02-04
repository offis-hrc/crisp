FROM ros:humble

ENV DEBIAN_FRONTEND=noninteractive

WORKDIR /root/workdir
COPY ./demos/gz-sim /root/workdir/

RUN apt-get update && apt-get upgrade -y

# === Installing Ros Requirements === #
RUN  apt-get update && apt-get install -y wget lsb-release gnupg curl
RUN  sh -c 'echo "deb [arch=$(dpkg --print-architecture)] http://packages.ros.org/ros2/ubuntu $(lsb_release -cs) main" > /etc/apt/sources.list.d/ros2-latest.list' &&\
     curl -s https://raw.githubusercontent.com/ros/rosdistro/master/ros.asc | apt-key add - &&\
     apt-get update

RUN apt-get install ros-${ROS_DISTRO}-ros-gz -y

# === Installing Libfranka === #

# === Install Franka Ros 2 === #

# RUN sudo apt install -y \
#     ros-humble-ament-cmake \
#     ros-humble-ament-cmake-clang-format \
#     ros-humble-angles \
#     ros-humble-ros2-controllers \
#     ros-humble-ros2-control \
#     ros-humble-ros2-control-test-assets \
#     ros-humble-controller-manager \
#     ros-humble-control-msgs \
#     ros-humble-control-toolbox \
#     ros-humble-generate-parameter-library \
#     ros-humble-joint-state-publisher \
#     ros-humble-joint-state-publisher-gui \
#     ros-humble-moveit \
#     ros-humble-pinocchio \
#     ros-humble-realtime-tools \
#     ros-humble-xacro \
#     ros-humble-hardware-interface \
#     ros-humble-ros-gz \
#     python3-colcon-common-extensions

# ARG GIT_SSL_NO_VERIFY=true
# RUN  git clone https://github.com/frankaemika/franka_ros2.git src/franka_ros2 && \
#      git clone https://github.com/frankaemika/franka_description.git src/franka_description


# RUN colcon build


COPY ./interfaces/GZSim/plugins /root/workdir
RUN cd CollisionSceneBroadcaster && cmake -Bbuild && cmake --build build -j12 && cd ..
RUN cd ControllerPlugin && cmake -Bbuild && cmake --build build -j12 && cd ..


RUN bash -c "source ~/.bashrc"
