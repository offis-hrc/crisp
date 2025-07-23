FROM ubuntu:noble
# FROM gazebo:libgazebo11-focal

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y locales 
# && rm -rf /var/lib/apt/lists/* \
	# && localedef -i en_US -c -f UTF-8 -A /usr/share/locale/locale.alias en_US.UTF-8
ENV LANG en_US.utf8
RUN apt-get update && apt-get upgrade -y

# Cmake
RUN apt-get update && apt-get install -y --no-install-recommends \
    apt-utils cmake ca-certificates build-essential git openssl libssl-dev zlib1g-dev

RUN update-ca-certificates

# ===================================
# install gazebo classic

# RUN echo 'Etc/UTC' > /etc/timezone && \
#     ln -s /usr/share/zoneinfo/Etc/UTC /etc/localtime && \
#     apt-get update && \
#     apt-get install -q -y --no-install-recommends tzdata && \
#     rm -rf /var/lib/apt/lists/*

# install packages
# RUN apt-get update && apt-get install -y --no-install-recommends \
#     dirmngr \
#     gnupg2


# setup keys
# RUN set -eux; \
# 	key='D2486D2DD83DB69272AFE98867170598AF249743'; \
# 	export GNUPGHOME="$(mktemp -d)"; \
# 	gpg --batch --keyserver keyserver.ubuntu.com --recv-keys "$key"; \
# 	mkdir -p /usr/share/keyrings; \
# 	gpg --batch --export "$key" > /usr/share/keyrings/pkgs-osrf-archive-keyring.gpg; \
# 	gpgconf --kill all; \
# 	rm -rf "$GNUPGHOME"

# # setup sources.list
# RUN . /etc/os-release \
#     && echo "deb [ signed-by=/usr/share/keyrings/pkgs-osrf-archive-keyring.gpg ] http://packages.osrfoundation.org/gazebo/$ID-stable $VERSION_CODENAME main" > /etc/apt/sources.list.d/gazebo-latest.list

# # install gazebo packages
# RUN apt-get update && apt-get install -y --no-install-recommends \
#     gazebo11=11.14.0-1* \
#     && rm -rf /var/lib/apt/lists/*

# RUN curl -sSL http://get.gazebosim.org | sh
# ===================================

# RUN apt-get update && apt-get install -y --no-install-recommends \
#     libgazebo11-dev=11.14.0-1* \
#     && rm -rf /var/lib/apt/lists/*


WORKDIR /root/workdir
COPY ./ /root/workdir/

ARG GIT_SSL_NO_VERIFY=true

RUN apt-get install --no-install-recommends -y \
    protobuf-compiler libprotobuf-dev
    # libboost-all-dev 
    # libgazebo11-dev
    # gazebo11=11.14.0-1*

# RUN apt-get install x11-utils x11-xserver-utils xorg


# Install GZ-Sim
# RUN apt-get update && apt-get install -y wget lsb-release gnupg curl && \
#     mkdir -p /etc/apt/sources.list.d && \
#     curl https://packages.osrfoundation.org/gazebo.gpg --output /usr/share/keyrings/pkgs-osrf-archive-keyring.gpg && \
#     echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/pkgs-osrf-archive-keyring.gpg] http://packages.osrfoundation.org/gazebo/ubuntu-stable $(lsb_release -cs) main" > /etc/apt/sources.list.d/gazebo-stable.list && \
#     apt-get update && \
#     # apt-get install -y libignition-transport11-dev
#     apt-get install -y ignition-fortress

# Install MuJoco
RUN apt-get update && apt-get install -y \
    libosmesa6-dev \
    # libgl1-mesa-glx \
    libglfw3 \
    libglew-dev \
    patchelf \
    unzip -y \
    libxrandr2 \
    libxrandr-dev\
    libxinerama1 \
    libxcursor1 \
    libxinerama-dev \ 
    libxcursor-dev \
    libxi-dev \
    python3 python3-dev python3-pip

RUN pip install "pybind11[global]==2.13.6" --break-system-packages

RUN apt-get update && apt-get upgrade -y

RUN bash -c "source ~/.bashrc"
# RUN cd launch && . ./launch.bash