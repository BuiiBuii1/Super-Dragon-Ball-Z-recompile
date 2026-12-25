#!/usr/bin/env bash
# launcher/linux/build.sh [output]: the launcher for Linux, with the project's own Zig and SDL2
set -e
cd "$(dirname "$0")/../.."
OUT="${1:-SDBZLauncher}"; T=toolchain
"$T/zig/zig" c++ -target x86_64-linux-gnu.2.34 -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers \
  -I "$T/sdl2/include" launcher/linux/main.cpp -o "$OUT" "$T/sdl2/lib/libSDL2-2.0.so.0" -lpthread -lm -s \
  -Wl,-rpath,'$ORIGIN/toolchain/sdl2/lib' -Wl,-rpath,'$ORIGIN/build/native-sdbz'
