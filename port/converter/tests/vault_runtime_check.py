#!/usr/bin/env python3
"""Checks the attributes the PC game reads at run time against the Xbox vault.

Input: the dump the PC build writes with SK8_ATTRIB_DUMP=<file> (skater_attribsys.cpp,
DumpAttributesForCheck: every attribute of every loaded collection through Collection::FirstKey /
NextKey / GetNode / GetData, element bytes as the game sees them) and the original big-endian
skater.vlt + skater.bin. The expected little-endian bytes of each element are built from the Xbox
file by swapping every leaf field at its own width (compiler-derived leaf layouts of
vault_decode.py); pointer leaves are compared as null / non-null, Text values by string.

Usage: vault_runtime_check.py <runtime dump> <xbox vlt> <xbox bin> [--classes a,b,...]
"""
import re
import struct
import sys
from collections import defaultdict

from vault_decode import main_decode, compile_layouts, generated_classes, LEAF_W


def expected_elem(v, lay, ti, f, o, n):
    """(bytes LE, mask of pointer bytes, [(leaf offset, target or None)] pointer leaves)."""
    name, size = v.types[ti]
    src = v.f[f].d
    out = bytearray(src[o:o + n])
    ptrmask = bytearray(n)
    ptrs = []
    for off, k, fname in lay.get(ti, []):
        w = LEAF_W[k]
        if off + w > n:
            continue
        if k in ('str', 'ptr', 'blob'):
            for i in range(off, off + w):
                ptrmask[i] = 1
            ptrs.append((off, v.ptr(f, o + off) if v.has_fix(f, o + off) else None))
            continue
        out[off:off + w] = bytes(reversed(src[o + off:o + off + w]))
    return bytes(out), bytes(ptrmask), ptrs


