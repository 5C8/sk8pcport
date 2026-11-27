"""Independent check of the .abin conversion (Skate 1 animation databases).

Written from the game's readers, not from the converter: DataBase::SetDBContent walks the
DataHeaderSt chain (sk8/code/anim/DataBase.cpp:91), the clip / pose layouts are those of
shared/animformats.h and shared/animationpart.h, and the frames are decoded as
Scalar_ExtractPackedN does (animcmd/extractpacked.cpp:737): per bone the scale (3 f32), rotation
(QuatDecompress of a u32, or 4 f32) and translation (3 s16 / 8191, or 3 f32; bone 0 of the part
at hierarchy offset 0 always f32) its masks select.

usage: abin_check.py <big-endian dir> <little-endian dir> [--toolkit <SkateToolkit dir>]
Both directories hold the same relative .abin names (the Xbox originals and the converter's PC
output). For every file: the same structure walked in each byte order, every decoded value
identical, rotations unit length, translations bounded; with --toolkit also the SkateToolkit
Skate 1 reader (skate_toolkit/formats/abin.py, written for Skate 1 data on its own) on the
big-endian file against this decoder on the little-endian file.
"""
import math
import os
import struct
import sys

import numpy as np


def walk(d, e):
    """Records and parts of one database in byte order e ('>' or '<')."""
    u32 = lambda o: struct.unpack_from(e + "I", d, o)[0]
    o = 48 if u32(4) == 1 else 0
    recs, hier = [], None
    while u32(o):
        size, typ = u32(o), u32(o + 4)
        recs.append((o, size, typ))
        if typ == 4:
            hier = o + 48
        o += size
    hoffs = []
    if hier is not None:
        nb = struct.unpack_from(e + "H", d, hier)[0]
        np_ = u32(hier + 4)
        hoffs = [u32(hier + 8 + 8 * nb + 36 * i + 28) for i in range(np_)]
    parts = []
    for o, size, typ in recs:
        D = o + 48
        if typ == 2:
            nf = struct.unpack_from(e + "f", d, D + 36)[0]
            bf = u32(D + 52)
            offs = [u32(D + 56 + 4 * i) for i in range((bf >> 8) & 0x1F)]
        elif typ == 3:
            nf = 1.0
            offs = [u32(D + 4 + 4 * i) for i in range(u32(D))]
        else:
            continue
        for x in offs:
            p = D + (x & 0xFFFFFF)
            m = [u32(p + 4 * k) for k in range(6)]
            pbf, so = u32(p + 24), u32(p + 28)
            idx = (pbf >> 25) & 0x1F
            traj = idx < len(hoffs) and hoffs[idx] == 0
            parts.append(dict(rec=o, off=p, m=m, bf=pbf, so=so, frames=int(nf), traj=traj, hier=bool(hoffs)))
    return recs, parts


def bit(m, k, i):
    return (m[k * 2 + (i >> 5)] >> (i & 31)) & 1


def qdec(q):
    a = ((q >> 21) & 0x7FF) * (2 * math.pi / 2047.0) - math.pi
    b = ((q >> 11) & 0x3FF) * (math.pi / 1023.0) - math.pi / 2
    s = (q & 0x7FF) / 2047.0
    return (s * math.cos(b) * math.cos(a), s * math.cos(b) * math.sin(a), s * math.sin(b), math.sqrt(max(0.0, 1 - s * s)))


def decode(d, e, pt):
    """(frames, bones, 10) [s3 q4 t3] of one part, and the per-bone 'is trajectory' flags."""
    bf = pt["bf"]
    nb = ((bf >> 1) & 0x3F) + 1
    fs = (bf >> 7) & 0x3FFFF
    ct, cq = bool(bf & 0x40000000), not (bf & 0x80000000)
    m = pt["m"]

    def size(traj):
        s = 0
        for i in range(nb):
            s += 12 * bit(m, 0, i) + (4 if cq else 16) * bit(m, 1, i)
            if bit(m, 2, i):
                s += 6 if (ct and not (traj and i == 0)) else 12
        return s
    traj = pt["traj"]
    if not pt["hier"]:
        traj = size(True) == fs and size(False) != fs
    if size(traj) != fs:
        raise ValueError("frame size %d != layout %d at 0x%X" % (fs, size(traj), pt["off"]))
    out = np.zeros((pt["frames"], nb, 10))
    out[..., 0:3] = 1
    out[..., 6] = 1
    p = pt["off"] + pt["so"]
    for f in range(pt["frames"]):
        for i in range(nb):
            if bit(m, 0, i):
                out[f, i, 0:3] = struct.unpack_from(e + "3f", d, p)
                p += 12
            if bit(m, 1, i):
                if cq:
                    out[f, i, 3:7] = qdec(struct.unpack_from(e + "I", d, p)[0])
                    p += 4
                else:
                    out[f, i, 3:7] = struct.unpack_from(e + "4f", d, p)
                    p += 16
            if bit(m, 2, i):
                if ct and not (traj and i == 0):
                    out[f, i, 7:10] = np.array(struct.unpack_from(e + "3h", d, p)) / 8191.0
                    p += 6
                else:
                    out[f, i, 7:10] = struct.unpack_from(e + "3f", d, p)
                    p += 12
    return out, traj


