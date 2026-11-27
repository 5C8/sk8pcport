#!/usr/bin/env python3
"""ccheck.py - compile mod TUs with the exact flags of the mod library (compile_commands.json), syntax only.

Usage: python ccheck.py [--build DIR] [--obj DIR] [--limit N] file.cpp [...]
Prints each file's error count and the first errors. Exit code = number of files with errors.
"""
import argparse
import json
import os
import re
import shlex
import subprocess
import sys

ap = argparse.ArgumentParser()
ap.add_argument('--build', default=r'out\build')
ap.add_argument('--obj', default='')
ap.add_argument('--limit', type=int, default=25)
ap.add_argument('--all', action='store_true', help='print every error line')
ap.add_argument('files', nargs='+')
a = ap.parse_args()

cc = json.load(open(os.path.join(a.build, 'compile_commands.json')))
base = None
for e in cc:
    if e['file'].replace('\\', '/').endswith('mods/offboard/src/mod.cpp'):
        base = e
        break
if not base:
    sys.exit('mod.cpp not in compile_commands.json (configure first)')
args = shlex.split(base['command'], posix=False)
args = [x.strip('"') for x in args]
# drop -o <obj>, -c <file>, dependency outputs
out = []
skip = False
for i, x in enumerate(args):
    if skip:
        skip = False
        continue
    if x in ('-o', '-c', '-MF', '-MT'):
        skip = True
        continue
    if x in ('-MD', '-MMD'):
        continue
    out.append(x)
bad = 0
for f in a.files:
    f = os.path.abspath(f)
    cmd = out + ['-ferror-limit=0', '-fno-color-diagnostics']
    if a.obj:
        os.makedirs(a.obj, exist_ok=True)
        cmd += ['-c', f, '-o', os.path.join(a.obj, os.path.splitext(os.path.basename(f))[0] + '.obj')]
    else:
        cmd += ['-fsyntax-only', f]
    r = subprocess.run(cmd, cwd=base['directory'], capture_output=True, text=True, errors='replace')
    errs = [l for l in r.stderr.splitlines() if ' error:' in l]
    print('%-70s %d errors' % (os.path.basename(f), len(errs)))
    if errs:
        bad += 1
        for l in (errs if a.all else errs[:a.limit]):
            l = re.sub(r'^.*[\\/]mods[\\/]offboard[\\/]', '', l)
            l = re.sub(r'^E:[\\/]Skate1PC_build[\\/]offboard_src[\\/]source[\\/]sk8[\\/]code[\\/]', 'S1:', l)
            print('   ', l[:260])
sys.exit(bad)
