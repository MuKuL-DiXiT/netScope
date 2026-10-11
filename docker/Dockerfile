# Lightweight Zephyr v4.5.0 development & CI-equivalent container (linux/arm64 or linux/amd64)
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ARG ZEPHYR_SDK_VERSION=1.0.1

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    ccache \
    clang-format \
    clang-tidy \
    cmake \
    cppcheck \
    curl \
    device-tree-compiler \
    dfu-util \
    file \
    g++ \
    gcc \
    git \
    gperf \
    libsdl2-dev \
    make \
    ninja-build \
    python3 \
    python3-dev \
    python3-pip \
    python3-setuptools \
    python3-venv \
    python3-wheel \
    qemu-system-arm \
    wget \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Install Zephyr SDK (minimal + arm-zephyr-eabi + hosttools)
RUN ARCH="$(uname -m)" && \
    wget -q "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v${ZEPHYR_SDK_VERSION}/zephyr-sdk-${ZEPHYR_SDK_VERSION}_linux-${ARCH}_minimal.tar.xz" -O /tmp/sdk.tar.xz && \
    mkdir -p /opt && \
    tar -xf /tmp/sdk.tar.xz -C /opt && \
    rm /tmp/sdk.tar.xz && \
    cd "/opt/zephyr-sdk-${ZEPHYR_SDK_VERSION}" && \
    ./setup.sh -t arm-zephyr-eabi -h -c

ENV ZEPHYR_SDK_INSTALL_DIR="/opt/zephyr-sdk-${ZEPHYR_SDK_VERSION}"

# Install west and Zephyr Python dependencies in a dedicated venv
RUN python3 -m venv /opt/venv && \
    /opt/venv/bin/pip install --no-cache-dir --upgrade pip west pyelftools

ENV PATH="/opt/venv/bin:${PATH}"

WORKDIR /workspace
