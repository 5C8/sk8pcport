#!/usr/bin/env python3
"""Mechanical Xenos microcode -> HLSL translation (design 5.7 option B).

One HLSL statement group per ALU / fetch instruction over `float4 r0..rN`, the previous scalar result `ps` and the
predicate `p0`. Constants are referred to by their CTAB names, so the output goes through prep_shader.py like any
other source and lands on the original registers. The output is in the D3D9 dialect the prep tool reads.

Exact per instruction except:
  * D3D9 "legacy multiply" (0 * inf = 0) is not reproduced;
  * fetch-instruction filter overrides are not expressible (none occur in the 26 post-FX programs);
  * only the opcodes that occur in those programs are implemented; anything else raises.

Usage: ucode_to_hlsl.py <xbox360 header.h> [-o out.psh]       or      --all  (writes port/shaders/postfx/src/*.psh
       for every program that has no hand-written source there; files it wrote earlier are refreshed)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import xenos_shader as xs  # noqa: E402
import xenos_disasm as xd  # noqa: E402

MARK = "// MECHANICAL TRANSLATION"

# Literal constants that are texel sizes of the console's 1280x720 (or 640x360) targets: tap offsets of the
# 2x2 downsamples (+0.5 / +1.5 texels of the full size source) and the depth fetch half a texel in. They are
# computed from the bound texture's size instead, so the taps land on the same texels at any render size
# (docs/postfx_verification.md 6). symbol -> {literal register: (sampler, [(axis, texels) or None per component])}.
RES_LITERALS = {
    "dofdownsample_PS": {254: ("screen_texture", [("v", 1.5), ("v", 0.5), ("u", 0.5), ("u", 1.5)])},
    "motionblurdownsample_PS": {254: ("screen_texture", [("v", 1.5), ("v", 0.5), ("u", 0.5), None]),
                                255: ("screen_texture", [None, None, None, ("u", 1.5)])},
    "motionblurdofdownsample_PS": {252: ("screen_texture", [None, None, None, ("u", 1.5)]),
                                   255: ("screen_texture", [("v", 1.5), ("v", 0.5), ("u", 0.5), None])},
    "tap9motionblur_PS": {255: ("depth_texture", [("u", 0.5), ("v", 0.5), None, None])},
    "tap9dofmotionblur_PS": {254: ("depth_texture", [("u", 0.5), ("v", 0.5), None, None])},
}
XYZW = "xyzw"


class Emit:
    def __init__(self, shader, symbol):
        self.s = shader
        self.sym = symbol
        self.w = shader.ucode_words()
        self.lit = xd.literal_constants(shader)
        self.max_reg = 0
        self.body = []
        self.used_lit = set()
        self.n = 0
        self.float_consts = [c for c in shader.constants if c.regset == 2]
        self.samplers = {c.index: c for c in shader.constants if c.regset == 3}

    def const(self, reg):
        for c in self.float_consts:
            if c.index <= reg < c.index + c.count:
                k = reg - c.index
                if c.cls == 2:                       # matrix rows
                    return "%s[%d]" % (c.name, k)
                if c.cls == 3:                       # matrix columns
                    return "transpose(%s)[%d]" % (c.name, k)
                if c.elements > 1:
                    return "%s[%d]" % (c.name, k)
                return c.name
        if reg in self.lit:
            self.used_lit.add(reg)
            return "L%d" % reg
        return "float4(0, 0, 0, 0) /* c%d undefined */" % reg

    def reg(self, n):
        self.max_reg = max(self.max_reg, n)
        return "r%d" % n

    def src(self, w0, w1, w2, i, comps):
        sh = {1: 16, 2: 8, 3: 0}[i]
        reg = (w2 >> sh) & 0xFF
        swiz = (w1 >> sh) & 0xFF
        neg = (w1 >> {1: 26, 2: 25, 3: 24}[i]) & 1
        is_temp = (w2 >> {1: 31, 2: 30, 3: 29}[i]) & 1
        if is_temp:
            if reg & 0x40:
                raise NotImplementedError("loop-relative register")
            name = self.reg(reg & 0x3F)
            absolute = bool(reg & 0x80)
        else:
            n_prev_const = sum(1 for k in range(1, i) if not (w2 >> {1: 31, 2: 30, 3: 29}[k]) & 1)
            if (w1 >> (31 if n_prev_const == 0 else 30)) & 1:
                raise NotImplementedError("relative constant addressing")
            name = self.const(reg)
            absolute = bool(w0 & 0x80)
        comp = lambda j: XYZW[(j + ((swiz >> (2 * j)) & 3)) & 3]
        sw = "".join(comp(j) for j in comps)
        t = "%s.%s" % (name if name[0] in "rL" or name.isidentifier() else "(%s)" % name, sw)
        if absolute:
            t = "abs(%s)" % t
        if neg:
            t = "(-%s)" % t
        return t

    def write(self, dest, mask, value, is_scalar, out):
        if not mask:
            return
        m = "".join(XYZW[i] for i in range(4) if mask & (1 << i))
        if is_scalar:
            out.append("%s.%s = %s;" % (dest, m, value) if len(m) == 1 else "%s.%s = (%s).%s;" % (dest, m, value, "x" * len(m)))
        else:
            out.append("%s.%s = %s.%s;" % (dest, m, value, m))

    def alu(self, w0, w1, w2, addr):
        vdest, vrel = w0 & 0x3F, (w0 >> 6) & 1
        sdest, srel = (w0 >> 8) & 0x3F, (w0 >> 14) & 1
        export = (w0 >> 15) & 1
        vmask, smask = (w0 >> 16) & 15, (w0 >> 20) & 15
        vclamp, sclamp = (w0 >> 24) & 1, (w0 >> 25) & 1
        sop = (w0 >> 26) & 0x3F
        vop = (w2 >> 24) & 0x1F
        predicated, pcond = (w1 >> 28) & 1, (w1 >> 27) & 1
        c0mask = c1mask = 0
        if export:
            c1mask = vmask & smask
            if srel:
                c0mask = 15 & ~(vmask | smask)
            vm, sm = vmask & ~smask, smask & ~vmask
            if self.s.is_vertex:
                vd = "oPos" if vdest == 62 else "o%d" % vdest
            else:
                if vdest > 3:
                    raise NotImplementedError("export %d" % vdest)
                vd = "oC%d" % vdest
            sd = vd
        else:
            if vrel or srel:
                raise NotImplementedError("relative destination")
            vm, sm = vmask, smask
            vd = self.reg(vdest) if vm else None
            sd = self.reg(sdest) if sm else None
        vname, vn = xd.VECTOR[vop]
        sname, sn, two = xd.SCALAR[sop]
        k = self.n
        self.n += 1
        pre, post = [], []
        # ---- vector
        need_v = bool(vm) or vname.startswith("kill")
        if need_v:
            a = [self.src(w0, w1, w2, i + 1, range(4)) for i in range(vn)]
            if vname == "add":
                e = "%s + %s" % (a[0], a[1])
            elif vname == "mul":
                e = "%s * %s" % (a[0], a[1])
            elif vname == "max":
                e = a[0] if a[0] == a[1] else "max(%s, %s)" % (a[0], a[1])
            elif vname == "min":
                e = "min(%s, %s)" % (a[0], a[1])
            elif vname in ("seq", "sgt", "sge", "sne"):
                e = "float4(%s %s %s)" % (a[0], {"seq": "==", "sgt": ">", "sge": ">=", "sne": "!="}[vname], a[1])
            elif vname == "frc":
                e = "frac(%s)" % a[0]
            elif vname == "trunc":
                e = "trunc(%s)" % a[0]
            elif vname == "floor":
                e = "floor(%s)" % a[0]
            elif vname == "mad":
                e = "%s * %s + %s" % (a[0], a[1], a[2])
            elif vname in ("cndeq", "cndge", "cndgt"):
                e = "ucode_cnd(%s %s 0.0, %s, %s)" % (a[0], {"cndeq": "==", "cndge": ">=", "cndgt": ">"}[vname], a[1], a[2])
            elif vname == "dp4":
                e = "dot(%s, %s).xxxx" % (a[0], a[1])
            elif vname == "dp3":
                e = "dot((%s).xyz, (%s).xyz).xxxx" % (a[0], a[1])
            elif vname == "dp2add":
                e = "(dot((%s).xy, (%s).xy) + (%s).x).xxxx" % (a[0], a[1], a[2])
            elif vname == "max4":
                e = "max(max((%s).x, (%s).y), max((%s).z, (%s).w)).xxxx" % (a[0], a[0], a[0], a[0])
            else:
                raise NotImplementedError("vector op %s" % vname)
            if vclamp:
                e = "saturate(%s)" % e
            pre.append("float4 v%d = %s;" % (k, e))
            self.write(vd, vm, "v%d" % k, False, post)
        # ---- scalar
        if sm or sname != "retain_prev":
            if sn == 1:
                if two:
                    a = self.src(w0, w1, w2, 3, [3])
                    b = self.src(w0, w1, w2, 3, [0])
                else:
                    a = self.src(w0, w1, w2, 3, [3])
                    b = None
            elif sn == 2:
                swiz = w1 & 0xFF
                creg = w2 & 0xFF
                ca = XYZW[(3 + ((swiz >> 6) & 3)) & 3]
                cb = XYZW[(swiz & 3) & 3]
                treg = (sop & 1) | (((w2 >> 29) & 1) << 1) | (swiz & 0x3C)
                cn = self.const(creg)
                a = "%s.%s" % (cn if cn.isidentifier() or cn[0] == "L" else "(%s)" % cn, ca)
                b = "%s.%s" % (self.reg(treg), cb)
                if w0 & 0x80:
                    a, b = "abs(%s)" % a, "abs(%s)" % b
                if (w1 >> 24) & 1:
                    a, b = "(-%s)" % a, "(-%s)" % b
            else:
                a = b = None
            tbl = {"adds": "%s + %s" % (a, b), "adds_prev": "%s + ps" % a, "muls": "%s * %s" % (a, b),
                   "muls_prev": "%s * ps" % a, "maxs": "max(%s, %s)" % (a, b), "mins": "min(%s, %s)" % (a, b),
                   "seqs": "float(%s == 0.0)" % a, "sgts": "float(%s > 0.0)" % a, "sges": "float(%s >= 0.0)" % a,
                   "snes": "float(%s != 0.0)" % a, "frcs": "frac(%s)" % a, "truncs": "trunc(%s)" % a,
                   "floors": "floor(%s)" % a, "exp": "exp2(%s)" % a, "log": "log2(%s)" % a, "rcp": "ucode_rcp(%s)" % a,
                   "rcpc": "ucode_rcp(%s)" % a, "rcpf": "ucode_rcp(%s)" % a, "rsq": "rsqrt(%s)" % a,
                   "subs": "%s - %s" % (a, b), "subs_prev": "%s - ps" % a, "sqrt": "sqrt(%s)" % a,
                   "mulsc": "%s * %s" % (a, b), "addsc": "%s + %s" % (a, b), "subsc": "%s - %s" % (a, b),
                   "sin": "sin(%s)" % a, "cos": "cos(%s)" % a, "retain_prev": "ps"}
            if sname == "setp_gt":
                pre.append("bool np%d = %s > 0.0;" % (k, a))
                pre.append("float s%d = np%d ? 0.0 : 1.0;" % (k, k))
                post.append("p0 = np%d;" % k)
            elif sname in tbl:
                e = tbl[sname]
                if sclamp:
                    e = "saturate(%s)" % e
                pre.append("float s%d = %s;" % (k, e))
            else:
                raise NotImplementedError("scalar op %s" % sname)
            self.write(sd, sm, "s%d" % k, True, post)
            post.append("ps = s%d;" % k)
        if c0mask:
            post.append("%s.%s = 0.0;" % (vd, "".join(XYZW[i] for i in range(4) if c0mask & (1 << i))))
        if c1mask:
            post.append("%s.%s = 1.0;" % (vd, "".join(XYZW[i] for i in range(4) if c1mask & (1 << i))))
        return self.guard(pre + post, predicated, pcond)

    def guard(self, stmts, predicated, pcond):
        if not stmts:
            return []
        if predicated:
            return ["if (%sp0) { %s }" % ("" if pcond else "!", " ".join(stmts))]
        return ["{ %s }" % " ".join(stmts)]

    def fetch(self, w0, w1, w2, addr):
        op = w0 & 0x1F
        src, dst = (w0 >> 5) & 0x3F, (w0 >> 12) & 0x3F
        dsw = w1 & 0xFFF
        k = self.n
        self.n += 1
        if op == 0:
            raise NotImplementedError("vfetch in the mechanical path (vertex shaders are hand-written)")
        if op != 1:
            raise NotImplementedError("fetch op %d" % op)
        const = (w0 >> 20) & 0x1F
        ssw = (w0 >> 26) & 0x3F
        dim = (w2 >> 14) & 3
        ncomp = [1, 2, 3, 3][dim]
        sstr = "".join(XYZW[(ssw >> (2 * i)) & 3] for i in range(ncomp))
        for name, sh in (("MagFilter", 12), ("MinFilter", 14), ("MipFilter", 16)):
            if (w1 >> sh) & 3 != 3:
                raise NotImplementedError("fetch filter override")
        if (w1 >> 29) & 1 or (w2 & 1) or ((w2 >> 2) & 0x7F) or ((w2 >> 16) & 0x7FFF) or (w0 >> 25) & 1:
            raise NotImplementedError("fetch options (register LOD / gradients / bias / offsets)")
        smp = self.samplers.get(const)
        if smp is None:
            raise NotImplementedError("fetch constant %d has no CTAB sampler" % const)
        fn = ["tex2D", "tex2D", "tex3D", "texCUBE"][dim]
        stmts = ["float4 t%d = %s(%s, %s.%s);" % (k, fn, smp.name, self.reg(src), sstr)]
        d = self.reg(dst)
        for i in range(4):
            c = (dsw >> (3 * i)) & 7
            if c < 4:
                stmts.append("%s.%s = t%d.%s;" % (d, XYZW[i], k, XYZW[c]))
            elif c == 4:
                stmts.append("%s.%s = 0.0;" % (d, XYZW[i]))
            elif c == 5:
                stmts.append("%s.%s = 1.0;" % (d, XYZW[i]))
        predicated, pcond = (w1 >> 31) & 1, (w2 >> 31) & 1
        return self.guard(stmts, predicated, pcond)

    def run(self):
        w = self.w
        cfs = []
        end = len(w)
        i = 0
        while i + 2 < end:
            d0, d1, d2 = w[i], w[i + 1], w[i + 2]
            for a, b in [(d0, d1 & 0xFFFF), (((d1 >> 16) | (d2 << 16)) & 0xFFFFFFFF, d2 >> 16)]:
                op = (b >> 12) & 15
                cfs.append((op, a, b))
                if op in (1, 2, 3, 4, 5, 6, 13, 14) and (a >> 12) & 7:
                    end = min(end, (a & 0xFFF) * 3)
            i += 3
        B = self.body
        done = False
        for op, a, b in cfs:
            if done:
                break
            if op in (1, 2, 5, 6, 13, 14):
                addr, count, seq = a & 0xFFF, (a >> 12) & 7, (a >> 16) & 0xFFF
                block = []
                for k in range(count):
                    o = (addr + k) * 3
                    is_fetch = (seq >> (2 * k)) & 1
                    stm = (self.fetch if is_fetch else self.alu)(w[o], w[o + 1], w[o + 2], addr + k)
                    for st in stm:
                        block.append("/* %3d */ %s" % (addr + k, st))
                if op in (5, 6, 13, 14):
                    B.append("    if (%sp0)" % ("" if (b >> 10) & 1 else "!"))
                    B.append("    {")
                    B.extend("        " + x for x in block)
                    B.append("    }")
                else:
                    B.extend("    " + x for x in block)
                if op in (2, 6, 14):
                    done = True
            elif op in (0, 12):
                pass
            else:
                raise NotImplementedError("control flow %s" % xd.CF_NAMES[op])

    def text(self):
        s = self.s
        if s.is_vertex:
            raise NotImplementedError("vertex shaders are hand-written")
        self.run()
        L = [MARK + " of the Xbox 360 microcode array %s (port/shaders/tools/ucode_to_hlsl.py)." % self.sym,
             "// One statement group per instruction; see port/shaders/postfx/disasm for the listing. Not hand-edited:",
             "// re-running the tool overwrites this file. Replace it with a hand-written source to take it over.",
             "// Unverified against an Xbox capture. Textures that the Xbox samples as raw D24S8 bytes (depth / stencil",
             "// / variance source) are still decoded the Xbox way here: see docs/shader_build_status.md.", ""]
        for c in sorted(s.constants, key=lambda c: (c.regset, c.index)):
            if c.regset == 2:
                if c.cls in (2, 3):
                    L.append("%s float%dx%d %s;" % ("row_major" if c.cls == 2 else "column_major", c.rows, c.cols, c.name))
                elif c.elements > 1:
                    L.append("float4 %s[%d];" % (c.name, c.elements))
                else:
                    L.append("float4 %s;" % c.name)
            elif c.regset == 3:
                L.append("%s %s;" % ({13: "sampler3D", 14: "samplerCUBE"}.get(c.type, "sampler"), c.name))
            else:
                raise NotImplementedError("bool/int constant")
        L.append("")
        res = RES_LITERALS.get(self.sym, {})
        for r in sorted(self.used_lit):
            if r in res:
                L.append("static float4 L%d;  // texel sizes: set from %s's size in main" % (r, res[r][0]))
            else:
                L.append("static const float4 L%d = float4(%s);" % (r, ", ".join(repr(float(v)) for v in self.lit[r])))
        L.append("")
        L.append("float4 ucode_cnd(bool4 m, float4 a, float4 b) { return float4(m.x ? a.x : b.x, m.y ? a.y : b.y, m.z ? a.z : b.z, m.w ? a.w : b.w); }")
        L.append("float ucode_rcp(float a) { return 1.0 / a; }")
        L.append("")
        L.append("struct PS_IN\n{")
        widths = {}
        for u, i, reg, mask in s.ps_inputs:
            sem = "%s%d" % (xs.USAGE_NAMES[u], i)
            L.append("    float4 i%d : %s;" % (reg, sem))
        L.append("};")
        L.append("")
        L.append("float4 main(PS_IN In) : COLOR\n{")
        for n in range(self.max_reg + 1):
            L.append("    float4 r%d = float4(0, 0, 0, 0);" % n)
        L.append("    float4 oC0 = float4(0, 0, 0, 0);")
        L.append("    float ps = 0.0;")
        L.append("    bool p0 = false;")
        for u, i, reg, mask in s.ps_inputs:
            m = "".join(XYZW[k] for k in range(4) if mask & (1 << k))
            L.append("    r%d.%s = In.i%d.%s;" % (reg, m, reg, m))
        for r in sorted(self.used_lit):
            if r not in res:
                continue
            smp, comps = res[r]
            parts = []
            for k, cmp in enumerate(comps):
                if cmp is None:
                    parts.append(repr(float(self.lit[r][k])))
                else:
                    axis, texels = cmp
                    parts.append("%r / tex_%s" % (float(texels), "w" if axis == "u" else "h"))
            L.append("    { float tex_w, tex_h; %s_t.GetDimensions(tex_w, tex_h); L%d = float4(%s); }" % (smp, r, ", ".join(parts)))
        L.extend(self.body)
        L.append("    return oC0;")
        L.append("}")
        return "\n".join(L) + "\n"


def translate(header_path):
    sym, data = xs.from_c_array(open(header_path, "r", encoding="latin-1").read())
    return Emit(xs.XenosShader(data), sym).text()


def main():
    args = sys.argv[1:]
    src = os.path.join(ROOT, "source", "sk8", "code", "render", "rpostfx", "shaders", "xbox360")
    out = os.path.join(ROOT, "port", "shaders", "postfx", "src")
    if args and args[0] == "--all":
        os.makedirs(out, exist_ok=True)
        for fn in sorted(os.listdir(src)):
            if not fn.endswith("_ps.h"):
                continue
            dst = os.path.join(out, fn[:-2] + ".psh")
            if os.path.exists(dst) and not open(dst).read().startswith(MARK):
                print("%-36s hand-written, kept" % fn)
                continue
            try:
                text = translate(os.path.join(src, fn))
            except NotImplementedError as e:
                print("%-36s NOT TRANSLATED: %s" % (fn, e))
                continue
            with open(dst, "w", newline="\n") as f:
                f.write(text)
            print("%-36s mechanical -> %s" % (fn, os.path.basename(dst)))
        return
    text = translate(args[0])
    if len(args) > 2 and args[1] == "-o":
        with open(args[2], "w", newline="\n") as f:
            f.write(text)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
