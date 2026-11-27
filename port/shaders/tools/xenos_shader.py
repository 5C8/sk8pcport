#!/usr/bin/env python3
"""Reader for Xbox 360 compiled shader objects (XGMicrocode container, magic 0x102A11xx).

Layout (big-endian), from xenonsdk private/d3d9/ucode.h:
  _UCODE_HEADER { Cookie, CachedSize, PhysicalSize, DebuggerHintOffset, constantTableOffset,
                  Pass[2] { definitionTableOffset, microcodeOffset } }
  constantTableOffset -> _UCODE_CONSTANT_TABLE { cbTableSize } followed by a D3DXSHADER_CONSTANTTABLE
  Pass[0].microcodeOffset -> _UCODE_R500VSUCODE / _UCODE_R500PSUCODE (+ declarations)
  CachedSize -> start of the physical part = the microcode dwords (PhysicalSize bytes)
"""
import struct

REGSET_NAMES = ["bool", "int", "float", "sampler"]
CLASS_NAMES = ["scalar", "vector", "matrix_rows", "matrix_columns", "object", "struct"]
TYPE_NAMES = {0: "void", 1: "bool", 2: "int", 3: "float", 4: "string", 5: "texture", 6: "texture1D",
              7: "texture2D", 8: "texture3D", 9: "textureCUBE", 10: "sampler", 11: "sampler1D",
              12: "sampler2D", 13: "sampler3D", 14: "samplerCUBE", 15: "pixelshader", 16: "vertexshader",
              17: "pixelfragment", 18: "vertexfragment", 19: "unsupported"}
# D3DDECLUSAGE
USAGE_NAMES = {0: "POSITION", 1: "BLENDWEIGHT", 2: "BLENDINDICES", 3: "NORMAL", 4: "PSIZE", 5: "TEXCOORD",
               6: "TANGENT", 7: "BINORMAL", 8: "TESSFACTOR", 9: "POSITIONT", 10: "COLOR", 11: "FOG",
               12: "DEPTH", 13: "SAMPLE"}


class Constant:
    __slots__ = ("name", "regset", "index", "count", "cls", "type", "rows", "cols", "elements",
                 "members", "default")

    def as_dict(self):
        return {"name": self.name, "set": REGSET_NAMES[self.regset], "index": self.index,
                "count": self.count, "class": CLASS_NAMES[self.cls], "type": TYPE_NAMES.get(self.type, str(self.type)),
                "rows": self.rows, "cols": self.cols, "elements": self.elements}


class XenosShader:
    def __init__(self, data):
        self.data = data
        be = lambda o: struct.unpack_from(">I", data, o)[0]
        self.cookie = be(0)
        if (self.cookie >> 8) != 0x102A11:
            raise ValueError("not an XGMicrocode container: %08X" % self.cookie)
        self.is_vertex = bool(self.cookie & 1)
        self.cached_size = be(4)
        self.physical_size = be(8)
        self.debug_hint_offset = be(12)
        self.ctab_offset = be(16)
        self.pass_def = [be(20), be(28)]
        self.pass_ucode = [be(24), be(32)]
        self.updb_path = ""
        if self.debug_hint_offset:
            o = self.debug_hint_offset
            n = be(o + 4)
            self.updb_path = data[o + 8:o + 8 + n].split(b"\0")[0].decode("latin-1")
        self.constants = []
        self.ctab_target = ""
        self.ctab_creator = ""
        if self.ctab_offset:
            self._parse_ctab(self.ctab_offset + 4)
        # program section
        o = self.pass_ucode[0]
        self.phys_ucode_offset = be(o)
        self.phys_ucode_size = be(o + 4)
        self.program_control = be(o + 8)
        self.context_misc = be(o + 12)
        self.cf_const_mask = be(o + 16)
        self.interp_header = be(o + 20)
        self.vs_inputs = []      # (usage, usageIndex, fetchInstruction)
        self.vs_outputs = []     # (usage, usageIndex, reg, mask)
        self.ps_inputs = []      # (usage, usageIndex, reg, mask)
        self.output_mask = 0
        if self.is_vertex:
            n_index, n_input, n_patch = be(o + 24), be(o + 28), be(o + 32)
            p = o + 36
            p += 4 * n_index
            for i in range(n_input):
                d = be(p + 4 * i)
                self.vs_inputs.append(((d >> 12) & 15, (d >> 16) & 15, d & 0xFFF))
            p += 4 * n_input
            n_out = self.interp_header & 31
            for i in range(n_out):
                d = be(p + 4 * i)
                self.vs_outputs.append(((d >> 4) & 15, d & 15, (d >> 8) & 15, (d >> 12) & 15))
        else:
            self.interp_control = be(o + 24)
            self.output_mask = be(o + 28)
            n = self.interp_header & 31
            for i in range(n):
                d = be(o + 32 + 4 * i)
                self.ps_inputs.append(((d >> 4) & 15, d & 15, (d >> 8) & 15, (d >> 12) & 15))
        self.ucode = data[self.cached_size + self.phys_ucode_offset:
                          self.cached_size + self.phys_ucode_offset + self.phys_ucode_size]

    def _parse_ctab(self, base):
        d = self.data
        size, creator, version, nconst, cinfo, flags, target = struct.unpack_from(">7I", d, base)

        def cstr(off):
            e = d.index(b"\0", base + off)
            return d[base + off:e].decode("latin-1")

        self.ctab_version = version
        self.ctab_creator = cstr(creator) if creator else ""
        self.ctab_target = cstr(target) if target else ""
        for i in range(nconst):
            name, regset, regidx, regcount, _res, typeinfo, default = struct.unpack_from(
                ">IHHHHII", d, base + cinfo + 20 * i)
            c = Constant()
            c.name = cstr(name)
            c.regset, c.index, c.count = regset, regidx, regcount
            cls, typ, rows, cols, elems, members, _mi = struct.unpack_from(">HHHHHHI", d, base + typeinfo)
            c.cls, c.type, c.rows, c.cols, c.elements, c.members = cls, typ, rows, cols, elems, members
            c.default = None
            if default:
                nfl = regcount * 4 if regset == 2 else 0
                if nfl:
                    c.default = list(struct.unpack_from(">%df" % nfl, d, base + default))
            self.constants.append(c)

    def ucode_words(self):
        n = len(self.ucode) // 4
        return list(struct.unpack(">%dI" % n, self.ucode[:n * 4]))


def load(path):
    with open(path, "rb") as f:
        return XenosShader(f.read())


def from_c_array(text):
    """Parse a `const unsigned long name[] = { 0x..., ... };` header into (symbol, bytes)."""
    import re
    m = re.search(r"(\w+)\s*\[\s*\d*\s*\]\s*=\s*\{(.*?)\}", text, re.S)
    if not m:
        raise ValueError("no array")
    body = re.sub(r"//[^\n]*|/\*.*?\*/", "", m.group(2), flags=re.S)
    words = [int(x.rstrip("uUlL"), 0) for x in re.findall(r"0[xX][0-9a-fA-F]+[uUlL]*|\b\d+[uUlL]*\b", body)]
    return m.group(1), struct.pack(">%dI" % len(words), *words)


if __name__ == "__main__":
    import sys
    for p in sys.argv[1:]:
        s = load(p)
        print(p, "VS" if s.is_vertex else "PS", s.ctab_target, s.updb_path)
        for c in s.constants:
            print("   ", c.as_dict())
        print("    vs_inputs", [(USAGE_NAMES.get(u, u), i, f) for u, i, f in s.vs_inputs])
        print("    ps_inputs", s.ps_inputs, "ucode dwords", len(s.ucode) // 4)
