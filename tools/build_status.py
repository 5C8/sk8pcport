#!/usr/bin/env python3
"""Build dashboard: compile everything that can compile, report what cannot and why.

    python tools/build_status.py [preset] [ninja targets ...] [options]

    preset         CMake preset (default win32-relwithdebinfo); configured on first use
    targets        limit the build to these libraries (default: everything)
    --no-build     do not run ninja; rebuild the report from the last captured log
    --keep-going=N ninja -k N (default 0 = never stop)
    -j N           ninja job count
    --top N        number of error signatures listed (default 40)
    --no-branch-check  skip tools/check_branches.py (platform-macro branch check, docs/branch_audit.md)

It runs `ninja -k 0` in out/build/<preset> (incremental: objects that already compiled are not
rebuilt; failed ones are retried), reads the compiler output of every failed translation unit
and writes

    docs/build_status.md     totals per library, error signatures ranked by blocked TUs
    docs/build_status.tsv    one row per translation unit

A partial run (targets given) only updates the rows of those libraries; the other rows are kept
from the previous full run (out/build/<preset>/build_status.json).

Reading the report: "first error" counts are disjoint (each failing TU has exactly one first
error); "any error" counts say in how many TUs a signature shows up within the first
SK8_ERROR_LIMIT errors, so fixing a high "any" signature does not necessarily turn TUs green.
"""
import collections
import datetime
import json
import os
import re
import subprocess
import sys

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
SRC = os.path.join(REPO, 'source').replace('\\', '/')

ERR_RE = re.compile(r'^(.*?)[:(](\d+)[:,](\d+)\)?: (fatal error|error): (.*)$')
ERR_NOLOC_RE = re.compile(r'^(?:clang\+\+|clang|lld-link|[^:]+\.exe): (fatal error|error): (.*)$')
STEP_RE = re.compile(r'^\[\d+/\d+\] ')
FAILED_RE = re.compile(r'^FAILED: (?:\[code=\d+\] )?(.*)$')


def norm_path(p):
    p = p.replace('\\', '/')
    low = p.lower()
    root = REPO.replace('\\', '/').lower() + '/'
    if low.startswith(root):
        p = p[len(root):]
    if p.startswith('source/'):
        p = p[len('source/'):]
    return p


def normalise(msg):
    """Signature of a message: paths shortened, template arguments / numbers folded."""
    m = msg.strip()
    m = re.sub(r"'[A-Za-z]:[\\/][^']*[\\/]([^'\\/]+)'", r"'\1'", m)     # absolute paths
    m = re.sub(r'\(aka [^)]*\)', '', m)
    m = re.sub(r'<[^<>\']{24,}>', '<...>', m)                           # long template args
    m = re.sub(r'\b0x[0-9a-fA-F]+\b', 'N', m)
    m = re.sub(r'(?<![A-Za-z_\'])\d+(?![A-Za-z_\'])', 'N', m)
    m = re.sub(r'\s+', ' ', m)
    return m[:200]


def error_class(sig):
    """Coarser grouping: quoted names removed."""
    c = re.sub(r"'[^']*'", "'_'", sig)
    return c[:140]


def run(cmd, cwd, log=None):
    p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out = []
    for raw in p.stdout:
        line = raw.decode('utf-8', errors='replace').rstrip('\r\n')
        out.append(line)
        if log:
            log.write(line + '\n')
    p.wait()
    return p.returncode, out


def parse_log(lines):
    """-> {object path: [output lines]} for every failed edge."""
    failed = {}
    cur = None
    for ln in lines:
        m = FAILED_RE.match(ln)
        if m:
            cur = m.group(1).strip().split(' ')[0].replace('\\', '/')
            failed[cur] = []
            continue
        if STEP_RE.match(ln) or ln.startswith('ninja: '):
            cur = None
            continue
        if cur is not None:
            failed[cur].append(ln)
    return failed


