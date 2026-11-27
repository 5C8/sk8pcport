#!/usr/bin/env python3
"""Regenerates vault_value_layouts.json and checks the generated classes' _LayoutStruct offsets.

Both come from the PC compiler, not from the converter: a probe TU includes every generated
attribute class header and names every attribute type the vault uses (typedef + sizeof) and every
_LayoutStruct field (offsetof / sizeof in a constant array). clang -fdump-record-layouts gives the
leaf fields of the types (-> vault_value_layouts.json, read by vault_decode.py); -emit-llvm gives
the _LayoutStruct numbers, compared with the vault's Definition offsets / sizes (an array field
must sit right after its 8-byte Attrib::Private header, which is at the definition's offset).

Usage: vault_layouts_gen.py <build dir with compile_commands.json> <xbox skater.vlt> <xbox skater.bin> <work dir>
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from vault_decode import GEN_DIR, generated_classes, main_decode  # noqa: E402


def compile_flags(build):
    cc = json.load(open(os.path.join(build, 'compile_commands.json')))
    for e in cc:
        if e['file'].replace('\\', '/').endswith('main/main_lib.cpp'):
            cmd = e['command']
            exe = cmd[1:cmd.index('"', 1)] if cmd.startswith('"') else cmd.split()[0]
            args = cmd[cmd.index('" ') + 2:] if cmd.startswith('"') else cmd.split(' ', 1)[1]
            args = args[:args.index(' -o ')].replace(' -O2', ' -O0').replace(' -g ', ' ').replace('\\', '/')
            return exe, args
    raise SystemExit('main_lib.cpp not in compile_commands.json')


def main():
    build, vlt, binf, work = sys.argv[1:5]
    os.makedirs(work, exist_ok=True)
    v = main_decode(vlt, binf, 'big')
    g = generated_classes()
    used = set()
    for c in v.classes.values():
        for d in c['defs']:
            used.add(v.types[v.type_by_key[d['type']]][0])
    for c in v.colls:
        used.update(v.types[v.type_by_key[t]][0] for t in c['types'] if t)
    src = ['#include <stddef.h>']
    src += ['#include "generated/attribsys/classes/%s"' % fn for fn in sorted(os.listdir(GEN_DIR))
            if fn.endswith('.h') and not fn.endswith('_hash.h')]
    tnames = [t for t in sorted(used) if not t.startswith('EA::Reflection::')]
    src += ['typedef %s probe_t%d;' % (t, i) for i, t in enumerate(tnames)]
    src.append('extern "C" const unsigned type_probe[] = {%s};' % ', '.join('sizeof(probe_t%d)' % i for i in range(len(tnames))))
    names, vals = [], []
    for ck, (cname, attrs, lay) in sorted(g.items(), key=lambda x: x[1][0]):
        L = 'Attrib::Gen::%s::_LayoutStruct' % cname
        for decl in lay:
            f = re.split(r'[\s\*&]', decl.split('[')[0].strip())[-1]
            vals.append('(unsigned)offsetof(%s, %s), (unsigned)sizeof(((%s*)0)->%s)' % (L, f, L, f))
            names.append((cname, f))
    src.append('extern "C" const unsigned probe_data[] = {%s};' % ',\n'.join(vals))
    cpp = os.path.join(work, 'vault_probe.cpp')
    open(cpp, 'w').write('\n'.join(src) + '\n')
    exe, args = compile_flags(build)
    rsp = os.path.join(work, 'probe.rsp')
    open(rsp, 'w').write(args + ' -Xclang -fdump-record-layouts -S -emit-llvm -c "%s" -o "%s"'
                         % (cpp.replace('\\', '/'), os.path.join(work, 'vault_probe.ll').replace('\\', '/')))
    dumpf = os.path.join(work, 'record_layouts.txt')
    with open(dumpf, 'w') as out:
        r = subprocess.run([exe, '@' + rsp], stdout=out, cwd=build)
    if r.returncode:
        raise SystemExit('probe compile failed')
    # record layouts -> leaf fields
    txt = open(dumpf, encoding='latin-1').read()
    recs = {}
    for blk in txt.split('*** Dumping AST Record Layout')[1:]:
        lines = [l for l in blk.split('\n') if '|' in l]
        m = re.match(r'(struct|class|union) (.+)', lines[0].split('|', 1)[1].strip())
        if not m:
            continue
        body, size = [], None
        for l in lines[1:]:
            a, b = l.split('|', 1)
            if b.strip().startswith('[sizeof='):
                size = int(re.search(r'sizeof=(\d+)', b).group(1))
                break
            if a.strip():
                body.append((a.strip(), (len(b) - len(b.lstrip())) // 2, b.strip()))
        recs.setdefault(m.group(2), (size, body))
    out = {}
    for n in tnames:
        if n not in recs:
            out[n] = None
            continue
        size, body = recs[n]
        out[n] = (size, [(a, decl) for i, (a, d, decl) in enumerate(body)
                         if not (i + 1 < len(body) and body[i + 1][1] > d)])
    json.dump(out, open(os.path.join(HERE, 'vault_value_layouts.json'), 'w'), indent=0)
    # _LayoutStruct offsets vs the vault's definitions
    ll = open(os.path.join(work, 'vault_probe.ll')).read()
    m = re.search(r'@probe_data = [^\[]*\[\d+ x i32\] \[(.*?)\]', ll)
    nums = [int(x.split()[1]) for x in m.group(1).split(',')]
    pc = {}
    for i, (cname, f) in enumerate(names):
        pc.setdefault(cname, {})[f] = (nums[2 * i], nums[2 * i + 1])
    bad = n = 0
    for ck, c in v.classes.items():
        cname, attrs, lay = g[ck]
        for d in c['defs']:
            if not d['flags'] & 2:
                continue
            n += 1
            an = attrs.get(d['key'], ('?%016X' % d['key'],))[0]
            f = pc.get(cname, {}).get(an)
            if d['flags'] & 1:
                hdr = pc.get(cname, {}).get('_Array_' + an)
                ok = f and hdr and hdr[0] == d['off'] and f[0] == d['off'] + 8 and f[1] == d['size'] * d['max']
            else:
                ok = f and f[0] == d['off'] and f[1] == d['size']
            if not ok:
                bad += 1
                print('LAYOUT %s.%s: vault off %d size %d max %d, PC %s' % (cname, an, d['off'], d['size'], d['max'], f))
    for t, sz in v.types:
        if t in out and out[t] is not None and out[t][0] != sz:
            print('size %s: vault %d, PC %d (elements are addressed by the vault size)' % (t, sz, out[t][0]))
    print('%d types probed, %d laid-out definitions, %d differ from the PC _LayoutStruct' % (len(tnames), n, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
