"""Compare the C++ VBR decode (OFFBOARD_ANIM_DECODE_DUMP file) with SkateToolkit's abin_dump.exe, bit for bit."""
import os, struct, sys
import numpy as np
sys.path.insert(0, os.environ.get("SKATE_TOOLKIT", "SkateToolkit"))
from skate_toolkit.formats import abin as A, big
G = os.environ.get("SKATE3_DATA", "skate3/data")
b = open(sys.argv[1], "rb").read()
mine, p = {}, 0
while p < len(b):
    n, nf, nb = struct.unpack_from("<3I", b, p); p += 12
    name = b[p:p + n].decode(); p += n
    mine[name] = np.frombuffer(b, "<f4", nf * nb * 10, p).reshape(nf, nb, 10); p += nf * nb * 40
misc = big.open_big(os.path.join(G, "big", "miscload.big"))
ref = {}
off = A.decode_with_tool(misc.read("data/anim/OffBoard.abin"), clip="all")
for c in off["clips"]:
    ref.setdefault("OffBoard", {})[c["name"]] = c["frames"].astype(np.float32)
onraw = misc.read("data/anim/OnBoard.abin")
listing = [c[0] for c in A.decode_with_tool(onraw, clip="-1")["clip_list"]]
bad = same = 0
for name, v in mine.items():
    r = ref["OffBoard"].get(name)
    if r is None:
        r = A.decode_with_tool(onraw, clip=str(listing.index(name)))["clips"][0]["frames"].astype(np.float32)
    if r.shape == v.shape and r.tobytes() == v.tobytes():
        same += 1
    else:
        bad += 1
        print("DIFF", name, r.shape, v.shape)
print("clips bit-identical to abin_dump.exe: %d, different: %d" % (same, bad))
