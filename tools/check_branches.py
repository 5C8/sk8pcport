#!/usr/bin/env python3
"""Branch check: no PC translation unit may test a platform / package configuration macro that is not
defined at that point (docs/branch_audit.md).

    python tools/check_branches.py [preset] [-j N] [--quiet]

The bug class: `#if defined(EA_PLATFORM_XENON) ... #else`, `#if EA_SYSTEM_LITTLE_ENDIAN`,
`#if defined(EA_PROCESSOR_X86)` in a TU that never included EABase silently took the wrong branch.
`port/xdk_shim/sk8_platform_prelude.h` (force-included into every TU by cmake/sk8_compile.cmake)
makes EABase's configuration exist from the first line; this script keeps it that way:

1. prelude: every TU of the PC build (compile_commands.json entries with -DSK8_PC=1) force-includes
   sk8_platform_prelude.h before anything else;
2. vocabulary: every EA_PLATFORM_ / EA_PROCESSOR_ / EA_SYSTEM_ / EA_COMPILER_ / EA_ASM_STYLE_ name that
   a conditional directive of the tree tests is one EABase knows (a misspelt name is always "undefined");
3. undefined use: every TU is preprocessed with -Wundef-prefix for the configuration prefixes
   (EA_, SK8_, rwHOST_, rwTARGET_, rwLIENDIAN/rwBIENDIAN users, RWMATH_, EASTL_, EATHREAD_); a
   `#if X` / `#elif X` on an undefined X of those prefixes is a problem unless it is listed in
   tools/check_branches_allow.tsv (reviewed: the author meant "not defined = 0").

Exit status 0 = clean. Writes out/build/<preset>/check_branches.json (read by tools/build_status.py).
"""
import json
import os
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ROOT = REPO.replace('\\', '/')
PRELUDE = 'port/xdk_shim/sk8_platform_prelude.h'
EABASE = 'source/packages/EABase/2.0.13/include/common/eabase'
PREFIXES = 'EA_,SK8_,rwHOST_,rwTARGET_,RWMATH_,EASTL_,EATHREAD_'
FAMILY = re.compile(r'\b(EA_(?:PLATFORM|PROCESSOR|SYSTEM|COMPILER|ASM_STYLE)_\w+)')
DIRECTIVE = re.compile(r'^\s*#\s*(?:if|ifdef|ifndef|elif|elifdef|elifndef)\b(.*)$')
UNDEF = re.compile(r"^(.*?):(\d+):(\d+): warning: '(\w+)' is not defined, evaluates to 0")
SOURCE_EXT = re.compile(r'\.(h|hpp|hxx|inl|c|cc|cpp|cxx)$', re.I)


def rel(p):
    p = p.replace('\\', '/')
    if p.lower().startswith(ROOT.lower() + '/'):
        p = p[len(ROOT) + 1:]
    return p


def tu_args(entry):
    """compile command -> (argument list, source)"""
    args = shlex.split(entry['command'].replace('\\', '/'), posix=True)
    out, src, skip = [], None, False
    for i, a in enumerate(args):
        if skip:
            skip = False
            continue
        if a in ('-o', '-MF', '-MT'):
            skip = True
            continue
        if a == '-c':
            src = args[i + 1]
            skip = True
            continue
        if a in ('-MD', '-w'):
            continue
        out.append(a)
    return out, src


def check_prelude(entries):
    bad = []
    for e in entries:
        args, _ = tu_args(e)
        inc = [args[i + 1] for i, a in enumerate(args[:-1]) if a == '-include'] + \
              [a[len('-include'):] for a in args if a.startswith('-include') and a != '-include']
        if not inc or not inc[0].replace('\\', '/').endswith(PRELUDE):
            bad.append(rel(e['file']))
    return bad


def vocabulary():
    known = set()
    for dp, _, fn in os.walk(os.path.join(REPO, EABASE)):
        for f in fn:
            known |= set(FAMILY.findall(open(os.path.join(dp, f), encoding='latin-1').read()))
    return known


GUARD = re.compile(r'(_H|_H_|_HPP|_INCLUDED|_INL)$')
CONFIG = re.compile(r'\b(?:EA_\w+|SK8_\w+|rw(?:HOST|TARGET)_\w+|rw(?:LI|BI)ENDIAN|RWMATH_\w+|EASTL_\w+|EATHREAD_\w+)')


def check_vocabulary(files):
    """-> (unknown EABase family names, number of conditional directives testing configuration macros)"""
    known = vocabulary()
    bad = []
    inventory = 0
    for p in sorted(files):
        if EABASE in p:
            continue
        try:
            lines = open(os.path.join(REPO, p), encoding='latin-1').read().split('\n')
        except OSError:
            continue
        for i, ln in enumerate(lines, 1):
            m = DIRECTIVE.match(ln)
            if m:
                cond = m.group(1)
                names = [n for n in CONFIG.findall(cond) if not GUARD.search(n)]   # include guards are not config
                if names:
                    inventory += 1
                for n in FAMILY.findall(cond):
                    if n not in known:
                        bad.append([p, i, n])
    return bad, inventory


