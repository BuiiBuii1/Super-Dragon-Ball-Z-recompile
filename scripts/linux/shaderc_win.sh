#!/usr/bin/env bash
# shaderc_shared.dll for Windows, from the patched shaderc that deps.sh unpacked, with Zig
set -e
Z=/b/toolchain/zig/zig; W=/b/winsh; mkdir -p $W/bin; export ZIG_GLOBAL_CACHE_DIR=/b/zc
for t in cc c++; do printf '#!/bin/sh\nexec %s %s -target x86_64-windows-gnu -mcpu=x86_64_v2 "$@"\n' $Z $t > $W/bin/$t; done
printf '#!/bin/sh\nexec %s ar "$@"\n' $Z > $W/bin/ar; printf '#!/bin/sh\nexec %s ranlib "$@"\n' $Z > $W/bin/ranlib; printf '#!/bin/sh\nexec %s rc "$@"\n' $Z > $W/bin/rc; chmod +x $W/bin/*
cmake -S /b/deps-build/shaderc-2026.2 -B $W/bld -G Ninja -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=AMD64 -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=$W/bin/cc -DCMAKE_CXX_COMPILER=$W/bin/c++ -DCMAKE_AR=$W/bin/ar -DCMAKE_RANLIB=$W/bin/ranlib -DCMAKE_RC_COMPILER=$W/bin/rc \
 -DSHADERC_SKIP_TESTS=ON -DSHADERC_SKIP_EXAMPLES=ON -DSHADERC_SKIP_COPYRIGHT_CHECK=ON -DSPIRV_WERROR=OFF > $W/conf.log 2>&1 || { tail -20 $W/conf.log; exit 1; }
ninja -C $W/bld -j 8 shaderc_shared > $W/build.log 2>&1 || { grep -m8 -A3 'error' $W/build.log; tail -5 $W/build.log; exit 1; }
find $W/bld -name '*shaderc_shared*.dll' -exec ls -la {} \;
llvm-strip-15 $W/bld/libshaderc/libshaderc_shared.dll -o $W/shaderc_shared.dll   # goes into build/native-sdbz/gsdx on Windows: without it the Vulkan choice has no fast graphics
