#!/usr/bin/env python3
"""Independent decoder of the attribsys load-and-go vault (skater.vlt + skater.bin).

Written from the runtime code, not from the converter (port/converter/src/fmt_vault.cpp):
  attribloadandgo.cpp   chunks {u32 type; u32 size}, DepN, PtrN PtrRef {u32 fixup; u16 type;
                        u16 index; u64 offset}, ExpN {u64 id; u64 type; u32 bytes; u32 offset}
  attribprivate.h       DatabaseLoadData, ClassLoadData, CollectionLoadData + AttribEntry
  attribsys.h           Definition {u64 key; u64 type; u16 offset; u16 size; u16 max; u8 flags; u8 align}
  attribhashmap.h       Array {u16 alloc; u16 count; u16 size; u16 encTypePad}, Node by-value (&mValue)
Value layouts: compiler-derived (vault_value_layouts.json, see compile_layouts). Pointers are resolved only through PtrN (the slots' file contents are
ignored), so both files decode the same way whatever the converter left in a slot.

Usage: vault_decode.py <vlt> <bin> <big|little> <out.txt>
       vault_decode.py --diff <xbox vlt> <xbox bin> <pc vlt> <pc bin> [report]
"""
import json
import os
import re
import struct
import sys
from collections import Counter, defaultdict

M64 = (1 << 64) - 1


def string_key(s):
    """Attrib::StringToKey: Jenkins lookup8, attribhash64.cpp."""
    k = s.encode('latin-1') if isinstance(s, str) else s
    if not k:
        return 0
    a = b = 0xABCDEF0011223344
    c = 0x9E3779B97F4A7C13
    length = len(k)

    def mix(a, b, c):
        a = (a - b - c) & M64; a ^= c >> 43
        b = (b - c - a) & M64; b ^= (a << 9) & M64
        c = (c - a - b) & M64; c ^= b >> 8
        a = (a - b - c) & M64; a ^= c >> 38
        b = (b - c - a) & M64; b ^= (a << 23) & M64
        c = (c - a - b) & M64; c ^= b >> 5
        a = (a - b - c) & M64; a ^= c >> 35
        b = (b - c - a) & M64; b ^= (a << 49) & M64
        c = (c - a - b) & M64; c ^= b >> 11
        a = (a - b - c) & M64; a ^= c >> 12
        b = (b - c - a) & M64; b ^= (a << 18) & M64
        c = (c - a - b) & M64; c ^= b >> 22
        return a, b, c

    p = 0
    n = length
    while n >= 24:
        a = (a + int.from_bytes(k[p:p + 8], 'little')) & M64
        b = (b + int.from_bytes(k[p + 8:p + 16], 'little')) & M64
        c = (c + int.from_bytes(k[p + 16:p + 24], 'little')) & M64
        a, b, c = mix(a, b, c)
        p += 24
        n -= 24
    c = (c + length) & M64
    t = k[p:]
    for j in range(n):
        if j >= 16:
            c = (c + (t[j] << (8 * (j - 15)))) & M64
        elif j >= 8:
            b = (b + (t[j] << (8 * (j - 8)))) & M64
        else:
            a = (a + (t[j] << (8 * j))) & M64
    a, b, c = mix(a, b, c)
    return c


# --------------------------------------------------------------------------- value layouts
# Composite types: vault_value_layouts.json, the leaf fields (offset, declaration) of every type
# the vault uses, from clang's -fdump-record-layouts of the PC build (i686-pc-windows-msvc, the
# game's flags) over all generated class headers. The Xbox 360 compiler lays these structs out
# the same way (32-bit pointers, natural alignment, 4-byte enums, 16-byte __vector4); bytes of a
# vault type not covered by a leaf (padding, or a vault type larger than the C++ one) are dumped
# raw when non-zero.
PRIMS = {
    'EA::Reflection::Bool': 'bool', 'EA::Reflection::Char': 's8', 'EA::Reflection::Int8': 's8',
    'EA::Reflection::UInt8': 'u8', 'EA::Reflection::Int16': 's16', 'EA::Reflection::UInt16': 'u16',
    'EA::Reflection::Int32': 's32', 'EA::Reflection::UInt32': 'u32', 'EA::Reflection::Int64': 's64',
    'EA::Reflection::UInt64': 'u64', 'EA::Reflection::Float': 'f32', 'EA::Reflection::Double': 'f64',
    'EA::Reflection::Type': 'u64', 'EA::Reflection::Text': 'str', 'Attrib::Key': 'u64',
    'Attrib::Blob': 'blob',
}
# rw::math::VectorN are __vector4 (16 bytes, 4 floats) on both targets.
VEC4 = [(0, 'float x'), (4, 'float y'), (8, 'float z'), (12, 'float w')]
LEAF_W = {'f32': 4, 'bool': 1, 'u8': 1, 's8': 1, 's16': 2, 'u16': 2, 's32': 4, 'u32': 4, 'u64': 8,
          's64': 8, 'f64': 8, 'str': 4, 'ptr': 4, 'blobsize': 4, 'blob': 4}


