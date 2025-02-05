FROM ros:humble-ros-base

ENV DEBIAN_FRONTEND=noninteractive
WORKDIR /root/workdir/
COPY ./demos/mujoco /root/workdir/
COPY ./backbones/MuJoCo/plugin /root/workdir/plugin

# Cmake
RUN apt-get update && apt-get upgrade -y

RUN apt-get update && apt-get install -y --no-install-recommends \
    apt-utils ca-certificates cmake build-essential git openssl libssl-dev \
    zlib1g-dev

RUN apt-get update && apt-get install -y --no-install-recommends \
    libosmesa6-dev \
    libgl1-mesa-glx \
    libglfw3 \
    libglew-dev \
    patchelf \
    unzip -y \
    libxrandr2 \
    libxrandr-dev\
    libxinerama1 \
    libxcursor1 \
    vim \
    libxinerama-dev \ 
    libxcursor-dev \
    libxi-dev \
    protobuf-compiler libprotobuf-dev \
	python3-pip \
    && rm -rf /var/lib/apt/lists/*

RUN apt-get update && apt-get upgrade -y

RUN pip install --no-cache-dir mujoco==3.2.5

# INSTALL Ros - Franka dependencies
# https://github.com/enunezs/ros2_franka_docker/blob/main/Dockerfile

# basic utilities
RUN apt-get update && apt-get install -y \
    	apt-utils \
    	dialog

# general utilities
RUN apt-get update && apt-get install -y \
    	wget \
    	curl \
    	git \
    	gdb \
    	vim \
    	nano \
    	unzip \
    	iputils-ping

# install ros2 packages
RUN apt-get update && apt-get install -y \ 
	ros-humble-control-msgs \
	ros-humble-xacro \
	ros-humble-angles \
	ros-humble-ros2-control \
	ros-humble-realtime-tools \
	ros-humble-control-toolbox \
	ros-humble-moveit \
	ros-humble-ros2-controllers \
	ros-humble-joint-state-publisher \
	ros-humble-joint-state-publisher-gui \
	ros-humble-ament-cmake-clang-format \
	python3-colcon-common-extensions

RUN apt-get install -y iputils-ping



# WORKDIR /root/workdir/franka_emika_panda/

# RUN apt-get update && apt-get install -y \ 
# 	libpoco-dev \
# 	libeigen3-dev &&\
# 	git clone https://github.com/frankaemika/libfranka.git --recursive &&\
# 	cd libfranka &&\
# 	mkdir build && cd build &&\
# 	cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF  .. &&\
# 	cmake --build . -j$(nproc) &&\
# 	cpack -G DEB &&\
# 	sudo dpkg -i libfranka-*.deb

# RUN echo 'echo "Updating bash.rc" &&\
#     export RCUTILS_COLORIZED_OUTPUT=1 &&\
#     export LC_NUMERIC=en_US.UTF-8' >> $HOME/.bashrc

# WORKDIR /root/workdir/

# RUN mkdir -p franka_ros2_ws/src   && \ 
# 	cd /root/workdir/franka_ros2_ws && \
# 	git clone https://github.com/frankaemika/franka_ros2.git src/franka_ros2 && \
# 	source /opt/ros/foxy/setup.bash && \
# 	colcon build --cmake-args -DCMAKE_BUILD_TYPE=Release && \
# 	source install/setup.sh

RUN bash -c "source ~/.bashrc"

# RUN echo 'source /opt/ros/humble/setup.bash &&\
# 	source root/workdir/franka_ros2_ws/install/setup.sh' >> $HOME/.bashrc