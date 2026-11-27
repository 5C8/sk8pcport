#!/usr/bin/env python3
"""Numeric check of the hand-written post-FX pixel shaders against the Xbox microcode.

A small interpreter executes the microcode (same decode as xenos_disasm.py) with random constants, random uv and
a procedural texture function. Each hand-written shader has a Python transcription below (kept line for line with
the .psh in port/shaders/postfx/src); both must agree to 1e-4 on 200 random inputs.

This checks the reading of the microcode (swizzles, weights, channel order, saturate), not dxc or the GPU.
"""
import math
import os
import random
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import xenos_shader as xs  # noqa: E402
import xenos_disasm as xd  # noqa: E402

XBOX = os.path.join(ROOT, "source", "sk8", "code", "render", "rpostfx", "shaders", "xbox360")


def tex(k, u, v):
    """Procedural RGBA 'texture' k, smooth, in 0..1."""
    return [0.5 + 0.5 * math.sin(3.1 * u * (c + 1) + 1.7 * v * (k + 2) + 0.9 * c + 0.37 * k) for c in range(4)]


def sat(x):
    if x != x:
        return 0.0  # NaN -> 0 (Xenos clamp)
    return min(max(x, 0.0), 1.0)


_F32 = struct.Struct("<f")


def r32(x):
    """Round to float32 (the GPU's precision); inf / NaN pass through."""
    try:
        return _F32.unpack(_F32.pack(x))[0]
    except (OverflowError, struct.error):
        return math.copysign(float("inf"), x) if x == x else x


def lmul(a, b):
    """Xenos multiply (Direct3D 9 rule, xenia's emulation): 0 * anything = 0, also for inf / NaN."""
    if a == 0.0 or b == 0.0:
        return 0.0
    return a * b


def _exp2(a):
    try:
        return 2.0 ** a
    except OverflowError:
        return float("inf")


def _log2(a):
    if a == 0.0:
        return float("-inf")
    if a < 0.0 or a != a:
        return float("nan")
    return math.log2(a)


def _rcp(a):
    if a == 0.0:
        return math.copysign(float("inf"), a)
    return 1.0 / a


def _floor(a):
    return math.floor(a) if math.isfinite(a) else a


