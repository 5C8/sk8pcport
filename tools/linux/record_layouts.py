#!/usr/bin/env python3
"""Dump the size / alignment / field offsets of every record the game's translation units define (docs/linux_port.md).

The Linux build keeps the Windows build's data layouts (MSVC x86: -malign-double, -mms-bitfields, 16-bit wchar_t),
but the Itanium C++ ABI still differs in places (pointers to members are 8 bytes, tail padding of non-POD bases is
reused, libstdc++ containers have other sizes than the MSVC STL's). Pools and tables of the game sized by hand for
the console / Windows layout overflow when a type grows. Run this on both builds and compare:

    python3 tools/linux/record_layouts.py out/build/<preset>/compile_commands.json --out layouts_linux.json
    python  tools/linux/record_layouts.py <windows build>/compile_commands.json --out layouts_win.json
    python3 tools/linux/record_layouts.py --diff layouts_win.json layouts_linux.json

Only game libraries' TUs (the ones force-including the platform prelude) are dumped; -fsyntax-only, in parallel.
"""
import concurrent.futures
import json
import os
import re
import shlex
import subprocess
import sys

TYPE_RE = re.compile(r'^Type: (.*)$')
SIZE_RE = re.compile(r'^\s+Size:(\d+)')
ALIGN_RE = re.compile(r'^\s+Alignment:(\d+)')
OFFS_RE = re.compile(r'^\s+FieldOffsets: \[(.*)\]>?')


def dump(entry):
    if 'command' in entry:
        args = shlex.split(entry['command'], posix=(os.name != 'nt'))
        if os.name == 'nt':
            args = [a[1:-1] if len(a) >= 2 and a[0] == '"' and a[-1] == '"' else a for a in args]
    else:
        args = list(entry['arguments'])
    out = []
    skip = False
    for i, a in enumerate(args):
        if skip:
            skip = False
            continue
        if a in ('-o', '-MF', '-MT', '-MQ'):
            skip = True
            continue
        if a in ('-c', '-MD', '-MMD') or a.startswith('-Fo') or a.startswith('/Fo') or a.startswith('-flto'):
            continue
        out.append(a)
    out += ['-fsyntax-only', '-Xclang', '-fdump-record-layouts-simple', '-w']
    p = subprocess.run(out, cwd=entry['directory'], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    res = {}
    name = size = align = None
    for line in p.stdout.decode('latin-1').splitlines():
        m = TYPE_RE.match(line)
        if m:
            name, size, align = m.group(1), None, None
            continue
        if name is None:
            continue
        m = SIZE_RE.match(line)
        if m:
            size = int(m.group(1))
            continue
        m = ALIGN_RE.match(line)
        if m:
            align = int(m.group(1))
            continue
        m = OFFS_RE.match(line)
        if m and size is not None:
            res[name] = [size // 8, (align or 0) // 8, m.group(1).replace(' ', '')]
            name = None
    return res


def main():
    if len(sys.argv) >= 4 and sys.argv[1] == '--diff':
        a = json.load(open(sys.argv[2]))
        b = json.load(open(sys.argv[3]))
        norm = lambda n: re.sub(r'\s+', ' ', n.replace('class ', '').replace('struct ', '').replace('union ', ''))
        a = {norm(k): v for k, v in a.items()}
        b = {norm(k): v for k, v in b.items()}
        size_diff = [(k, a[k], b[k]) for k in sorted(set(a) & set(b)) if a[k][0] != b[k][0]]
        off_diff = [(k, a[k], b[k]) for k in sorted(set(a) & set(b)) if a[k][0] == b[k][0] and a[k][2] != b[k][2]]
        print(f'{len(set(a) & set(b))} records in both; {len(size_diff)} differ in size, {len(off_diff)} in field offsets only')
        for k, x, y in size_diff:
            print(f'SIZE {x[0]:6} -> {y[0]:6}  {k}')
        for k, x, y in off_diff:
            print(f'OFFS {x[0]:6}           {k}\n      {x[2]}\n      {y[2]}')
        return 0
    db = json.load(open(sys.argv[1]))
    out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else 'layouts.json'
    tus = [e for e in db if 'sk8_platform_prelude' in (e.get('command') or ' '.join(e.get('arguments', [])))
           and e['file'].endswith(('.cpp', '.cc'))]
    layouts = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 8) as ex:
        for n, res in enumerate(ex.map(dump, tus)):
            layouts.update(res)
            if n % 50 == 0:
                print(f'{n}/{len(tus)} TUs, {len(layouts)} records', file=sys.stderr)
    json.dump(layouts, open(out, 'w'), indent=0, sort_keys=True)
    print(f'{len(layouts)} records -> {out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
