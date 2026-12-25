#!/usr/bin/env bash
# The libraries PCSX2's gsrunner needs, from PCSX2's own list and settings, without Qt.
set -e
[ -d /b/pcsx2 ] || bash "$(dirname "$0")/pcsx2.sh"
S=/b/pcsx2/.github/workflows/scripts/linux/build-dependencies-qt.sh; I=/b/deps; mkdir -p /b/deps-build $I; cd /b/deps-build
export PKG_CONFIG_PATH=$I/lib/pkgconfig LD_LIBRARY_PATH=$I/lib
eval "$(grep -E '^[A-Z0-9_]+=[A-Za-z0-9.$_-]+$' $S | grep -vE '^(QT|NPROCS)')"
sed -n "/^grep \. > SHASUMS/,/^EOF/p" $S | sed '1d;$d' | sed "s/\"//g" | while read -r h f; do [ -n "$h" ] && eval echo "\"$h  $f\""; done | grep -viE 'qt|KDDock|libbacktrace|nv-codec' > SHASUMS
grep -E '^\s+-O "' $S | sed 's/.*-O "\(.*\)".*/\1/' | while read -r u; do eval echo "\"$u\""; done | grep -viE 'qt|KDDock|libbacktrace|nv-codec' > urls
sha256sum --quiet -c SHASUMS 2>/dev/null || xargs -P 8 -n 1 curl -sfLO --retry 3 < urls || true
sha256sum -c SHASUMS
c() { n=$1; d=$2; shift 2; ( cd $d; cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$I -DCMAKE_INSTALL_PREFIX=$I -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON -B bld -G Ninja "$@" && ninja -C bld install ) > $n.log 2>&1 && echo "$n ok" || { echo "$n FAILED"; tail -15 $n.log; }; }
for t in *.tar.gz *.tar.xz *.tgz; do tar xf $t; done
( cd libpng-$LIBPNG; gzip -dc ../libpng-$LIBPNG-apng.patch.gz | patch -sp1 )
( cd shaderc-$SHADERC/third_party; mv ../../glslang-$SHADERC_GLSLANG glslang; mv ../../SPIRV-Headers-$SHADERC_SPIRVHEADERS spirv-headers; mv ../../SPIRV-Tools-$SHADERC_SPIRVTOOLS spirv-tools; cd ..; patch -sp1 < /b/pcsx2/.github/workflows/scripts/common/shaderc-changes.patch )
c png libpng-$LIBPNG -DPNG_TESTS=OFF -DPNG_STATIC=OFF -DPNG_SHARED=ON -DPNG_TOOLS=OFF &
c jpeg libjpeg-turbo-$LIBJPEGTURBO -DENABLE_STATIC=OFF -DENABLE_SHARED=ON -DCMAKE_INSTALL_DEFAULT_LIBDIR=lib &
c lz4 lz4-$LZ4 -S build/cmake -DBUILD_SHARED_LIBS=ON -DLZ4_BUILD_CLI=OFF -DLZ4_BUILD_LEGACY_LZ4C=OFF &
c zstd zstd-$ZSTD -S build/cmake -DZSTD_BUILD_SHARED=ON -DZSTD_BUILD_STATIC=OFF -DZSTD_BUILD_PROGRAMS=OFF &
c webp libwebp-$LIBWEBP -DWEBP_BUILD_ANIM_UTILS=OFF -DWEBP_BUILD_CWEBP=OFF -DWEBP_BUILD_DWEBP=OFF -DWEBP_BUILD_GIF2WEBP=OFF -DWEBP_BUILD_IMG2WEBP=OFF -DWEBP_BUILD_VWEBP=OFF -DWEBP_BUILD_WEBPINFO=OFF -DWEBP_BUILD_WEBPMUX=OFF -DWEBP_BUILD_EXTRAS=OFF -DBUILD_SHARED_LIBS=ON &
wait
( c plutovg plutovg-$PLUTOVG -DBUILD_SHARED_LIBS=ON -DPLUTOVG_BUILD_EXAMPLES=OFF; c plutosvg plutosvg-$PLUTOSVG -DBUILD_SHARED_LIBS=ON -DPLUTOSVG_ENABLE_FREETYPE=OFF -DPLUTOSVG_BUILD_EXAMPLES=OFF ) &
c ryml rapidyaml-$RAPIDYAML-src -DBUILD_SHARED_LIBS=ON &
c sdl3 SDL3-$SDLMINOR -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_VIDEO=OFF -DSDL_POWER=OFF -DSDL_SENSOR=OFF -DSDL_DIALOG=OFF -DSDL_TRAY=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_UNIX_CONSOLE_BUILD=ON &
( cd ffmpeg-$FFMPEG && ./configure --prefix=$I --disable-all --disable-autodetect --disable-static --enable-shared --enable-avcodec --enable-avformat --enable-avutil --enable-swresample --enable-swscale --enable-gpl && make -j4 && make install ) > ffmpeg.log 2>&1 && echo ffmpeg ok || { echo ffmpeg FAILED; tail -5 ffmpeg.log; } &
wait
c shaderc shaderc-$SHADERC -DSHADERC_SKIP_TESTS=ON -DSHADERC_SKIP_EXAMPLES=ON -DSHADERC_SKIP_COPYRIGHT_CHECK=ON
