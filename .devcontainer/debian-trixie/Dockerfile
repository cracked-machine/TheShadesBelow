# Default dev image: day-to-day development and the Windows (mingw) cross-build.
# Linux binaries built here need glibc 2.41+; portable Linux release builds use
# ../almalinux8/Dockerfile instead.
FROM debian:trixie

ARG USER=user
ENV DEBIAN_FRONTEND=noninteractive

# general stuff plus mingw cross compiler
RUN apt update -y && apt install -y \
    git \
    build-essential \
    make \
    pkg-config \
    cmake \
    ninja-build \
    clangd \
    clang-format \
    sudo \
    locales \
    gcc-mingw-w64-x86-64 \
    g++-mingw-w64-x86-64 \
    doxygen \
    ccache \
    jq \
    yq \
    python3-pip \
    curl \
    lld

# gcc-mingw-w64's -fuse-ld=lld only searches for a linker named
# <target-triplet>-ld.lld, not the generic ld.lld lld installs - without
# this symlink the flag is silently ignored and bfd ld is used instead.
RUN ln -s /usr/bin/ld.lld /usr/bin/x86_64-w64-mingw32-ld.lld

# SDL3 reqs
RUN apt update -y && apt install -y \
    gnome-desktop-testing \
    libasound2-dev \
    libpulse-dev \
    libaudio-dev \
    libjack-dev \
    libsndio-dev \
    libx11-dev \
    libxext-dev \
    libxrandr-dev \
    libxcursor-dev \
    libxfixes-dev \
    libxi-dev \
    libxss-dev \
    libxtst-dev \
    libxkbcommon-dev \
    libdrm-dev \
    libgbm-dev \
    libgl1-mesa-dev \
    libgles2-mesa-dev \
    libegl1-mesa-dev \
    libdbus-1-dev \
    libibus-1.0-dev \
    libudev-dev

# SFML3 reqs
RUN apt update -y && apt install -y \
    libxrandr-dev \
    libxcursor-dev \
    libxi-dev \
    libudev-dev \
    libfreetype-dev \
    libflac-dev \
    libvorbis-dev \
    libgl1-mesa-dev \
    libegl1-mesa-dev \
    libfreetype-dev

RUN apt update -y && apt install -y glslang-tools
# used to programmatically valid JSON files against their schemas.
RUN apt update -y && apt install -y python3-jsonschema

# Safe C++ checker (https://safe-c-project.github.io/), analysis only: used by
# scripts/safe_check.py with -fsyntax-only, never by the CMake build. Unpacked
# into its own prefix; only safec++/safecc go on PATH, so the bundled clang,
# clangd and ld.lld don't shadow /usr/bin/clangd or the mingw toolchain.
ARG SAFE_C_VERSION=0.5.10
ARG SAFE_C_SHA256=49d9af185bae0ddf2b4b85b848b518ca0ba4d95cbab8db4272373beeaf4bd0ae
RUN curl -fsSL -o /tmp/safe-c.tar.gz \
        https://github.com/safe-c-project/safe-c/releases/download/safe-c-v${SAFE_C_VERSION}/safe-c-linux-x86_64.tar.gz \
    && echo "${SAFE_C_SHA256}  /tmp/safe-c.tar.gz" | sha256sum -c - \
    && mkdir -p /opt/safe-c \
    && tar xzf /tmp/safe-c.tar.gz -C /opt/safe-c --strip-components=1 \
    && rm /tmp/safe-c.tar.gz \
    && ln -s /opt/safe-c/bin/safec++ /usr/local/bin/safec++ \
    && ln -s /opt/safe-c/bin/safecc /usr/local/bin/safecc

RUN locale-gen en_GB.UTF-8 && update-locale

RUN useradd -m $USER && echo "$USER:$USER" | chpasswd && adduser $USER sudo
RUN echo "user            ALL = (ALL) NOPASSWD: ALL" >> /etc/sudoers

RUN printf "alias ll='ls -la'" >> /home/$USER/.bashrc

CMD /bin/bash