def main():
    dumpf, vlt, binf = sys.argv[1:4]
    only = None
    if '--classes' in sys.argv:
        only = set(sys.argv[sys.argv.index('--classes') + 1].split(','))
    v = main_decode(vlt, binf, 'big')
    lay = compile_layouts(v.types)
    g = generated_classes()
    # expected: (class, coll, attr) -> (type index, [element (f, o, n)] or None for null, where)
    exp = {}
    for c in v.colls:
        cls = v.classes[c['cls']]
        for e in c['entries']:
            ti = v.type_by_key[c['types'][e['type']]]
            f, o = e['slot']
            if e['nflags'] & 64:
                exp[(c['cls'], c['key'], e['key'])] = (ti, [(f, o, v.types[ti][1])], 'V')
                continue
            t = v.ptr(f, o)
            if t is None:
                exp[(c['cls'], c['key'], e['key'])] = (ti, None, 'P')
                continue
            if e['nflags'] & 2:
                exp[(c['cls'], c['key'], e['key'])] = (ti, array_elems(v, ti, t[0], t[1]), 'A')
            else:
                exp[(c['cls'], c['key'], e['key'])] = (ti, [(t[0], t[1], v.types[ti][1])], 'P')
        if c['layout']:
            lf, lo = c['layout']
            for d in cls['defs']:
                if not d['flags'] & 2:
                    continue
                ti = v.type_by_key[d['type']]
                k = (c['cls'], c['key'], d['key'])
                if d['flags'] & 1:
                    exp[k] = (ti, array_elems(v, ti, lf, lo + d['off']), 'LA')
                else:
                    exp[k] = (ti, [(lf, lo + d['off'], v.types[ti][1])], 'L')
    nolayout = set((c['cls'], c['key']) for c in v.colls if not c['layout'])
    seen = set()
    bad = defaultdict(list)
    nvals = 0
    pat = re.compile(r'^A ([0-9A-F]{16}) ([0-9A-F]{16}) ([0-9A-F]{16}) ([LT]) (\S+) n=(\d+) s=(\d+)( array)?(.*)$')
    for line in open(dumpf, encoding='latin-1'):
        line = line.rstrip('\n')
        if not line.startswith('A '):
            continue
        if line.endswith('NOTFOUND'):
            p = line.split()
            if p[4] == 'L' and (int(p[1], 16), int(p[2], 16)) in nolayout:
                continue  # the class layout table's keys, for a collection without a layout
            bad[('lookup', 'NOTFOUND')].append(line)
            continue
        m = pat.match(line)
        ck, colk, ak = int(m.group(1), 16), int(m.group(2), 16), int(m.group(3), 16)
        cname = g.get(ck, ('?%016X' % ck,))[0]
        an = g.get(ck, (0, {}))[1].get(ak, ('?%016X' % ak,))[0]
        if only and cname not in only:
            continue
        key = (ck, colk, ak)
        label = '%s/%016X:%s' % (cname, colk, an)
        if key in seen:
            continue  # a later vault's dump repeats the earlier collections
        seen.add(key)
        if key not in exp:
            bad[(cname, 'unexpected attribute')].append(label)
            continue
        ti, elems, where = exp[key]
        tname, tsize = v.types[ti]
        rest = m.group(9).strip()
        vals = re.findall(r'(NULL|[0-9A-F]*)("(?:[^"]*)")?(?: |$)', rest) if rest else []
        vals = [x for x in vals if x != ('', '')]
        count = int(m.group(6))
        if elems is None:
            if not (count == 1 and vals and vals[0][0] == 'NULL'):
                bad[(cname, where + ' null')].append('%s: %s' % (label, rest[:80]))
            continue
        if count != len(elems) or len(vals) != count or tname != m.group(5):
            bad[(cname, where + ' count/type')].append('%s: rt n=%d %s, xbox n=%d %s' % (label, count, m.group(5), len(elems), tname))
            continue
        for i, ((f, o, n), (hexs, s)) in enumerate(zip(elems, vals)):
            nvals += 1
            if f is None:
                ok = hexs == 'NULL'
                if not ok:
                    bad[(cname, where + ' ref')].append('%s[%d]: rt %s, xbox null ref' % (label, i, hexs[:40]))
                continue
            if hexs == 'NULL':
                bad[(cname, where + ' NULL')].append('%s[%d]' % (label, i))
                continue
            rt = bytes.fromhex(hexs)
            n = min(n, tsize, len(rt))
            want, mask, ptrs = expected_elem(v, lay, ti, f, o, n)
            diffs = [j for j in range(n) if not mask[j] and rt[j] != want[j]]
            for off, tgt in ptrs:
                isnull = rt[off:off + 4] == b'\0\0\0\0'
                if isnull != (tgt is None):
                    diffs.append(off)
            if tname == 'EA::Reflection::Text':
                xs = v.f[ptrs[0][1][0]].cstr(ptrs[0][1][1]) if ptrs and ptrs[0][1] else None
                rs = s[1:-1] if s and s != '"(null)"' else None
                if xs != rs and not (xs is None and rs is None):
                    diffs.append(-1)
            if diffs:
                bad[(cname, '%s %s' % (where, tname))].append('%s[%d]: rt %s, xbox(LE) %s' % (label, i, rt[:n].hex(), want.hex()))
    missing = [k for k in exp if k not in seen and (not only or g[k[0]][0] in only)]
    for k in missing:
        bad[(g[k[0]][0], 'not at run time')].append('%016X:%s' % (k[1], g[k[0]][1].get(k[2], ('?%016X' % k[2],))[0]))
    total = sum(len(x) for x in bad.values())
    print('%d attributes, %d element values compared; %d mismatches' % (len(seen), nvals, total))
    for k in sorted(bad, key=lambda k: -len(bad[k])):
        print('== %s / %s: %d' % (k[0], k[1], len(bad[k])))
        for line in bad[k][:5]:
            print('    ' + line)
    return 1 if total else 0


def array_elems(v, ti, f, o):
    ff = v.f[f]
    count, esz, enc = ff.u16(o + 2), ff.u16(o + 4), ff.u16(o + 6)
    base = o + 8 + ((enc >> 12) & 8)
    out = []
    for i in range(count):
        if esz:
            out.append((f, base + i * esz, esz))
        else:
            t = v.ptr(f, base + 4 * i)
            out.append((t[0], t[1], v.types[ti][1]) if t else (None, 0, 0))
    return out


if __name__ == '__main__':
    sys.exit(main())
