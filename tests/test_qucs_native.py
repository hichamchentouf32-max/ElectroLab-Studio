import math
import pathlib
import re
import subprocess
import sys
import tempfile

core, deck = map(lambda x: pathlib.Path(x).resolve(strict=True), sys.argv[1:3])
engine = sys.argv[3] if len(sys.argv) == 4 else "ngspice"
# Evaluate the actual exported primitive lines, not a replacement fixture.
text = deck.read_text()
parts = {}
for line in text.splitlines():
    fields = line.split()
    if fields and fields[0].lower() in {"v1", "r1", "r2"}:
        if fields[0].lower() in parts:
            raise AssertionError("Duplicate component")
        parts[fields[0].lower()] = fields
assert set(parts) == {"v1", "r1", "r2"}, text
v, r1, r2 = (parts[k] for k in ("v1", "r1", "r2"))
assert all(len(p) >= 4 for p in (v,r1,r2)), parts
assert set(x.lower() for x in r1[1:3]) == {"in","out"}, r1
assert set(x.lower() for x in r2[1:3]) == {"out","0"}, r2
assert [x.lower() for x in v[1:3]] == ["in","0"], v
# Keep actual exported primitive definitions, replace analysis directives only.
with tempfile.TemporaryDirectory() as tmp:
    path = pathlib.Path(tmp) / "check.cir"
    path.write_text("Native Qucs export verification\n" + "\n".join(" ".join(p) for p in (v,r1,r2)) + "\n.control\nop\nprint v(out)\nquit\n.endc\n.end\n")
    p = subprocess.run([str(core),engine,str(path)], capture_output=True,text=True,timeout=40)
    assert p.returncode == 0, p.stdout + p.stderr
    m = re.search(r"^\s*v\(out\)\s*=\s*([+-]?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*$",p.stdout,re.M|re.I)
    assert m and math.isclose(float(m.group(1)),8.0,rel_tol=0,abs_tol=1e-6), p.stdout+p.stderr
    print("Native exported divider: connectivity valid, V(out) = 8 V")
