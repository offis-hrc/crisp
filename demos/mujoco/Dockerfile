FROM python:3.10-slim

WORKDIR /root/workdir

RUN apt-get update && apt-get upgrade -y
RUN apt-get update -q \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y \
    curl \
    apt-utils \
    ca-certificates \
    openssl \ 
    libssl-dev \
    git \
    zlib1g-dev\
    libgl1-mesa-dev \
    libgl1-mesa-glx \
    libglew-dev \
    libosmesa6-dev \
    software-properties-common \
    net-tools \
    virtualenv \
    wget \
    xpra \
    xserver-xorg-dev \
    libglfw3 \
    libglfw3-dev \
    patchelf \
    unzip \
    libxrandr2 \
    libxrandr-dev\
    libxinerama1 \
    libxcursor1 \
    vim \
    libxinerama-dev \ 
    libxcursor-dev \
    libxi-dev \
    libtinyxml2-dev \
    libspdlog-dev\
    libabsl-dev \
    libbenchmark-dev libgtest-dev\
    protobuf-compiler libprotobuf-dev \
	python3-pip \
    cmake -y
    # && apt-get clean \
    # && rm -rf /var/lib/apt/lists/*

RUN apt-get update && apt-get upgrade -y

RUN pip3 install mujoco==3.3.2

RUN bash -c "source ~/.bashrc"