def preprocess(entry):
    """-> (files reached, [(file, line, macro)] undefined uses, error text)"""
    args, src = tu_args(entry)
    cmd = args + ['-E', '-Wno-everything', '-Wundef-prefix=' + PREFIXES, src]
    p = subprocess.run(cmd, cwd=entry['directory'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    files = set()
    for m in re.finditer(rb'^# \d+ "([^"]+)"', p.stdout, re.M):
        f = rel(m.group(1).decode('utf-8', 'replace').replace('//', '/'))
        if not f.startswith('<') and ':' not in f[:3] and SOURCE_EXT.search(f):
            files.add(f)
    uses = []
    errs = []
    for ln in p.stderr.decode('utf-8', 'replace').splitlines():
        m = UNDEF.match(ln)
        if m:
            uses.append((rel(m.group(1)), int(m.group(2)), m.group(4)))
        elif ': error:' in ln or ': fatal error:' in ln:
            errs.append(ln)
    return files, uses, (errs[0] if p.returncode and errs else ('exit %d' % p.returncode if p.returncode else ''))


def load_allow():
    allow = {}
    p = os.path.join(REPO, 'tools', 'check_branches_allow.tsv')
    if os.path.exists(p):
        for ln in open(p, encoding='utf-8'):
            if not ln.strip() or ln.startswith('#'):
                continue
            f = ln.rstrip('\n').split('\t')
            allow[(f[0], f[1])] = f[2] if len(f) > 2 else ''
    return allow


def main():
    argv = sys.argv[1:]
    jobs = max(1, (os.cpu_count() or 2) // 2)
    quiet = '--quiet' in argv
    if '-j' in argv:
        jobs = int(argv[argv.index('-j') + 1])
        del argv[argv.index('-j'):argv.index('-j') + 2]
    argv = [a for a in argv if not a.startswith('--')]
    preset = argv[0] if argv else 'win32-relwithdebinfo'
    bdir = os.path.join(REPO, 'out', 'build', preset)
    cc = json.load(open(os.path.join(bdir, 'compile_commands.json'), encoding='utf-8'))
    entries = [e for e in cc if '-DSK8_PC=1' in e['command']]

    no_prelude = check_prelude(entries)

    reached = set()
    undefined = {}
    pp_errors = []
    with ThreadPoolExecutor(jobs) as ex:
        for e, (files, uses, err) in zip(entries, ex.map(preprocess, entries)):
            reached |= files
            if err:
                pp_errors.append([rel(e['file']), err[:300]])
            for f, line, macro in uses:
                undefined.setdefault((f, line, macro), set()).add(rel(e['file']))

    # the tree's own files only (not the Windows SDK / CRT, not fetched third-party code)
    own = {f for f in reached if f.startswith(('source/', 'port/'))}
    vocab_bad, inventory = check_vocabulary(own)

    allow = load_allow()
    problems, allowed = [], []
    for (f, line, macro), tus in sorted(undefined.items()):
        if not f.startswith(('source/', 'port/')):
            continue
        row = [f, line, macro, len(tus), sorted(tus)[0]]
        (allowed if (f, macro) in allow else problems).append(row)

    report = {'tus': len(entries), 'files': len(own), 'config_conditionals': inventory, 'no_prelude': no_prelude, 'vocabulary': vocab_bad,
              'undefined': problems, 'allowed': allowed, 'preprocess_errors': pp_errors}
    json.dump(report, open(os.path.join(bdir, 'check_branches.json'), 'w', encoding='utf-8'), indent=1)

    n_bad = len(no_prelude) + len(vocab_bad) + len(problems)
    print('branch check: %d TUs, %d files, %d conditionals on configuration macros: %d without the prelude, %d unknown EABase names, '
          '%d undefined configuration macros in #if (%d allowed), %d TUs did not preprocess'
          % (len(entries), len(own), inventory, len(no_prelude), len(vocab_bad), len(problems), len(allowed), len(pp_errors)))
    if not quiet:
        for f in no_prelude[:20]:
            print('  no prelude: %s' % f)
        for f, line, n in vocab_bad[:40]:
            print('  unknown EABase name: %s:%d: %s' % (f, line, n))
        for f, line, macro, n, tu in problems[:80]:
            print('  undefined: %s:%d: %s (%d TUs, e.g. %s)' % (f, line, macro, n, tu))
    return 1 if n_bad else 0


if __name__ == '__main__':
    sys.exit(main())
