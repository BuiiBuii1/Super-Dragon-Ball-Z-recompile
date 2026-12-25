#!/usr/bin/env bash
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends git ca-certificates curl xz-utils unzip python3 cmake ninja-build pkg-config build-essential wget gnupg extra-cmake-modules \
  libx11-dev libx11-xcb-dev libxrandr-dev libxi-dev libxcursor-dev libxss-dev libxinerama-dev libxfixes-dev libxext-dev libxtst-dev libxkbcommon-dev libwayland-dev wayland-protocols \
  libegl-dev libgl-dev libgbm-dev libdrm-dev libdecor-0-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev libaio-dev libcurl4-openssl-dev libssl-dev libpcap-dev zlib1g-dev \
  nasm patchelf file clang-15 lld-15 llvm-15 g++-12 libfreetype-dev libfontconfig-dev libharfbuzz-dev patch perl squashfs-tools
