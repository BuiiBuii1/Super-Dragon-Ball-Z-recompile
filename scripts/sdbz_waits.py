"""Super Dragon Ball Z waits for the screen refresh in two loops that only read the interrupt register.
Nothing they read can change before the next event, so go there at once: the cycle count comes out the same as by spinning.
Run after recompiling the game (port_win.py), before building. Does nothing the second time."""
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