def leaf_kind(decl):
    t = decl.rsplit(' ', 1)[0]
    if t == 'float': return 'f32'
    if t == '_Bool': return 'bool'
    if t == 'unsigned char': return 'u8'
    if t == 'short': return 's16'
    if t == 'unsigned long long': return 'u64'
    if t == 'const char *': return 'str'
    if t in ('const Collection *', 'const void *'): return 'ptr'
    if t in ('int', 'unsigned int') or re.match(r'^[\w:]*\b[eE]\w*$', t) or t.startswith('SPCH') or t.startswith('ePart'):
        return 's32'
    raise Err('leaf type ' + t)


def compile_layouts(types):
    """type index -> [(offset, kind, field name)]."""
    js = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vault_value_layouts.json')))
    out = {}
    for i, (name, size) in enumerate(types):
        if name in PRIMS:
            k = PRIMS[name]
            out[i] = [(0, k, '')] if k != 'blob' else [(0, 'blobsize', 'mSize'), (4, 'blob', 'mData')]
            continue
        if name.startswith('rw::math::Vector'):
            leaves = VEC4
        elif name in js and js[name] is not None:
            leaves = js[name][1]
        elif name in js and size == 4:
            out[i] = [(0, 's32', '')]  # enum
            continue
        else:
            continue
        fl = []
        seen = set()
        for off, decl in leaves:
            off = int(off)
            m = re.match(r'^(.*)\[(\d+)\] (\w+)$', decl)
            if m:
                k = leaf_kind(m.group(1) + ' x')
                for j in range(int(m.group(2))):
                    o = off + j * LEAF_W[k]
                    if o not in seen:
                        seen.add(o)
                        fl.append((o, k, '%s[%d]' % (m.group(3), j)))
                continue
            k = leaf_kind(decl)
            if off in seen:
                continue
            seen.add(off)
            fl.append((off, k, decl.rsplit(' ', 1)[1]))
        fl.sort()
        out[i] = fl
    return out


class Err(Exception):
    pass


class File:
    def __init__(self, data, endian, idx):
        self.d = data
        self.e = '>' if endian == 'big' else '<'
        self.idx = idx

    def u8(self, o): return self.d[o]
    def u16(self, o): return struct.unpack_from(self.e + 'H', self.d, o)[0]
    def s16(self, o): return struct.unpack_from(self.e + 'h', self.d, o)[0]
    def u32(self, o): return struct.unpack_from(self.e + 'I', self.d, o)[0]
    def s32(self, o): return struct.unpack_from(self.e + 'i', self.d, o)[0]
    def u64(self, o): return struct.unpack_from(self.e + 'Q', self.d, o)[0]
    def s64(self, o): return struct.unpack_from(self.e + 'q', self.d, o)[0]
    def f32(self, o): return struct.unpack_from(self.e + 'f', self.d, o)[0]
    def f32bits(self, o): return struct.unpack_from(self.e + 'I', self.d, o)[0]
    def f64bits(self, o): return struct.unpack_from(self.e + 'Q', self.d, o)[0]

    def cstr(self, o):
        e = self.d.index(b'\0', o)
        return self.d[o:e].decode('latin-1')


