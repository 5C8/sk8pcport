#!/usr/bin/env python3
"""Minimal Xenos (Xbox 360) shader microcode disassembler.

Instruction formats: rexglue SDK include/rex/graphics/format/ucode.h (BSD-3, derived from Xenia) and the XDK
container structs in xenonsdk private/d3d9/ucode.h. Semantics of the operand selection follow the SDK's
translator.cpp (ParseAluInstruction*).

Usage:
  xenos_disasm.py <file.h | file.vsh.o | file.psh.o> [...]       print to stdout
  xenos_disasm.py --postfx                                       dump the 26 post-FX arrays to
                                                                 port/shaders/postfx/disasm/<name>.txt
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import xenos_shader as xs  # noqa: E402

CF_NAMES = ["nop", "exec", "exece", "cexec", "cexece", "cexec_pred", "cexec_pred_end", "loop", "endloop", "ccall",
            "ret", "cjmp", "alloc", "cexec_pred_clean", "cexec_pred_clean_end", "mark_vs_fetch_done"]
# name, operand count, single operand is two-component (a = W, b = X)
SCALAR = [("adds", 1, True), ("adds_prev", 1, False), ("muls", 1, True), ("muls_prev", 1, False),
          ("muls_prev2", 1, True), ("maxs", 1, True), ("mins", 1, True), ("seqs", 1, False), ("sgts", 1, False),
          ("sges", 1, False), ("snes", 1, False), ("frcs", 1, False), ("truncs", 1, False), ("floors", 1, False),
          ("exp", 1, False), ("logc", 1, False), ("log", 1, False), ("rcpc", 1, False), ("rcpf", 1, False),
          ("rcp", 1, False), ("rsqc", 1, False), ("rsqf", 1, False), ("rsq", 1, False), ("maxas", 1, True),
          ("maxasf", 1, True), ("subs", 1, True), ("subs_prev", 1, False), ("setp_eq", 1, False),
          ("setp_ne", 1, False), ("setp_gt", 1, False), ("setp_ge", 1, False), ("setp_inv", 1, False),
          ("setp_pop", 1, False), ("setp_clr", 0, False), ("setp_rstr", 1, False), ("kills_eq", 1, False),
          ("kills_gt", 1, False), ("kills_ge", 1, False), ("kills_ne", 1, False), ("kills_one", 1, False),
          ("sqrt", 1, False), ("opcode_41", 0, False), ("mulsc", 2, False), ("mulsc", 2, False),
          ("addsc", 2, False), ("addsc", 2, False), ("subsc", 2, False), ("subsc", 2, False), ("sin", 1, False),
          ("cos", 1, False), ("retain_prev", 0, False)]
VECTOR = [("add", 2), ("mul", 2), ("max", 2), ("min", 2), ("seq", 2), ("sgt", 2), ("sge", 2), ("sne", 2),
          ("frc", 1), ("trunc", 1), ("floor", 1), ("mad", 3), ("cndeq", 3), ("cndge", 3), ("cndgt", 3), ("dp4", 2),
          ("dp3", 2), ("dp2add", 3), ("cube", 2), ("max4", 1), ("setp_eq_push", 2), ("setp_ne_push", 2),
          ("setp_gt_push", 2), ("setp_ge_push", 2), ("kill_eq", 2), ("kill_gt", 2), ("kill_ge", 2), ("kill_ne", 2),
          ("dst", 2), ("maxa", 2)]
XYZW = "xyzw"
FILTER = ["point", "linear", "basemap", "(fetch const)"]
ANISO = ["disabled", "max1to1", "max2to1", "max4to1", "max8to1", "max16to1", "?6", "(fetch const)"]
VFMT = {6: "8_8_8_8", 7: "2_10_10_10", 16: "10_11_11", 17: "11_11_10", 25: "16_16", 26: "16_16_16_16",
        31: "16_16_FLOAT", 32: "16_16_16_16_FLOAT", 33: "32", 34: "32_32", 35: "32_32_32_32", 36: "32_FLOAT",
        37: "32_32_FLOAT", 38: "32_32_32_32_FLOAT", 57: "32_32_32_FLOAT"}


def sx(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def mask_str(m):
    return "".join(XYZW[i] if m & (1 << i) else "_" for i in range(4))


class Disasm:
    def __init__(self, shader):
        self.s = shader
        self.w = shader.ucode_words()
        self.is_vs = shader.is_vertex
        self.lines = []
        self.tfetch_count = 0
        self.vfetch_count = 0
        self.consts_used = set()
        self.samplers_used = set()

    # ---- operands
    def src(self, w0, w1, w2, i, ncomp):
        """operand i (1..3) of an ALU instruction."""
        sh = {1: 16, 2: 8, 3: 0}[i]
        reg = (w2 >> sh) & 0xFF
        swiz = (w1 >> sh) & 0xFF
        neg = (w1 >> {1: 26, 2: 25, 3: 24}[i]) & 1
        is_temp = (w2 >> {1: 31, 2: 30, 3: 29}[i]) & 1
        absolute = False
        if is_temp:
            name = "r%d" % (reg & 0x3F)
            if reg & 0x40:
                name = "r[%d+aL]" % (reg & 0x3F)
            absolute = bool(reg & 0x80)
        else:
            rel = (w1 >> 31) & 1 if i == 1 else (w1 >> 30) & 1   # const_0_rel_abs / const_1_rel_abs
            # which flag applies depends on how many earlier operands are constants
            n_prev_const = sum(1 for k in range(1, i) if not (w2 >> {1: 31, 2: 30, 3: 29}[k]) & 1)
            rel = (w1 >> (31 if n_prev_const == 0 else 30)) & 1
            if rel:
                name = "c[%d+%s]" % (reg, "a0" if (w1 >> 29) & 1 else "aL")
            else:
                name = "c%d" % reg
                self.consts_used.add(reg)
            absolute = bool(w0 & 0x80)
        comp = lambda j: XYZW[(j + ((swiz >> (2 * j)) & 3)) & 3]
        if ncomp == 4:
            sw = "".join(comp(j) for j in range(4))
        elif ncomp == 2:
            sw = comp(3) + comp(0)
        else:
            sw = comp(3)
        t = "%s.%s" % (name, sw)
        if absolute:
            t = "abs(%s)" % t
        if neg:
            t = "-" + t
        return t

    def dest(self, reg, rel, export):
        if not export:
            return ("r[%d+aL]" if rel else "r%d") % reg
        if self.is_vs:
            if reg == 62:
                return "oPos"
            if reg == 63:
                return "oPts"
            return "o%d" % reg
        if reg == 61:
            return "oDepth"
        return "oC%d" % reg if reg < 4 else "export%d" % reg

    def alu(self, w0, w1, w2):
        vdest, vrel = w0 & 0x3F, (w0 >> 6) & 1
        sdest, srel = (w0 >> 8) & 0x3F, (w0 >> 14) & 1
        export = (w0 >> 15) & 1
        vmask, smask = (w0 >> 16) & 15, (w0 >> 20) & 15
        vclamp, sclamp = (w0 >> 24) & 1, (w0 >> 25) & 1
        sop = (w0 >> 26) & 0x3F
        vop = (w2 >> 24) & 0x1F
        pred = ""
        if (w1 >> 28) & 1:
            pred = "(p%d) " % ((w1 >> 27) & 1)
        out = []
        c0mask = c1mask = 0
        if export:
            c1mask = vmask & smask
            if srel:
                c0mask = 15 & ~(vmask | smask)
            vm, sm = vmask & ~smask, smask & ~vmask
            sdest_name = vdest_name = self.dest(vdest, 0, 1)
        else:
            vm, sm = vmask, smask
            vdest_name = self.dest(vdest, vrel, 0)
            sdest_name = self.dest(sdest, srel, 0)
        vname, vn = VECTOR[vop] if vop < len(VECTOR) else ("vop_%d" % vop, 0)
        vec_nop = (vname == "max" and vm == 0 and not vclamp and not export and vdest == 0
                   and (w2 & 0xE0FFFF00) == 0xC0000000 and (w1 & 0x07FFFF00) == 0)
        if vm or vname.startswith(("kill", "setp", "maxa")) or (export and not sm and not c0mask and not c1mask):
            ops = [self.src(w0, w1, w2, i + 1, 4) for i in range(vn)]
            out.append("%s%s%s %s.%s = %s" % (pred, vname, "_sat" if vclamp else "", vdest_name, mask_str(vm), ", ".join(ops)))
        sname, sn, two = SCALAR[sop] if sop < len(SCALAR) else ("sop_%d" % sop, 0, False)
        # a scalar operation with an empty write mask still latches `ps` (the previous scalar result)
        if sm or sname != "retain_prev":
            if sn == 1:
                ops = [self.src(w0, w1, w2, 3, 2 if two else 1)]
            elif sn == 2:
                swiz = w1 & 0xFF
                creg = w2 & 0xFF
                self.consts_used.add(creg)
                ca = XYZW[(3 + ((swiz >> 6) & 3)) & 3]
                cb = XYZW[(0 + (swiz & 3)) & 3]
                treg = (sop & 1) | (((w2 >> 29) & 1) << 1) | (swiz & 0x3C)
                neg = "-" if (w1 >> 24) & 1 else ""
                ops = ["%sc%d.%s" % (neg, creg, ca), "%sr%d.%s" % (neg, treg, cb)]
            else:
                ops = []
            out.append("%s%s%s %s.%s = %s" % (pred, sname, "_sat" if sclamp else "", sdest_name, mask_str(sm), ", ".join(ops)))
        if c0mask:
            out.append("%s%s.%s = 0" % (pred, vdest_name, mask_str(c0mask)))
        if c1mask:
            out.append("%s%s.%s = 1" % (pred, vdest_name, mask_str(c1mask)))
        if not out:
            out.append("nop" if vec_nop or True else "")
        return out

    def fetch(self, w0, w1, w2):
        op = w0 & 0x1F
        src, dst = (w0 >> 5) & 0x3F, (w0 >> 12) & 0x3F
        dsw = w1 & 0xFFF
        dstr = "".join("xyzw01?_"[(dsw >> (3 * i)) & 7] for i in range(4))
        if op == 0:
            self.vfetch_count += 1
            const = ((w0 >> 20) & 0x1F) * 3 + ((w0 >> 25) & 3)
            fmt = (w1 >> 16) & 0x3F
            mini = (w1 >> 30) & 1
            return ["vfetch%s r%d.%s = r%d.%s, vf%d, format=%s%s%s, stride=%d, offset=%d%s" % (
                "_mini" if mini else "", dst, dstr, src, XYZW[(w0 >> 30) & 3], const, VFMT.get(fmt, str(fmt)),
                ", signed" if (w1 >> 12) & 1 else "", ", integer" if (w1 >> 13) & 1 else ", normalized",
                w2 & 0xFF, sx((w2 >> 8) & 0x7FFFFF, 23), ", exp_adjust=%d" % sx((w1 >> 24) & 0x3F, 6) if (w1 >> 24) & 0x3F else "")]
        const = (w0 >> 20) & 0x1F
        ssw = (w0 >> 26) & 0x3F
        dim = (w2 >> 14) & 3
        ncomp = [1, 2, 3, 3][dim]
        sstr = "".join(XYZW[(ssw >> (2 * i)) & 3] for i in range(ncomp))
        pred = "(p%d) " % ((w2 >> 31) & 1) if (w1 >> 31) & 1 else ""
        if op == 1:
            self.tfetch_count += 1
            self.samplers_used.add(const)
            opts = []
            if (w0 >> 19) & 1:
                opts.append("FetchValidOnly")
            if (w0 >> 25) & 1:
                opts.append("UnnormalizedTextureCoords")
            for name, sh in (("MagFilter", 12), ("MinFilter", 14), ("MipFilter", 16)):
                v = (w1 >> sh) & 3
                if v != 3:
                    opts.append("%s=%s" % (name, FILTER[v]))
            v = (w1 >> 18) & 7
            if v != 7:
                opts.append("AnisoFilter=%s" % ANISO[v])
            if not (w1 >> 28) & 1:
                opts.append("UseComputedLOD=false")
            if (w1 >> 29) & 1:
                opts.append("UseRegisterLOD")
            if w2 & 1:
                opts.append("UseRegisterGradients")
            lb = sx((w2 >> 2) & 0x7F, 7)
            if lb:
                opts.append("LODBias=%g" % (lb / 16.0))
            for name, sh in (("OffsetX", 16), ("OffsetY", 21), ("OffsetZ", 26)):
                v = sx((w2 >> sh) & 0x1F, 5)
                if v:
                    opts.append("%s=%g" % (name, v * 0.5))
            return ["%stfetch%s r%d.%s = r%d.%s, tf%d%s" % (pred, ["1D", "2D", "3D", "Cube"][dim], dst, dstr, src, sstr, const,
                                                           (", " + ", ".join(opts)) if opts else "")]
        names = {16: "getBCF", 17: "getCompTexLOD", 18: "getGradients", 19: "getWeights", 24: "setTexLOD",
                 25: "setGradientH", 26: "setGradientV"}
        return ["%s%s%s r%d.%s = r%d.%s, tf%d" % (pred, names.get(op, "fetchop_%d" % op), ["1D", "2D", "3D", "Cube"][dim], dst, dstr, src, sstr, const)]

    def run(self):
        w = self.w
        # control flow: pairs packed in 3 dwords, until the first executed instruction
        cfs = []
        end = len(w)
        i = 0
        while i + 2 < end:
            d0, d1, d2 = w[i], w[i + 1], w[i + 2]
            pair = [(d0, d1 & 0xFFFF), (((d1 >> 16) | (d2 << 16)) & 0xFFFFFFFF, d2 >> 16)]
            for a, b in pair:
                op = (b >> 12) & 15
                cfs.append((op, a, b))
                if op in (1, 2, 3, 4, 5, 6, 13, 14):
                    addr = a & 0xFFF
                    if (a >> 12) & 7:
                        end = min(end, addr * 3)
            i += 3
        L = self.lines
        for op, a, b in cfs:
            name = CF_NAMES[op]
            if op in (1, 2, 3, 4, 5, 6, 13, 14):
                addr, count, seq = a & 0xFFF, (a >> 12) & 7, (a >> 16) & 0xFFF
                extra = ""
                if op in (3, 4):
                    extra = " if %sb%d" % ("" if (b >> 10) & 1 else "!", (b >> 2) & 0xFF)
                elif op in (5, 6, 13, 14):
                    extra = " if %sp0" % ("" if (b >> 10) & 1 else "!")
                L.append("%s%s  // addr %d count %d" % (name, extra, addr, count))
                for k in range(count):
                    o = (addr + k) * 3
                    is_fetch = (seq >> (2 * k)) & 1
                    w0, w1, w2 = w[o], w[o + 1], w[o + 2]
                    body = self.fetch(w0, w1, w2) if is_fetch else self.alu(w0, w1, w2)
                    for n, t in enumerate(body):
                        L.append("  %s %s" % (("%4d:" % (addr + k)) if n == 0 else "     ", t))
            elif op == 12:
                kind = (b >> 9) & 3
                L.append("alloc %s %d" % (["none", "position", "interpolators/colors", "memory"][kind], (a & 7) + 1))
            elif op == 7:
                L.append("loop i%d, addr %d" % ((a >> 16) & 0x1F, a & 0x1FFF))
            elif op == 8:
                L.append("endloop i%d, addr %d" % ((a >> 16) & 0x1F, a & 0x1FFF))
            elif op == 11:
                L.append("cjmp addr %d%s" % (a & 0x1FFF, " (unconditional)" if (a >> 13) & 1 else
                                              (" if %sp0" % ("" if (b >> 10) & 1 else "!")) if (a >> 14) & 1 else
                                              " if %sb%d" % ("" if (b >> 10) & 1 else "!", (b >> 2) & 0xFF)))
            elif op == 0:
                L.append("cnop")
            else:
                L.append("%s  // %08X %04X" % (name, a, b))
        return L


def literal_constants(s):
    """{register: (x, y, z, w)} from the definition table (ALU constant records -> physical part)."""
    out = {}
    o = s.pass_def[0]
    if not o:
        return out
    d = s.data
    size = struct.unpack_from(">I", d, o + 16)[0]
    p = o + 20
    endp = o + size + 4 if size else p
    base = 0 if s.is_vertex else 256
    while p + 8 <= s.pass_ucode[0]:
        index, dwords, phys = struct.unpack_from(">HHI", d, p)
        if dwords == 0:
            break
        vals = struct.unpack_from(">%df" % dwords, d, s.cached_size + phys)
        for k in range(dwords // 4):
            out[index + k - base] = vals[4 * k:4 * k + 4]
        p += 8
    return out


def dump(name, s):
    dis = Disasm(s)
    body = dis.run()
    L = []
    L.append("// %s: %s shader, %d microcode dwords, target %s" % (name, "vertex" if s.is_vertex else "pixel",
                                                                    len(s.ucode) // 4, s.ctab_target))
    L.append("// constant table (CTAB):")
    for c in sorted(s.constants, key=lambda c: (c.regset, c.index)):
        d = c.as_dict()
        L.append("//   %-34s %s%-3d count %-2d %s %s %dx%d%s" % (c.name, "bifs"[c.regset], c.index, c.count, d["class"], d["type"],
                                                               c.rows, c.cols, " [%d]" % c.elements if c.elements > 1 else ""))
    lit = literal_constants(s)
    if lit:
        L.append("// literal constants (definition table):")
        for r in sorted(lit):
            L.append("//   c%-3d = (%s)" % (r, ", ".join("%.9g" % v for v in lit[r])))
    if s.is_vertex:
        L.append("// vertex inputs: " + ", ".join("%s%d (fetch instr %d)" % (xs.USAGE_NAMES.get(u, u), i, f) for u, i, f in s.vs_inputs))
        L.append("// outputs: " + ", ".join("o%d=%s%d.%s" % (reg, xs.USAGE_NAMES.get(u, u), i, mask_str(m)) for u, i, reg, m in s.vs_outputs))
    else:
        L.append("// pixel inputs: " + ", ".join("r%d=%s%d.%s" % (reg, xs.USAGE_NAMES.get(u, u), i, mask_str(m)) for u, i, reg, m in s.ps_inputs))
        L.append("// output mask: 0x%X%s" % (s.output_mask, " (kill)" if s.output_mask & 32 else ""))
    L.append("// tfetch instructions: %d, vfetch: %d, samplers used: %s, constants read: %s" % (
        dis.tfetch_count, dis.vfetch_count, sorted(dis.samplers_used), sorted(dis.consts_used)))
    L.append("")
    L.extend(body)
    return "\n".join(L) + "\n", dis


def main():
    args = sys.argv[1:]
    if args and args[0] == "--postfx":
        src = os.path.join(ROOT, "source", "sk8", "code", "render", "rpostfx", "shaders", "xbox360")
        out = os.path.join(ROOT, "port", "shaders", "postfx", "disasm")
        os.makedirs(out, exist_ok=True)
        for fn in sorted(os.listdir(src)):
            if not fn.endswith(".h"):
                continue
            sym, data = xs.from_c_array(open(os.path.join(src, fn), "r", encoding="latin-1").read())
            text, dis = dump(sym, xs.XenosShader(data))
            with open(os.path.join(out, fn[:-2] + ".txt"), "w", newline="\n") as f:
                f.write(text)
            print("%-36s %-34s tfetch %2d  lines %d" % (fn, sym, dis.tfetch_count, text.count("\n")))
        return
    for p in args:
        if p.endswith(".h"):
            sym, data = xs.from_c_array(open(p, "r", encoding="latin-1").read())
            s = xs.XenosShader(data)
        else:
            sym, s = os.path.basename(p), xs.load(p)
        sys.stdout.write(dump(sym, s)[0])


if __name__ == "__main__":
    main()