class Machine:
    def __init__(self, shader, consts, texfn=None, fp32=False):
        self.texfn = texfn
        self.fp32 = fp32
        self.s = shader
        self.w = shader.ucode_words()
        self.c = dict(consts)
        for r, v in xd.literal_constants(shader).items():
            self.c[r] = list(v)
        self.r = [[0.0] * 4 for _ in range(64)]
        self.ps = 0.0
        self.p0 = False
        self.out = [0.0] * 4
        self.fetches = 0

    def operand(self, w0, w1, w2, i):
        sh = {1: 16, 2: 8, 3: 0}[i]
        reg = (w2 >> sh) & 0xFF
        swiz = (w1 >> sh) & 0xFF
        neg = (w1 >> {1: 26, 2: 25, 3: 24}[i]) & 1
        if (w2 >> {1: 31, 2: 30, 3: 29}[i]) & 1:
            v = self.r[reg & 0x3F]
            ab = bool(reg & 0x80)
        else:
            v = self.c.get(reg, [0.0] * 4)
            ab = bool(w0 & 0x80)
        o = [v[(j + ((swiz >> (2 * j)) & 3)) & 3] for j in range(4)]
        if ab:
            o = [abs(x) for x in o]
        if neg:
            o = [-x for x in o]
        return o

    def alu(self, w0, w1, w2):
        vdest, sdest = w0 & 0x3F, (w0 >> 8) & 0x3F
        srel = (w0 >> 14) & 1
        export = (w0 >> 15) & 1
        vmask, smask = (w0 >> 16) & 15, (w0 >> 20) & 15
        vclamp, sclamp = (w0 >> 24) & 1, (w0 >> 25) & 1
        sop, vop = (w0 >> 26) & 0x3F, (w2 >> 24) & 0x1F
        if (w1 >> 28) & 1 and self.p0 != bool((w1 >> 27) & 1):
            return
        vname, vn = xd.VECTOR[vop]
        a = [self.operand(w0, w1, w2, i + 1) for i in range(vn)]
        if vname == "add":
            v = [x + y for x, y in zip(a[0], a[1])]
        elif vname == "mul":
            v = [lmul(x, y) for x, y in zip(a[0], a[1])]
        elif vname == "max":
            v = [x if x >= y else y for x, y in zip(a[0], a[1])]
        elif vname == "min":
            v = [x if x < y else y for x, y in zip(a[0], a[1])]
        elif vname == "mad":
            v = [lmul(x, y) + z for x, y, z in zip(a[0], a[1], a[2])]
        elif vname == "floor":
            v = [_floor(x) for x in a[0]]
        elif vname == "frc":
            v = [x - _floor(x) for x in a[0]]
        elif vname == "dp4":
            v = [sum(lmul(x, y) for x, y in zip(a[0], a[1]))] * 4
        elif vname == "dp3":
            v = [sum(lmul(x, y) for x, y in zip(a[0][:3], a[1][:3]))] * 4
        elif vname == "dp2add":
            v = [lmul(a[0][0], a[1][0]) + lmul(a[0][1], a[1][1]) + a[2][0]] * 4
        elif vname in ("cndeq", "cndge", "cndgt"):
            f = {"cndeq": lambda x: x == 0, "cndge": lambda x: x >= 0, "cndgt": lambda x: x > 0}[vname]
            v = [y if f(x) else z for x, y, z in zip(a[0], a[1], a[2])]
        elif vname in ("seq", "sgt", "sge", "sne"):
            f = {"seq": lambda x, y: x == y, "sgt": lambda x, y: x > y, "sge": lambda x, y: x >= y, "sne": lambda x, y: x != y}[vname]
            v = [1.0 if f(x, y) else 0.0 for x, y in zip(a[0], a[1])]
        else:
            raise NotImplementedError(vname)
        if self.fp32:
            v = [r32(x) for x in v]
        if vclamp:
            v = [sat(x) for x in v]
        sname, sn, two = xd.SCALAR[sop]
        s = None
        if sn == 1:
            o = self.operand(w0, w1, w2, 3)
            sa, sb = o[3], o[0]
        elif sn == 2:
            swiz = w1 & 0xFF
            cv = self.c.get(w2 & 0xFF, [0.0] * 4)
            treg = (sop & 1) | (((w2 >> 29) & 1) << 1) | (swiz & 0x3C)
            sa = cv[(3 + ((swiz >> 6) & 3)) & 3]
            sb = self.r[treg][swiz & 3]
            if w0 & 0x80:
                sa, sb = abs(sa), abs(sb)
            if (w1 >> 24) & 1:
                sa, sb = -sa, -sb
        ps = self.ps
        table = {"adds": lambda: sa + sb, "adds_prev": lambda: sa + ps, "muls": lambda: lmul(sa, sb),
                 "muls_prev": lambda: lmul(sa, ps), "maxs": lambda: sa if sa >= sb else sb,
                 "mins": lambda: sa if sa < sb else sb,
                 "rcp": lambda: _rcp(sa), "floors": lambda: _floor(sa),
                 "subs": lambda: sa - sb, "subs_prev": lambda: sa - ps,
                 "sqrt": lambda: math.sqrt(sa) if sa >= 0 else float("nan"),
                 "mulsc": lambda: lmul(sa, sb), "addsc": lambda: sa + sb, "subsc": lambda: sa - sb,
                 "exp": lambda: _exp2(sa), "log": lambda: _log2(sa), "retain_prev": lambda: ps}
        if sname == "setp_gt":
            self.p0 = sa > 0.0
            s = 0.0 if self.p0 else 1.0
        elif sname not in table:
            raise NotImplementedError(sname)
        else:
            s = table[sname]()
        if self.fp32:
            s = r32(s)
        if sclamp:
            s = sat(s)
        if export:
            c1 = vmask & smask
            c0 = (15 & ~(vmask | smask)) if srel else 0
            vm, sm = vmask & ~smask, smask & ~vmask
            dv = ds = self.out
        else:
            c0 = c1 = 0
            vm, sm = vmask, smask
            dv, ds = self.r[vdest], self.r[sdest]
        for i in range(4):
            if vm & (1 << i):
                dv[i] = v[i]
        for i in range(4):
            if sm & (1 << i):
                ds[i] = s
            if c0 & (1 << i):
                dv[i] = 0.0
            if c1 & (1 << i):
                dv[i] = 1.0
        if sname != "retain_prev":
            self.ps = s

    def fetch(self, w0, w1, w2):
        if (w0 & 0x1F) != 1:
            raise NotImplementedError("fetch op")
        if (w1 >> 31) & 1 and self.p0 != bool((w2 >> 31) & 1):
            return
        src, dst = (w0 >> 5) & 0x3F, (w0 >> 12) & 0x3F
        ssw = (w0 >> 26) & 0x3F
        u, v, ww = self.r[src][ssw & 3], self.r[src][(ssw >> 2) & 3], self.r[src][(ssw >> 4) & 3]
        if self.texfn is not None:
            t = self.texfn((w0 >> 20) & 0x1F, u, v, ww)
        else:
            t = tex((w0 >> 20) & 0x1F, u, v)
        self.fetches += 1
        dsw = w1 & 0xFFF
        for i in range(4):
            c = (dsw >> (3 * i)) & 7
            if c < 4:
                self.r[dst][i] = t[c]
            elif c == 4:
                self.r[dst][i] = 0.0
            elif c == 5:
                self.r[dst][i] = 1.0

    def run(self, uv):
        for u, i, reg, mask in self.s.ps_inputs:
            self.r[reg][0], self.r[reg][1] = uv
        w = self.w
        end = len(w)
        i = 0
        cfs = []
        while i + 2 < end:
            d0, d1, d2 = w[i], w[i + 1], w[i + 2]
            for a, b in [(d0, d1 & 0xFFFF), (((d1 >> 16) | (d2 << 16)) & 0xFFFFFFFF, d2 >> 16)]:
                op = (b >> 12) & 15
                cfs.append((op, a, b))
                if op in (1, 2, 5, 6) and (a >> 12) & 7:
                    end = min(end, (a & 0xFFF) * 3)
            i += 3
        for op, a, b in cfs:
            if op in (1, 2, 5, 6):
                addr, count, seq = a & 0xFFF, (a >> 12) & 7, (a >> 16) & 0xFFF
                if op in (5, 6) and self.p0 != bool((b >> 10) & 1):
                    if op == 6:
                        break
                    continue
                for k in range(count):
                    o = (addr + k) * 3
                    (self.fetch if (seq >> (2 * k)) & 1 else self.alu)(w[o], w[o + 1], w[o + 2])
                if op in (2, 6):
                    break
            elif op not in (0, 12):
                raise NotImplementedError("control flow")
        return self.out


