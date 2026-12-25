#!/usr/bin/env bash
# the player's building tools for Linux, in /b/toolchain, laid out like the Windows ones
set -e
T=/b/toolchain; mkdir -p $T/bin $T/sdl2/lib /b/x; cd /b/x
get() { [ -f "$1" ] || curl -fL --retry 3 -o "$1" "$3"; echo "$2  $1" | sha256sum -c; }
get zig.tar.xz 24aeeec8af16c381934a6cd7d95c807a8cb2cf7df9fa40d359aa884195c4716c https://ziglang.org/download/0.14.1/zig-x86_64-linux-0.14.1.tar.xz
get wgpu.zip 95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip
get sdl2.tar.gz 5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165 https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz
get appimage-runtime 2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64   # starts the AppImage
[ -x $T/zig/zig ] || { tar xf zig.tar.xz; mv zig-x86_64-linux-0.14.1 $T/zig; }
[ -f $T/wgpu-native/lib/libwgpu_native.so ] || unzip -qo wgpu.zip -d $T/wgpu-native
[ -d /src/toolchain/zlib ] && cp -r /src/toolchain/zlib $T/
[ -f $T/sdl2/lib/libSDL2-2.0.so.0 ] || {
  tar xf sdl2.tar.gz; cd SDL2-2.32.10; cmake -B bld -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/b/x/sdl2 -DSDL_STATIC=OFF -DSDL_TEST=OFF; ninja -C bld install
  cp -rL /b/x/sdl2/include/SDL2 $T/sdl2/include; cp -L /b/x/sdl2/lib/libSDL2-2.0.so.0 $T/sdl2/lib/; strip $T/sdl2/lib/*; cp LICENSE.txt README-SDL.txt $T/sdl2/
  # SDL_syswm.h names X11's types: the player's PC need not have its headers
  mkdir -p $T/sdl2/include/X11; cp /usr/include/X11/{Xlib,X,Xatom,Xfuncproto,Xosdefs,Xutil,keysym,keysymdef}.h $T/sdl2/include/X11/; cp /usr/share/doc/libx11-dev/copyright $T/sdl2/include/X11/COPYING
}
Z="$T/zig/zig c++ -target x86_64-linux-gnu.2.31 -std=c++20 -O2 -s"; cd /src
$Z -Iruntime/include recomp/main.cpp recomp/r5900.cpp recomp/elf.cpp recomp/analysis.cpp recomp/codegen.cpp recomp/snr2.cpp -o $T/bin/eerecomp
$Z -Iruntime/include recomp/vurecomp.cpp recomp/vu_extract.cpp -o $T/bin/vurecomp