def main():
    args = sys.argv[1:]
    opts = {'build': True, 'k': '0', 'j': None, 'top': 40, 'branches': True}
    pos = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == '--no-build':
            opts['build'] = False
        elif a == '--no-branch-check':
            opts['branches'] = False
        elif a.startswith('--keep-going='):
            opts['k'] = a.split('=', 1)[1]
        elif a == '-j':
            i += 1
            opts['j'] = args[i]
        elif a == '--top':
            i += 1
            opts['top'] = int(args[i])
        else:
            pos.append(a)
        i += 1
    preset = pos[0] if pos else 'win32-relwithdebinfo'
    targets = pos[1:]
    bdir = os.path.join(REPO, 'out', 'build', preset)
    logp = os.path.join(bdir, 'build_status.log')
    statep = os.path.join(bdir, 'build_status.json')

    if not os.path.exists(os.path.join(bdir, 'build.ninja')):
        rc, out = run(['cmake', '--preset', preset], REPO)
        if rc:
            print('\n'.join(out[-30:]))
            return 1

    if opts['build']:
        cmd = ['ninja', '-k', opts['k']]
        if opts['j']:
            cmd += ['-j', opts['j']]
        cmd += targets
        with open(logp, 'w', encoding='utf-8') as log:
            rc, lines = run(cmd, bdir, log)
    else:
        lines = open(logp, encoding='utf-8').read().split('\n')

    failed = parse_log(lines)
    cc = json.load(open(os.path.join(bdir, 'compile_commands.json'), encoding='utf-8'))

    state = {}
    if os.path.exists(statep):
        try:
            state = json.load(open(statep, encoding='utf-8'))
        except ValueError:
            state = {}

    seen = set()
    for e in cc:
        obj = e.get('output', '').replace('\\', '/')
        broot = bdir.replace('\\', '/').lower() + '/'
        if obj.lower().startswith(broot):
            obj = obj[len(broot):]
        m = re.search(r'CMakeFiles/([^/]+)\.dir/', obj)
        lib = m.group(1) if m else '?'
        f = norm_path(e['file'])
        seen.add(f)
        if targets and lib not in targets and f in state:
            continue                                    # partial run: keep the old row
        row = {'lib': lib, 'file': f, 'errors': []}
        if obj in failed:
            row['status'] = 'fail'
            for ln in failed[obj]:
                em = ERR_RE.match(ln)
                if em:
                    row['errors'].append([norm_path(em.group(1)), int(em.group(2)), em.group(5)])
                else:
                    em = ERR_NOLOC_RE.match(ln)
                    if em:
                        row['errors'].append(['', 0, em.group(2)])
            if not row['errors']:
                tail = [l for l in failed[obj][1:] if l.strip()]
                row['errors'].append(['', 0, (tail[0] if tail else 'failed without a diagnostic')])
        elif os.path.exists(os.path.join(bdir, obj)):
            row['status'] = 'pass'
        else:
            row['status'] = 'not-built'
        state[f] = row
    for f in list(state):
        if f not in seen:
            del state[f]
    json.dump(state, open(statep, 'w', encoding='utf-8'), indent=0)

    rows = sorted(state.values(), key=lambda r: (r['lib'].lower(), r['file']))
    libs = collections.OrderedDict()
    for r in rows:
        d = libs.setdefault(r['lib'], collections.Counter())
        d[r['status']] += 1
        d['total'] += 1

    first = collections.Counter()
    anyc = collections.Counter()
    first_libs = collections.defaultdict(collections.Counter)
    where = {}
    klass = collections.Counter()
    first_file = collections.Counter()
    for r in rows:
        if r['status'] != 'fail':
            continue
        sigs = []
        for loc, line, msg in r['errors']:
            s = normalise(msg)
            sigs.append(s)
            where.setdefault(s, '%s:%d' % (loc, line) if loc else '')
        first[sigs[0]] += 1
        first_libs[sigs[0]][r['lib']] += 1
        klass[error_class(sigs[0])] += 1
        loc = r['errors'][0][0]
        first_file[loc or '(no location)'] += 1
        for s in set(sigs):
            anyc[s] += 1

    tot = collections.Counter(r['status'] for r in rows)
    n = len(rows)
    md = []
    md.append('# Build status: %s' % preset)
    md.append('')
    md.append('Generated by `tools/build_status.py` on %s. Do not edit.'
              % datetime.datetime.now().strftime('%Y-%m-%d %H:%M'))
    md.append('')
    md.append('**%d translation units: %d pass, %d fail, %d not built.** %d of %d libraries are '
              'fully green.' % (n, tot['pass'], tot['fail'], tot['not-built'],
                                sum(1 for d in libs.values() if d['pass'] == d['total']),
                                len(libs)))
    md.append('')
    if opts['branches']:
        # Platform-macro branch check (tools/check_branches.py): every TU has the prelude, no undefined
        # EA_ / SK8_ / rw / package configuration macro is tested in #if (docs/branch_audit.md).
        subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'check_branches.py'), preset, '--quiet'] +
                       (['-j', opts['j']] if opts['j'] else []), cwd=REPO)
    bcp = os.path.join(bdir, 'check_branches.json')
    if os.path.exists(bcp):
        bc = json.load(open(bcp, encoding='utf-8'))
        nb = len(bc['no_prelude']) + len(bc['vocabulary']) + len(bc['undefined'])
        md.append('**Branch check** (`tools/check_branches.py`): %s: %d TUs without the prelude, %d unknown '
                  'EABase names, %d undefined configuration macros in `#if` (%d allowed), %d TUs did not preprocess.'
                  % ('clean' if not nb else '%d PROBLEMS' % nb, len(bc['no_prelude']), len(bc['vocabulary']),
                     len(bc['undefined']), len(bc['allowed']), len(bc['preprocess_errors'])))
        md.append('')
    md.append('## Libraries')
    md.append('')
    md.append('| library | TUs | pass | fail | not built |')
    md.append('|---|---|---|---|---|')
    for lib, d in libs.items():
        mark = '**%s**' % lib if d['pass'] == d['total'] else lib
        md.append('| %s | %d | %d | %d | %d |' % (mark, d['total'], d['pass'], d['fail'],
                                                  d['not-built']))
    md.append('')
    md.append('## First-error signatures (each failing TU counted once)')
    md.append('')
    md.append('| # | TUs (first) | TUs (any) | signature | first seen at | libraries |')
    md.append('|---|---|---|---|---|---|')
    for i, (s, c) in enumerate(first.most_common(opts['top']), 1):
        ls = ', '.join('%s %d' % kv for kv in first_libs[s].most_common(6))
        if len(first_libs[s]) > 6:
            ls += ', ...'
        md.append('| %d | %d | %d | `%s` | %s | %s |' % (i, c, anyc[s], s.replace('|', '\\|').replace('`', "'"),
                                                        where.get(s, ''), ls))
    md.append('')
    md.append('## Error classes of the first errors (quoted names folded)')
    md.append('')
    md.append('| TUs | class |')
    md.append('|---|---|')
    for s, c in klass.most_common(25):
        md.append('| %d | `%s` |' % (c, s.replace('|', '\\|').replace('`', "'")))
    md.append('')
    md.append('## Files holding the first error')
    md.append('')
    md.append('| TUs blocked | file |')
    md.append('|---|---|')
    for s, c in first_file.most_common(30):
        md.append('| %d | %s |' % (c, s))
    md.append('')
    md.append('## Signatures by TUs in which they appear at all (within the error limit)')
    md.append('')
    md.append('| TUs (any) | signature | first seen at |')
    md.append('|---|---|---|')
    for s, c in anyc.most_common(opts['top']):
        md.append('| %d | `%s` | %s |' % (c, s.replace('|', '\\|').replace('`', "'"), where.get(s, '')))
    md.append('')
    with open(os.path.join(REPO, 'docs', 'build_status.md'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('\n'.join(md))
    with open(os.path.join(REPO, 'docs', 'build_status.tsv'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('library\tfile\tstatus\terrors\tfirst_error_at\tfirst_error\n')
        for r in rows:
            if r['errors']:
                loc, line, msg = r['errors'][0]
                at = '%s:%d' % (loc, line) if loc else ''
            else:
                at, msg = '', ''
            o.write('%s\t%s\t%s\t%d\t%s\t%s\n' % (r['lib'], r['file'], r['status'], len(r['errors']),
                                                at, msg.replace('\t', ' ')))

    print('%d TUs: %d pass, %d fail, %d not built' % (n, tot['pass'], tot['fail'], tot['not-built']))
    show = targets or []
    for lib, d in libs.items():
        if lib in show:
            print('  %-24s %d/%d' % (lib, d['pass'], d['total']))
    for s, c in first.most_common(12 if not targets else 0):
        print('  %4d  %s' % (c, s[:150]))
    if targets:
        for r in rows:
            if r['lib'] in targets and r['status'] == 'fail':
                print('  FAIL %s' % r['file'])
                for loc, line, msg in r['errors'][:6]:
                    print('       %s:%d: %s' % (loc, line, msg[:170]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