class Vault:
    def __init__(self, vlt, binf, endian):
        self.f = [File(vlt, endian, 0), File(binf, endian, 1)]
        self.endian = endian
        self.fix = {}
        self.chunks()

    def chunks(self):
        v = self.f[0]
        o = 0
        self.depn = self.expn = self.ptrn = None
        while o < len(v.d):
            t, sz = v.u32(o), v.u32(o + 4)
            if sz < 8:
                raise Err('chunk size')
            if t == 0x56657273:
                self.version = v.u64(o + 8)
            elif t == 0x4465704E:
                self.depn = o
            elif t == 0x5074724E:
                self.ptrn = o
            elif t == 0x4578704E:
                self.expn = o
            o += sz
        n = v.u64(self.depn + 8)
        self.deps = [v.u64(self.depn + 16 + 8 * i) for i in range(n)]
        offs = self.depn + 16 + 8 * n
        names = offs + 4 * n
        self.depnames = [v.cstr(names + v.u32(offs + 4 * i)) for i in range(n)]
        # PtrN (Vault::Initialize)
        target = None
        p = self.ptrn + 8
        while True:
            fo, ty, ix, off = v.u32(p), v.u16(p + 4), v.u16(p + 6), v.u64(p + 8)
            p += 16
            if ty == 1:
                self.fix[(target, fo)] = None
            elif ty == 2:
                target = ix
            elif ty == 3:
                self.fix[(target, fo)] = (ix, off)
            elif ty == 4:
                raise Err('kPtrExport')
            else:
                break
        ne = v.u64(self.expn + 8)
        self.exports = []
        for i in range(ne):
            e = self.expn + 16 + 24 * i
            self.exports.append((v.u64(e), v.u64(e + 8), v.u32(e + 16), v.u32(e + 20)))

    def ptr(self, fi, slot):
        """Target (file, offset) of a pointer slot, None for null; raises for a non-zero unfixed slot."""
        k = (fi, slot)
        if k in self.fix:
            return self.fix[k]
        return None

    def has_fix(self, fi, slot):
        return (fi, slot) in self.fix


GEN_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'source', 'packages',
                       'sk8generated', 'dev', 'generated', 'attribsys', 'classes')


def generated_classes():
    """Class key -> (name, {attr key: (attr name, C++ type)}, [_LayoutStruct field names]) from the headers."""
    out = {}
    for fn in sorted(os.listdir(GEN_DIR)):
        if not fn.endswith('.h') or fn.endswith('_hash.h'):
            continue
        src = open(os.path.join(GEN_DIR, fn), encoding='latin-1').read()
        m = re.search(r'class (\w+) : private Attrib::Instance', src)
        if not m:
            continue
        cname = m.group(1)
        ck = re.search(r'ClassKey\(\)\s*\{\s*return (0x[0-9A-Fa-f]+)ull', src)
        ck = int(ck.group(1), 16) if ck else string_key(cname)
        attrs = {}
        for tm in re.finditer(r'typedef (.+?)\s*\bTypeOf_(\w+);', src):
            attrs[string_key(tm.group(2))] = (tm.group(2), tm.group(1).strip())
        lay = []
        lm = re.search(r'struct _LayoutStruct\s*\{(.*?)\};', src, re.S)
        if lm:
            for line in lm.group(1).split(';'):
                line = line.strip()
                if line and '(' not in line:
                    lay.append(line)
        out[ck] = (cname, attrs, lay)
    return out


K_DB = string_key('Attrib::DatabaseLoadData')
K_CLASS = string_key('Attrib::ClassLoadData')
K_COLL = string_key('Attrib::CollectionLoadData')


def load(v):
    """Types, classes (with definitions) and collections (with entries) of the vault."""
    f0 = v.f[0]
    v.types = []
    v.type_by_key = {}
    v.classes = {}
    v.colls = []
    for (eid, ety, eb, eo) in v.exports:
        if ety != K_DB:
            continue
        nt = f0.u32(eo + 8)
        t = v.ptr(0, eo + 12)
        p = t[1]
        for i in range(nt):
            n = v.f[t[0]].cstr(p)
            p += len(n) + 1
            v.type_by_key[string_key(n)] = len(v.types)
            v.types.append((n, f0.u32(eo + 16 + 4 * i)))
    for (eid, ety, eb, eo) in v.exports:
        if ety != K_CLASS:
            continue
        ck = f0.u64(eo)
        nd = f0.u32(eo + 12)
        d = v.ptr(0, eo + 16)
        defs = []
        for i in range(nd):
            ff = v.f[d[0]]
            o = d[1] + 24 * i
            defs.append(dict(key=ff.u64(o), type=ff.u64(o + 8), off=ff.u16(o + 16), size=ff.u16(o + 18),
                             max=ff.u16(o + 20), flags=ff.u8(o + 22), align=ff.u8(o + 23)))
        v.classes[ck] = dict(reserve=f0.u32(eo + 8), defs=defs, static_size=f0.u32(eo + 20),
                             static=v.ptr(0, eo + 24), layout_size=f0.u32(eo + 28),
                             keyshift=f0.u16(eo + 32), count=f0.u16(eo + 34))
    for (eid, ety, eb, eo) in v.exports:
        if ety != K_COLL:
            continue
        c = dict(key=f0.u64(eo), cls=f0.u64(eo + 8), parent=f0.u64(eo + 16), reserve=f0.u32(eo + 24),
                 keyshift=f0.u32(eo + 28), ne=f0.u32(eo + 32), nt=f0.u16(eo + 36), tl=f0.u16(eo + 38),
                 layout=v.ptr(0, eo + 40))
        c['types'] = [f0.u64(eo + 48 + 8 * i) for i in range(c['tl'])]
        eb0 = eo + 48 + 8 * c['tl']
        ents = []
        for i in range(c['ne']):
            o = eb0 + 16 * i
            ents.append(dict(key=f0.u64(o), slot=(0, o + 8), type=f0.u16(o + 12), nflags=f0.u8(o + 14),
                             eflags=f0.u8(o + 15)))
        c['entries'] = ents
        v.colls.append(c)


