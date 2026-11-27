import sys, os
sys.path.insert(0, os.environ.get("SKATE_TOOLKIT", "SkateToolkit"))
from skate_toolkit.formats import collision
import struct
_orig = collision.read_header
def _fixed(d):
    h = _orig(d)
    if h["layout"] == "skate1":
        # toolkit reads mFlags/id sizes 2 bytes late in the Skate 1 layout (clusteredmesh.h:54-59:
        # u16 flags @0x50, default group @0x52, default surface @0x54); use the header's defaults
        h["default_group"], h["default_surface"] = struct.unpack_from(">HH", d, 0x52)
    return h
collision.read_header = _fixed
d = sys.argv[1]
rows = [l.rstrip("\n").split("\t") for l in open(os.path.join(d, "index.tsv"))][1:]
ok = bad = 0; tris_total = 0
for r in rows:
    n = int(r[0]); raw = open(os.path.join(d, "%05u.cmesh" % n), "rb").read()
    try:
        h, tris = collision.read(raw)
    except Exception as e:
        bad += 1; print("FAIL", r[1], r[2], e); continue
    cs = [0.0, 0.0, 0.0]; ss = 0
    for t in tris:
        for p in t.v:
            cs[0] += p[0]; cs[1] += p[1]; cs[2] += p[2]
        ss += t.surface_id
    exp = [float(r[8]), float(r[9]), float(r[10])]
    good = len(tris) == int(r[5]) and ss == int(r[11]) and h["layout"] == "skate1" and \
        all(abs(a - b) <= 1e-6 * max(1.0, abs(b)) + 1e-3 for a, b in zip(cs, exp))
    tris_total += len(tris)
    if good: ok += 1
    else:
        bad += 1
        if bad < 10: print("DIFF", r[1], r[2], len(tris), r[5], ss, r[11], cs, exp, h["layout"])
print("python cross-check: %d meshes agree, %d differ, %d triangles" % (ok, bad, tris_total))