# ---- Python transcriptions of the hand-written shaders: f(uv, C) -> rgba, C[name] = list of float4 rows
def add(a, b):
    return [x + y for x, y in zip(a, b)]


def mul(a, k):
    return [x * k for x in a]


def T(k, uv, off=(0, 0)):
    return tex(k, uv[0] + off[0], uv[1] + off[1])


def ref_quad(uv, C):
    return T(0, uv)[:3] + [1.0]


def ref_basictex(uv, C):
    return T(0, uv)


def ref_showalpha(uv, C):
    a = T(0, uv)[3]
    return [a, a, a, 0.0]


def _sum4(uv, C):
    s = [0.0] * 4
    for i in range(4):
        s = add(s, T(0, uv, C["sampleOffsets"][i][:2]))
    return s


def ref_tap4(uv, C):
    return mul(_sum4(uv, C), 0.25)[:3] + [1.0]


def ref_tap4_alphalum(uv, C):
    return [sat(x) for x in mul(_sum4(uv, C), 0.25)]


def ref_tap4_minusthreshold(uv, C):
    s = _sum4(uv, C)
    avg = mul(s, 0.25)
    lum = s[0] * 0.0375 + s[1] * 0.0625 + s[2] * 0.025
    cw = C["coefficients"][0][3]
    k = sat((avg[3] - cw) * (1.0 / (1.0000001 - cw)))
    return [sat(avg[0] * k), sat(avg[1] * k), sat(avg[2] * k), sat((s[3] * 0.5 + 1.0) * lum)]