def main_decode(vlt, binf, endian):
    v = Vault(open(vlt, 'rb').read(), open(binf, 'rb').read(), endian)
    load(v)
    return v


def fmtf(bits):
    x = struct.unpack('<f', struct.pack('<I', bits))[0]
    return '%08X(%.9g)' % (bits, x)


class Dumper:
    def __init__(self, v):
        self.v = v
        self.lay = compile_layouts(v.types)
        self.out = []
        self.g = generated_classes()

    def rd(self, f, o, k):
        ff = self.v.f[f]
        if k == 'f32': return fmtf(ff.u32(o))
        if k == 'bool': return 'b%d' % ff.u8(o)
        if k == 'u8': return 'u%d' % ff.u8(o)
        if k == 's8': return 's%d' % struct.unpack('b', ff.d[o:o + 1])[0]
        if k == 's16': return 'h%d' % ff.s16(o)
        if k == 'u16': return 'H%d' % ff.u16(o)
        if k == 's32': return 'i%d' % ff.s32(o)
        if k == 'u32': return 'I%d' % ff.u32(o)
        if k in ('u64', 's64', 'f64'): return 'q%016X' % ff.u64(o)
        if k == 'blobsize': return 'n%d' % ff.u32(o)
        if k in ('str', 'ptr', 'blob'):
            fixed = self.v.has_fix(f, o)
            t = self.v.ptr(f, o)
            if not fixed:
                return 'unfixed:%08X' % ff.u32(o)
            if t is None:
                return 'null'
            if k == 'str':
                return 'S' + repr(self.v.f[t[0]].cstr(t[1]))
            if k == 'blob':
                n = ff.u32(o - 4)
                return 'blob:%s' % self.v.f[t[0]].d[t[1]:t[1] + n].hex()
            return 'ptr'
        raise Err(k)

    def value(self, key, ti, f, o, avail=None):
        name, size = self.v.types[ti]
        if ti not in self.lay:
            self.out.append('%s\tNOLAYOUT %s %s' % (key, name, self.v.f[f].d[o:o + size].hex()))
            return
        n = size if avail is None else min(size, avail)
        covered = set()
        for off, k, fname in self.lay[ti]:
            w = LEAF_W[k]
            if off + w > n:
                continue
            covered.update(range(off, off + w))
            self.out.append('%s.%s\t%s' % (key, fname, self.rd(f, o + off, k)))
        raw = bytes(self.v.f[f].d[o + i] for i in range(n) if i not in covered)
        if raw.strip(b'\0'):
            self.out.append('%s.<pad>\t%s' % (key, raw.hex()))

    def array(self, key, ti, f, o):
        ff = self.v.f[f]
        alloc, count, esz, enc = ff.u16(o), ff.u16(o + 2), ff.u16(o + 4), ff.u16(o + 6)
        self.out.append('%s\tARRAY alloc=%d count=%d size=%d pad=%d' % (key, alloc, count, esz, (enc >> 12) & 8))
        base = o + 8 + ((enc >> 12) & 8)
        for i in range(count):
            if esz:
                self.value('%s[%d]' % (key, i), ti, f, base + i * esz, esz)
            else:
                p = base + 4 * i
                t = self.v.ptr(f, p)
                if not self.v.has_fix(f, p) or t is None:
                    self.out.append('%s[%d]\tref %s' % (key, i, 'null' if self.v.has_fix(f, p) else 'unfixed:%08X' % ff.u32(p)))
                else:
                    self.value('%s[%d]' % (key, i), ti, t[0], t[1])

    def run(self):
        v = self.v
        self.out.append('DEPS\t%s' % ' '.join(v.depnames))
        self.out.append('TYPES\t' + ' '.join('%s=%d' % t for t in v.types))
        for ck in sorted(v.classes):
            c = v.classes[ck]
            cname = self.g.get(ck, ('?%016X' % ck,))[0]
            self.out.append('CLASS %s\treserve=%d layout=%d static=%d keyshift=%d count=%d ndefs=%d' % (
                cname, c['reserve'], c['layout_size'], c['static_size'], c['keyshift'], c['count'], len(c['defs'])))
            for d in c['defs']:
                an = self.g.get(ck, (0, {}))[1].get(d['key'], ('?%016X' % d['key'],))[0]
                self.out.append('DEF %s.%s\t%s off=%d size=%d max=%d flags=%d align=%d' % (
                    cname, an, v.types[v.type_by_key[d['type']]][0], d['off'], d['size'], d['max'], d['flags'], d['align']))
        for c in sorted(v.colls, key=lambda c: (c['cls'], c['key'])):
            ck = c['cls']
            cname, attrs = self.g[ck][0], self.g[ck][1]
            cls = v.classes[ck]
            ckey = '%s/%016X' % (cname, c['key'])
            self.out.append('COLL %s\tparent=%016X reserve=%d keyshift=%d ne=%d nt=%d tl=%d layout=%s' % (
                ckey, c['parent'], c['reserve'], c['keyshift'], c['ne'], c['nt'], c['tl'],
                'yes' if c['layout'] else 'no'))
            for e in c['entries']:
                an = attrs.get(e['key'], ('?%016X' % e['key'],))[0]
                ti = v.type_by_key[c['types'][e['type']]]
                key = '%s:%s' % (ckey, an)
                self.out.append('%s\tENTRY %s flags=%d/%d' % (key, v.types[ti][0], e['nflags'], e['eflags']))
                f, o = e['slot']
                if e['nflags'] & 64:
                    self.value(key + '=V', ti, f, o, 4)
                    continue
                t = v.ptr(f, o)
                if t is None:
                    self.out.append('%s\t%s' % (key, 'null' if v.has_fix(f, o) else 'unfixed:%08X' % v.f[f].u32(o)))
                    continue
                if e['nflags'] & 2:
                    self.array(key + '=A', ti, t[0], t[1])
                else:
                    self.value(key + '=P', ti, t[0], t[1])
            if c['layout']:
                lf, lo = c['layout']
                for d in cls['defs']:
                    if not d['flags'] & 2:
                        continue
                    an = attrs.get(d['key'], ('?%016X' % d['key'],))[0]
                    ti = v.type_by_key[d['type']]
                    key = '%s:%s=L' % (ckey, an)
                    if d['flags'] & 1:
                        self.array(key, ti, lf, lo + d['off'])
                    else:
                        self.value(key, ti, lf, lo + d['off'], d['size'])
        return self.out


