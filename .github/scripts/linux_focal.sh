#!/usr/bin/env bash
# Runs inside an Ubuntu 20.04 container.
# Qt comes from Focal's apt archive: 5.12.8, our oldest supported kit.
set -euxo pipefail

export DEBIAN_FRONTEND=noninteractive

apt-get update
apt-get install -y --no-install-recommends \
  build-essential \
  ca-certificates \
  git \
  ninja-build \
  python3 \
  python3-pip \
  qtchooser \
  qtbase5-dev \
  qtbase5-dev-tools \
  qtbase5-private-dev \
  qt5-qmake \
  libqt5svg5-dev \
  qttools5-dev \
  qttools5-dev-tools \
  libgl1-mesa-dev \
  libglu1-mesa-dev \
  xvfb

# Focal ships CMake 3.16; the project requires >= 3.21.
python3 -m pip install --no-cache-dir --disable-pip-version-check \
  "cmake==3.27.9"
cmake --version
qmake --version || true

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo

cmake --build build --parallel

# click_feedback_test 等窗口测试依赖真实 X11 raise/绘制事件，用 Xvfb 提供虚拟屏。
xvfb-run -a ctest --test-dir build \
  --output-on-failure -LE funq

# Linux 也跑快速 funq 探针：排除 Windows 视觉基准（funq_visual）以及依赖
# 平台反馈节奏/顶层窗口时序的 click_pacing、guide_bridge，避免环境差异造成红 CI。
xvfb-run -a ctest --test-dir build \
  --output-on-failure -L funq -LE slow -j 2 \
  -E '^funq_(visual|click_pacing|guide_bridge)$'
