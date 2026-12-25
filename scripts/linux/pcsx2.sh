#!/usr/bin/env bash
# PCSX2 at the version of this project, with its changes, in /b/pcsx2
set -e
AT="$(git -c safe.directory='*' -C /src ls-tree HEAD third_party/pcsx2 | awk '{print $3}')"; [ -n "$AT" ] || AT=0ccef7dc2527dd986fb1bb5982ac9f4ab22b4b68
mkdir -p /b/pcsx2; cd /b/pcsx2; [ -d .git ] || { git init -q; git remote add origin https://github.com/PCSX2/pcsx2; }
git fetch -q --depth 1 origin "$AT"; git checkout -qf FETCH_HEAD; git submodule update -q --init --depth 1
for p in pcsx2-sdbz-all pcsx2-linux; do tr -d '\r' < /src/patches/$p.patch | git apply --whitespace=nowarn; done
