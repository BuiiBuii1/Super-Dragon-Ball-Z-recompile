"""Super Dragon Ball Z waits for the screen refresh in two loops that only read the interrupt register.
Nothing they read can change before the next event, so go there at once: the cycle count comes out the same as by spinning.
Run after recompiling the game (port_win.py), before building. Does nothing the second time.

Also the two changes of PCSX2's patches for this game (SLUS-21442_DE2DF62D.pnach):
- No-Interlacing: the picture is always drawn for the same half of the lines, so it no longer jumps up and down.
- Widescreen: the camera's width follows the player's picture shape (ps2::camera_width)."""
import re
from pathlib import Path

unit = Path(__file__).resolve().parent.parent / "generated" / "sdbz" / "unit_001D.cpp"
text = unit.read_text(encoding="utf-8")
for at in ("00175170", "00175210"):
    start = text.index("L_%s:\n" % at)
    back = "goto L_%s; } }" % at
    end = text.index(back, start)
    body = text[start:end]
    if "wait:" in body:
        continue
    costs = [int(n) for n in re.findall(r"c\.budget -= (\d+)", body)]
    assert costs, "no cycle count in the loop"
    n = sum(costs)
    new = body.replace("if (c.budget < 0 &&", "/* wait: */ if (c.budget >= 0) c.budget -= %d * (c.budget / %d + 1); if (c.budget < 0 &&" % (n, n))
    assert new != body
    text = text[:start] + new + text[end:]
    print(at, "costs", costs)
unit.write_text(text, encoding="utf-8")


def change(name, old, new):
    unit = Path(__file__).resolve().parent.parent / "generated" / "sdbz" / name
    text = unit.read_text(encoding="utf-8")
    if new not in text:
        assert text.count(old) == 1, "%s: the place to change was not found" % name
        unit.write_text(text.replace(old, new), encoding="utf-8")
        print(name, "changed")


# 00104C68: which half is being drawn
change("unit_0001.cpp", "st32((c.r[3].w[0] + 12628u), c.r[2].w[0]);", "st32((c.r[3].w[0] + 12628u), 0u);")
# 002B12D4: 0.75, the width of a 4:3 picture
around = "    c.r[3].d[0] = c.r[2].d[0] | 65280ull;\n    c.r[2].sd[0] = static_cast<std::int32_t>(%s);\n    c.f[16] = c.r[3].w[0];\n    c.f[19] = c.r[2].w[0];\n"
change("unit_006C.cpp", around % "0x3F400000u", around % "camera_width()")
