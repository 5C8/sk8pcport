#!/usr/bin/env python3
"""Compile one translation unit (syntax only) with the flags of the build, outside ninja.

    python tools/try_tu.py <path fragment> [preset] [--limit N] [--all]

The first compile_commands.json entry whose file path contains the fragment is used. Prints
the errors (first N lines, default 40; --all for everything). Handy while fixing a header:
no build lock, no object written, so it can run next to a dashboard build.
"""
import json
import os
import shlex
import subprocess
import sys

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    limit = 40
    if '--limit' in sys.argv:
        limit = int(sys.argv[sys.argv.index('--limit') + 1])
        args = [a for a in args if a != str(limit)]
    if '--all' in sys.argv:
        limit = None
    frag = args[0].replace('\\', '/').lower()
    preset = args[1] if len(args) > 1 else 'win32-relwithdebinfo'
    bdir = os.path.join(REPO, 'out', 'build', preset)
    cc = json.load(open(os.path.join(bdir, 'compile_commands.json'), encoding='utf-8'))
    hit = [e for e in cc if frag in e['file'].replace('\\', '/').lower()]
    if not hit:
        print('no translation unit matches', frag)
        return 2
    e = hit[0]
    cmd = shlex.split(e['command'], posix=False)
    cmd = [c[1:-1] if len(c) > 1 and c[0] == '"' and c[-1] == '"' else c for c in cmd]
    out = []
    skip = False
    for c in cmd:
        if skip:
            skip = False
            continue
        if c in ('-o', '-MF', '-MT'):
            skip = True
            continue
        if c == '-MD' or c == '-c':
            continue
        out.append(c)
    out.append('-fsyntax-only')
    p = subprocess.run(out, cwd=bdir, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    lines = p.stdout.decode('utf-8', errors='replace').splitlines()
    root = REPO.replace('\\', '/') + '/source/'
    shown = [l.replace('\\', '/').replace(root, '') for l in lines if 'error:' in l]
    print('%s: exit %d, %d error lines' % (e['file'].replace('\\', '/').replace(root, ''),
                                           p.returncode, len(shown)))
    for l in (shown if limit is None else shown[:limit]):
        print('  ' + l[:260])
    return p.returncode


if __name__ == '__main__':
    sys.exit(main())
