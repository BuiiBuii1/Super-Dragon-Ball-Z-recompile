"""Ten VU1 programs that the scan of the disc misses: the game puts them together from several pieces while it runs.
Puts the same pieces together from one's own copy of the game's program and translates them; nothing of the game is in here,
only where the pieces are. Run after "vurecomp --elf" (port_win.py does), before building. New ones: PS2_VU_RECORD=<folder>.

  python sdbz_vu.py <SLUS_214.42> <generated folder> <vurecomp>
"""
import hashlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

LAST = [(1584, 3353504, 272), (1856, 3358120, 296), (2152, 3339936, 1512), (3664, 3322752, 112)]
# sha256 of the whole program memory, its pieces (place in memory, place in the file, length), and key_start of each program in it
IMAGES = [
    ("ad5773adddb3a51c", [(0, 3331136, 1584)] + LAST,
     ("27A06B7488F4F3DC_0080", "ABBCFC5D54DDEBE7_0000", "BEFB23552E2261E7_0620", "C71A13322619CB6F_0180")),
    ("164a0306f9ff43a9", [(0, 3343696, 1456), (1456, 3332592, 128)] + LAST,
     ("584454103610942D_0180", "68AA3619C6A18022_0080", "A4AB3E62CB0CA2B1_05A0")),
]


def main():
    elf, generated, vurecomp = Path(sys.argv[1]).read_bytes(), Path(sys.argv[2]), str(Path(sys.argv[3]).resolve())
    with tempfile.TemporaryDirectory() as tmp:
        pieces, out = Path(tmp) / "in", Path(tmp) / "out"
        pieces.mkdir()
        out.mkdir()
        for digest, parts, names in IMAGES:
            image = bytearray(16384)
            for at, source, size in parts:
                image[at:at + size] = elf[source:source + size]
            if hashlib.sha256(image).hexdigest()[:16] != digest:
                raise SystemExit("this is another version of the game: its VU1 programs are elsewhere")
            for name in names:
                (pieces / (name + ".bin")).write_bytes(image)
        subprocess.run([vurecomp, str(pieces), str(out)], check=True)
        table = (out / "vu1_table.cpp").read_text(encoding="utf-8")
        table = table.replace("kVuPrograms", "kVuRecorded").replace("register_generated_vu", "register_recorded_vu")
        shutil.copyfile(out / "vu1_000.cpp", generated / "vu1_rec_000.cpp")
        (generated / "vu_rec_table.cpp").write_text(table, encoding="utf-8")
    auto = generated / "vu_auto_table.cpp"
    text = auto.read_text(encoding="utf-8")
    if "register_recorded_vu" not in text:
        head = "void register_generated_vu() {\n"
        assert text.count(head) == 1
        auto.write_text(text.replace(head, "void register_recorded_vu();  // vu_rec_table.cpp: programs the scan of the disc missed, recorded while playing\n" + head + "    register_recorded_vu();\n"), encoding="utf-8")


main()
