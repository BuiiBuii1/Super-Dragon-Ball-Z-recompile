# The Linux version

Everything in the Linux download is made with these scripts, in a container of Ubuntu 22.04, so that it runs on Linux systems from about 2022 on. `/src` is this project (it may be read-only), `/b` is an empty working folder of about 15 GB.

```
docker run -it --shm-size 2g -v "$PWD:/src:ro" -v sdbz-linux:/b ubuntu:22.04
bash /src/scripts/linux/packages.sh     # Ubuntu's packages for building
bash /src/scripts/linux/tools.sh        # Zig, SDL2, wgpu-native and the two translators -> /b/toolchain
bash /src/scripts/linux/deps.sh         # the libraries of the graphics program, as PCSX2 builds them -> /b/deps
bash /src/scripts/linux/gsrunner.sh     # PCSX2 with patches/pcsx2-sdbz-all.patch and patches/pcsx2-linux.patch -> /b/toolchain/gsdx
python3 /src/scripts/make_kit_linux.py 0.4   # -> /b/dist/Super-Dragon-Ball-Z-Recomp-v0.4-Linux-x64.AppImage and .tar.gz, from the last commit; set USERNAME to your own name first, it must not be inside
```

- `--shm-size`: the graphics program shares about 1 GB of memory with itself; Docker gives 64 MB. Real systems have enough.
- The graphics program draws out of sight and never goes online. `unused.c` has empty stand-ins for the parts of X11, libcurl and libpcap that it would otherwise need.
- The AppImage holds the same folder as the `.tar.gz`. `AppRun` puts it into `~/.local/share/super-dragon-ball-z-recomp` first, because the game is built there. RecompLauncher unpacks the AppImage itself and uses it as a folder.
- The launcher is `launcher/linux`, the few Windows names that the Steam part uses are in `steam/linux/windows.h`.
- The version for online play is worked out from the same sources as on Windows, so both can play together.