def dump(vlt, binf, endian):
    return Dumper(main_decode(vlt, binf, endian)).run()


def classify(key):
    """(class, where) of a dump key: where = L layout, V by-value node, P pointed-to value, A array, or the record kind."""
    head = key.split('\t')[0]
    if head.startswith(('CLASS ', 'DEF ', 'COLL ')):
        kind, rest = head.split(' ', 1)
        return rest.split('/')[0].split('.')[0], kind
    cls = head.split('/')[0]
    where = head.split('=')[1][:1] if '=' in head else 'ENTRY'
    return cls, where


def diff(a, b):
    groups = defaultdict(list)
    if len(a) != len(b):
        groups[('STRUCTURE', 'lines')].append('%d vs %d lines' % (len(a), len(b)))
    for la, lb in zip(a, b):
        if la == lb:
            continue
        k = la.split('\t')[0]
        groups[classify(k)].append('%s\n      xbox %s\n      pc   %s' % (k, la.split('\t', 1)[-1], lb.split('\t', 1)[-1]))
    return groups


if __name__ == '__main__':
    if sys.argv[1] == '--diff':
        a = dump(sys.argv[2], sys.argv[3], 'big')
        b = dump(sys.argv[4], sys.argv[5], 'little')
        if len(sys.argv) > 6:
            open(sys.argv[6] + '.xbox.txt', 'w', encoding='utf-8').write('\n'.join(a) + '\n')
            open(sys.argv[6] + '.pc.txt', 'w', encoding='utf-8').write('\n'.join(b) + '\n')
        g = diff(a, b)
        total = sum(len(x) for x in g.values())
        print('%d dump lines, %d mismatches' % (len(a), total))
        for k in sorted(g, key=lambda k: -len(g[k])):
            print('== %s %s: %d' % (k[0], k[1], len(g[k])))
            for line in g[k][:4]:
                print('    ' + line)
        sys.exit(1 if total else 0)
    out = dump(sys.argv[1], sys.argv[2], sys.argv[3])
    open(sys.argv[4], 'w', encoding='utf-8').write('\n'.join(out) + '\n')
    print(len(out), 'lines')
