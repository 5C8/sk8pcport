#!/usr/bin/env python3
"""Rewrite #include spellings to the on-disk case and '/' separators (docs/linux_port.md).

The tree was written on case-insensitive Windows: `#include "EABase/eabase.h"` finds eabase/eabase.h there, and
`#include "foo\\bar.h"` uses a backslash. On Linux both fail. This resolves every include of every translation unit
of a build exactly as the Windows compiler does (the includer's directory first for quoted includes, then the
TU's -I / -iquote directories in order; the first case-insensitive match wins) and rewrites the spelling to the
matched file's real case with '/' separators. On Windows the result is the same file, so the change is neutral
there. Re-run after merging code that adds includes:

    python3 tools/linux/fix_include_case.py out/build/<linux preset>/compile_commands.json [--dry-run]
"""
import json
import os
import re
import shlex
import sys

INCLUDE_RE = re.compile(rb'^([ \t]*#[ \t]*include[ \t]*)([<"])([^>"\r\n]+)([>"])', re.M)

_dir_cache = {}


def listdir_ci(d):
    m = _dir_cache.get(d)
    if m is None:
        m = {}
        try:
            for n in os.listdir(d):
                m.setdefault(n.lower(), []).append(n)
        except OSError:
            pass
        _dir_cache[d] = m
    return m


def resolve_ci(base, rel):
    """(real path, real-case relative spelling) of base/rel matched case-insensitively, or None."""
    parts = [p for p in rel.replace('\\', '/').split('/') if p not in ('', '.')]
    cur = base
    out = []
    for i, p in enumerate(parts):
        if p == '..':
            cur = os.path.dirname(cur)
            out.append('..')
            continue
        names = listdir_ci(cur).get(p.lower())
        if not names:
            return None
        name = p if p in names else names[0]
        nxt = os.path.join(cur, name)
        if i < len(parts) - 1 and not os.path.isdir(nxt):
            return None
        cur = nxt
        out.append(name)
    if not os.path.isfile(cur):
        return None
    return cur, '/'.join(out)


def tu_dirs(entry):
    args = shlex.split(entry['command']) if 'command' in entry else entry['arguments']
    quote, angle = [], []
    i = 0
    while i < len(args):
        a = args[i]
        for flag, lst in (('-iquote', quote), ('-I', angle), ('-isystem', angle)):
            if a == flag and i + 1 < len(args):
                lst.append(os.path.normpath(os.path.join(entry['directory'], args[i + 1])))
                i += 1
                break
            if a.startswith(flag) and len(a) > len(flag) and flag != '-isystem':
                lst.append(os.path.normpath(os.path.join(entry['directory'], a[len(flag):])))
                break
        i += 1
    return quote, angle


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    db = json.load(open(sys.argv[1]))
    dry = '--dry-run' in sys.argv
    root = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
    seen = set()
    edits = {}   # file -> {old spelling: new spelling}
    unresolved = set()
    for entry in db:
        src = os.path.normpath(os.path.join(entry['directory'], entry['file']))
        if not src.startswith(root):
            continue
        quote, angle = tu_dirs(entry)
        key_dirs = tuple(quote + angle)
        stack = [src]
        while stack:
            f = stack.pop()
            if (f, key_dirs) in seen:
                continue
            seen.add((f, key_dirs))
            try:
                data = open(f, 'rb').read()
            except OSError:
                continue
            for m in INCLUDE_RE.finditer(data):
                spelled = m.group(3).decode('latin-1').strip()
                search = ([os.path.dirname(f)] + quote if m.group(2) == b'"' else []) + angle
                hit = None
                for d in search:
                    exact = os.path.join(d, spelled.replace('\\', '/'))
                    if os.path.isfile(exact):
                        hit = (exact, spelled.replace('\\', '/'))
                        break
                    r = resolve_ci(d, spelled)
                    if r:
                        hit = r
                        break
                if not hit:
                    unresolved.add(spelled)
                    continue
                real, fixed = hit
                if fixed != spelled and f.startswith(root):
                    edits.setdefault(f, {})[spelled] = fixed
                if real.startswith(root):
                    stack.append(os.path.normpath(real))
    changed = 0
    for f, rep in sorted(edits.items()):
        data = open(f, 'rb').read()

        def sub(m):
            s = m.group(3).decode('latin-1').strip()
            if s in rep:
                return m.group(1) + m.group(2) + rep[s].encode('latin-1') + m.group(4)
            return m.group(0)

        new = INCLUDE_RE.sub(sub, data)
        if new != data:
            changed += 1
            rel = os.path.relpath(f, root)
            for a, b in rep.items():
                print(f'{rel}: {a} -> {b}')
            if not dry:
                open(f, 'wb').write(new)
    print(f'{changed} files {"would change" if dry else "changed"}; {len(unresolved)} include names not found in the tree '
          f'(system headers or dead branches)', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