def main():
    be_dir, le_dir = sys.argv[1], sys.argv[2]
    toolkit = sys.argv[sys.argv.index("--toolkit") + 1] if "--toolkit" in sys.argv else None
    tk = None
    if toolkit:
        sys.path.insert(0, toolkit)
        from skate_toolkit.formats import abin as tk
    files = []
    for root, _, names in os.walk(be_dir):
        for n in names:
            if n.lower().endswith(".abin"):
                files.append(os.path.relpath(os.path.join(root, n), be_dir))
    files.sort()
    tot = dict(files=0, fail=0, parts=0, values=0, quats=0, tk_parts=0, tk_values=0)
    worst = dict(qerr=0.0, t=0.0, traj=0.0, s=0.0, tk=0.0)
    for rel in files:
        be = open(os.path.join(be_dir, rel), "rb").read()
        le = open(os.path.join(le_dir, rel), "rb").read()
        tot["files"] += 1
        try:
            rb, pb = walk(be, ">")
            rl, pl = walk(le, "<")
            if rb != rl or len(pb) != len(pl):
                raise ValueError("structure differs")
            for a, b in zip(pb, pl):
                va, ta = decode(be, ">", a)
                vb, tb = decode(le, "<", b)
                if ta != tb or va.shape != vb.shape or not np.array_equal(va, vb):
                    raise ValueError("decoded values differ at part 0x%X" % a["off"])
                tot["parts"] += 1
                tot["values"] += vb.size
                if not np.isfinite(vb).all():
                    raise ValueError("non-finite values")
                q = vb[..., 3:7].reshape(-1, 4)
                tot["quats"] += len(q)
                worst["qerr"] = max(worst["qerr"], float(np.abs(np.linalg.norm(q, axis=1) - 1).max()) if len(q) else 0)
                t = np.linalg.norm(vb[..., 7:10], axis=-1)
                if tb:
                    worst["traj"] = max(worst["traj"], float(t[:, 0].max()))
                    t = t[:, 1:]
                if t.size:
                    worst["t"] = max(worst["t"], float(t.max()))
                worst["s"] = max(worst["s"], float(np.abs(vb[..., 0:3]).max()))
            if tk is not None:
                db = tk.Database(be) if any(r[2] == 4 for r in rb) else None
                if db is not None:
                    by_off = {p["off"]: p for p in pl}
                    for c in db.clips + db.poses:
                        nf = getattr(c, "num_frames", 1)
                        for part in c.parts:
                            if not part.sk81:
                                continue
                            fs = ((part.header >> 7) & 0x3FFFF)
                            if fs >= 512:      # the toolkit reads the frame size from 8 bits
                                continue
                            ref = tk.sk81_frames(part, nf)
                            mine, _ = decode(le, "<", by_off[part.offset])
                            dif = float(np.abs(ref - mine).max()) if ref.size else 0.0
                            worst["tk"] = max(worst["tk"], dif)
                            tot["tk_parts"] += 1
                            tot["tk_values"] += ref.size
        except Exception as ex:      # noqa: BLE001
            tot["fail"] += 1
            print("FAIL %s: %s" % (rel, ex))
    print("files %(files)d failed %(fail)d parts %(parts)d values %(values)d rotations %(quats)d" % tot)
    print("max | |q| - 1 | %.3g, max |t| bone %.3f m, max |t| trajectory %.1f m, max |s| %.3f" %
          (worst["qerr"], worst["t"], worst["traj"], worst["s"]))
    if tk is not None:
        print("toolkit Skate 1 reader (BE) vs this decoder (LE): %d parts, %d values, max diff %.3g" %
              (tot["tk_parts"], tot["tk_values"], worst["tk"]))
    return 1 if tot["fail"] else 0


if __name__ == "__main__":
    sys.exit(main())