def _tap9(uv, C):
    rows = C["sampleOffsets4x4_1"] + C["sampleOffsets4x4_2"] + C["sampleOffsets4_1"]
    c = [0.0] * 4
    for r in rows:
        c = add(c, mul(T(0, uv, r[:2]), r[2]))
    return c


def ref_tap9(uv, C):
    return _tap9(uv, C)


def ref_tap9_combined3(uv, C):
    g = C["g_BloomMultiply"][0]
    return [sat(x * g[0] + y * g[1]) for x, y in zip(_tap9(uv, C), T(1, uv))]


def ref_tap16(uv, C):
    c = [0.0] * 3
    for m in (1, 2, 3, 4):
        for r in C["sampleOffsets_%d" % m]:
            c = add(c, mul(T(0, uv, r[:2])[:3], r[2]))
    return c + [1.0]


def ref_vblur0(uv, C):
    t = T(0, uv, (0.0009765625, 0.0009765625))
    return [t[0], t[1], 0.0, 0.0]


def ref_hblur0(uv, C):
    t = T(0, uv)
    b = [math.floor(x * 255.0 + 0.5) for x in (t[3], t[0], t[1])]
    d = b[2] * 5.96046519e-08 + b[0] * 0.00390625047 + b[1] * 1.52587909e-05
    return [d, t[2], 0.0, 0.0]


REFS = {"quad_ps": ref_quad, "basictex_ps": ref_basictex, "showalpha_tex_ps": ref_showalpha, "tap4_ps": ref_tap4,
        "tap4_minusthreshold_alphalum_ps": ref_tap4_alphalum, "tap4_minusthreshold_ps": ref_tap4_minusthreshold,
        "tap9_ps": ref_tap9, "tap9_combined3_ps": ref_tap9_combined3, "tap16_ps": ref_tap16,
        "variance_vblur_0_ps": ref_vblur0, "variance_hblur_0_ps": ref_hblur0}


def verify(name, n=200, seed=1234):
    sym, data = xs.from_c_array(open(os.path.join(XBOX, name + ".h"), "r", encoding="latin-1").read())
    s = xs.XenosShader(data)
    rnd = random.Random(seed)
    worst = 0.0
    fetches = 0
    for _ in range(n):
        consts, C = {}, {}
        for c in s.constants:
            if c.regset != 2:
                continue
            rows = []
            for k in range(c.count):
                # offsets small, weights / coefficients in 0..1
                row = [rnd.uniform(-0.05, 0.05), rnd.uniform(-0.05, 0.05), rnd.uniform(0, 0.4), rnd.uniform(0, 0.9)]
                if c.name in ("g_BloomMultiply",):
                    row = [rnd.uniform(0, 2) for _ in range(4)]
                consts[c.index + k] = row
                rows.append(row)
            C[c.name] = rows
        uv = (rnd.uniform(0, 1), rnd.uniform(0, 1))
        m = Machine(s, consts)
        got = m.run(uv)
        fetches = m.fetches
        want = REFS[name](uv, C)
        worst = max(worst, max(abs(x - y) for x, y in zip(got, want)))
    return worst, fetches


def main():
    bad = 0
    for name in sorted(REFS):
        worst, fetches = verify(name)
        ok = worst < 1e-4
        bad += not ok
        print("%-36s taps %2d  max abs error %.3g  %s" % (name, fetches, worst, "OK" if ok else "MISMATCH"))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
