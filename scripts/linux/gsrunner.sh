#!/usr/bin/env bash
# The graphics program with its libraries, in /b/toolchain/gsdx. It draws out of sight for the game and never goes online: unused.c stands in for X11, curl and pcap.
set -e
I=/b/deps; O=/b/toolchain/gsdx; D="${BUILD:-/b/gsbuild}"; HERE="$(cd "$(dirname "$0")" && pwd)"
[ -d /b/pcsx2 ] || bash "$HERE/pcsx2.sh"
mkdir -p /b/stub; clang-15 -O2 -w -c "$HERE/unused.c" -o /b/stub/unused.o; rm -f /b/stub/*.a; ar rcs /b/stub/libcurl.a /b/stub/unused.o; ar rcs /b/stub/libpcap.a
export LD_LIBRARY_PATH=$I/lib PKG_CONFIG_PATH=$I/lib/pkgconfig
cmake -S /b/pcsx2 -B "$D" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-15 -DCMAKE_CXX_COMPILER=clang++-15 -DCMAKE_EXE_LINKER_FLAGS="-fuse-ld=lld-15 -static-libstdc++" \
  -DENABLE_QT_UI=OFF -DENABLE_GSRUNNER=ON -DUSE_BACKTRACE=OFF -DUSE_OPENGL=OFF -DENABLE_TESTS=OFF -DX11_API=OFF -DWAYLAND_API=OFF -DDISABLE_ADVANCE_SIMD=ON -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF -DCMAKE_PREFIX_PATH=$I \
  -DCURL_LIBRARY_RELEASE=/b/stub/libcurl.a -DCURL_LIBRARY=/b/stub/libcurl.a -DPCAP_LIBRARY=/b/stub/libpcap.a -DCURL_NO_CURL_CMAKE=ON -DCMAKE_CXX_STANDARD_LIBRARIES=/b/stub/libcurl.a > "$D.log" 2>&1 || { tail -25 "$D.log"; exit 1; }
ninja -C "$D" -j "${JOBS:-6}" pcsx2-gsrunner | tail -1
rm -rf $O; mkdir -p $O/lib $O/licenses; cp "$D/bin/pcsx2-gsrunner" $O/; strip $O/pcsx2-gsrunner
for l in libjpeg.so.62 libwebp.so.7 libsharpyuv.so.0 libSDL3.so.0 liblz4.so.1 libpng16.so.16 libzstd.so.1 libplutosvg.so.0 libplutovg.so.1 libshaderc_shared.so.1; do cp -L $I/lib/$l $O/lib/; done; cp -L $I/lib/libryml.so.0.* $O/lib/
for l in libfreetype.so.6 libbrotlidec.so.1 libbrotlicommon.so.1; do cp -L /lib/x86_64-linux-gnu/$l $O/lib/; done
strip $O/lib/*; for f in $O/lib/*; do patchelf --set-rpath '$ORIGIN' $f; done; patchelf --set-rpath '$ORIGIN/lib' $O/pcsx2-gsrunner
cp -RL /b/pcsx2/bin/resources $O/resources; cp /b/pcsx2/COPYING.GPLv3 $O/
for d in /b/deps-build/*/; do n=$(basename "$d"); case $n in ffmpeg*|Vulkan*) continue;; esac; for f in LICENSE LICENSE.txt LICENSE.md COPYING LICENSE.TXT; do [ -f "$d$f" ] && { cp "$d$f" "$O/licenses/$n.txt"; break; }; done; done
cp /usr/share/doc/libfreetype6/copyright $O/licenses/freetype.txt; cp /usr/share/doc/libbrotli1/copyright $O/licenses/brotli.txt
touch $O/portable.ini; ls $O $O/lib $O/licenses; env -u LD_LIBRARY_PATH ldd $O/pcsx2-gsrunner | grep -v "$O" || true
