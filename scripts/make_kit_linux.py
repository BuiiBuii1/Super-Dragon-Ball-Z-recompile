#!/usr/bin/env python3
"""Puts the Linux version for others together: everything to build the game from one's own disc, and nothing of the game.
Runs in the container that scripts/linux/README.md describes, and takes this project's files from the last commit.

  python3 /src/scripts/make_kit_linux.py 0.4     -> /b/dist/Super-Dragon-Ball-Z-Recomp-v0.4-Linux-x64.AppImage and .tar.gz
"""
import hashlib
import io
import re
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

import make_kit

ROOT = make_kit.ROOT
WORK = Path("/b")
OUT = make_kit.OUT = WORK / "dist" / "Super-Dragon-Ball-Z-Recomp"
STEAM = make_kit.STEAM = ("steam/public/steam/steam_api_flat.h", "steam/redistributable_bin/linux64/libsteam_api.so")   # our own header; the library Valve allows
FILES = ("LICENSE", "CREDITS.md", "CMakeLists.txt", "docs/licenses.md", "recomplauncher.json", "games/sdbz/entries.txt")
OTHERS = make_kit.OTHERS + ("scripts/build_gsdx", "scripts/windows.py", "scripts/setup.sh", "scripts/port.sh", "server/deploy/sdbz-server-aarch64")
WINDOWS = re.compile(r"\.(cs|xaml|cmd|bat|ps1|ico|exe|dll)$")


def committed(repo, wanted):
    """The files of the last commit, as they are in it: with Linux line ends and who may run them."""
    data = subprocess.run(["git", "-c", "safe.directory=*", "archive", "HEAD"], cwd=repo, check=True, capture_output=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as t:
        for m in t.getmembers():
            to = wanted(m.name) if m.isfile() else None
            if to:
                content = t.extractfile(m).read()
                (OUT / to).parent.mkdir(parents=True, exist_ok=True)
                (OUT / to).write_bytes(content)
                (OUT / to).chmod(0o755 if content[:2] == b"#!" or content[:4] == b"\x7fELF" else 0o644)


def appimage(version):
    """The same folder as the .tar.gz in one file that starts by itself: with scripts/linux/AppRun, behind the AppImage project's own starter."""
    for name in ("AppRun", "sdbz-recomp.desktop", "sdbz-recomp.png"):
        committed(ROOT, lambda f: name if f == "scripts/linux/" + name else None)
    (OUT / ".DirIcon").write_bytes((OUT / "sdbz-recomp.png").read_bytes())
    every = hashlib.sha256()
    for f in sorted(p for p in OUT.rglob("*") if p.is_file()):
        every.update(f.relative_to(OUT).as_posix().encode() + b"\0" + hashlib.sha256(f.read_bytes()).digest())
    (OUT / "package.txt").write_text("%s %s\n" % (version, every.hexdigest()[:16]))   # AppRun puts the files in place again when this changes
    subprocess.run(["chmod", "-R", "u+rwX,go+rX,go-w", str(OUT)], check=True)
    packed = WORK / "dist" / "appimage.squashfs"
    subprocess.run(["mksquashfs", str(OUT), str(packed), "-noappend", "-root-owned", "-no-xattrs", "-comp", "zstd", "-Xcompression-level", "19", "-b", "1M", "-quiet", "-no-progress"], check=True)
    target = OUT.with_name("%s-v%s-Linux-x64.AppImage" % (OUT.name, version))
    target.write_bytes((WORK / "x" / "appimage-runtime").read_bytes() + packed.read_bytes())
    target.chmod(0o755)
    packed.unlink()
    print("%s, %.0f MB" % (target, target.stat().st_size / 1048576))


def main():
    version = [a for a in sys.argv[1:] if re.fullmatch(r"\d+(\.\d+)+", a)]
    if not version:
        raise SystemExit("which version? for example: make_kit_linux.py 0.4")
    if OUT.exists():
        shutil.rmtree(OUT)
    committed(ROOT, lambda f: f if (f.split("/")[0] in make_kit.SOURCES or f in FILES) and not f.startswith(OTHERS) and not WINDOWS.search(f) else "README.md" if f == "docs/tester-kit-linux.md" else None)
    committed(ROOT / "third_party/GekkoNet", lambda f: "third_party/GekkoNet/" + f if f.startswith(("GekkoLib/src/", "GekkoLib/include/", "GekkoLib/thirdparty/zpp/", "LICENSE")) else None)
    make_kit.copy(ROOT / "third_party/steamworks/sdk/redistributable_bin/linux64/libsteam_api.so", STEAM[1])
    make_kit.copy(ROOT / "server/deploy/sdbz-server-x86_64", "server/deploy/sdbz-server-x86_64")
    (OUT / "server/deploy/sdbz-server-x86_64").chmod(0o755)
    tools = WORK / "toolchain"
    make_kit.tree(tools / "zig", "toolchain/zig", ("doc",))
    for name in ("sdl2", "wgpu-native", "zlib", "bin"):
        make_kit.tree(tools / name, "toolchain/" + name, ("libwgpu_native.a",))
    gsdx = "build/native-sdbz/gsdx"
    make_kit.tree(tools / "gsdx", gsdx)
    revision = subprocess.run(["git", "-c", "safe.directory=*", "ls-tree", "HEAD", "third_party/pcsx2"], cwd=ROOT, check=True, capture_output=True, text=True).stdout.split()[2]
    (OUT / gsdx / "SOURCE.txt").write_text("pcsx2-gsrunner is made from PCSX2 (GPL-3.0, see COPYING.GPLv3).\nSource: https://github.com/PCSX2/pcsx2 at " + revision +
                                           "\nplus patches/pcsx2-sdbz-all.patch and patches/pcsx2-linux.patch. Build: scripts/linux\n")
    subprocess.run(["bash", "launcher/linux/build.sh"], cwd=OUT, check=True)
    count, samples, bad = make_kit.check()
    print("checked %d files against %d samples of the game: %s" % (count, samples, "clean" if not bad else "NOT CLEAN"))
    if bad:
        print("\n".join(bad[:30]))
        return 1
    target = OUT.with_name("%s-v%s-Linux-x64.tar.gz" % (OUT.name, version[0]))

    def plain(m):   # nobody's name, and nothing that only the maker could read
        m.uid = m.gid = 0
        m.uname = m.gname = ""
        m.mode = 0o755 if m.isdir() or m.mode & 0o100 else 0o644
        return m
    with tarfile.open(target, "w:gz", compresslevel=6) as t:
        t.add(OUT, OUT.name, filter=plain)
    print("%s, %.0f MB" % (target, target.stat().st_size / 1048576))
    appimage(version[0])
    return 0


if __name__ == "__main__":
    sys.exit(main())
