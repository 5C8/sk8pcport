#!/usr/bin/env python3
"""Generate the CMake source lists of the Skate 1 PC build.

    python tools/gen_sources.py            (run from anywhere; paths are relative to the repo)

Method (docs/survey_build.md 1.5, updated for the relocated tree):
  * walk source/{sk8,packages,build} (packages/xenonsdk is never touched);
  * resolve every `#include "x.cpp|x.c"`: a file that includes sources is a bulk UNIT, a file
    included by a unit is a MEMBER (never compiled on its own), everything else is DIRECT
    (one translation unit per file);
  * translation units = units + direct files, minus cmake/excluded_sources.tsv
    (dead code and platform-bound sources; each row names the lane that owns the PC twin);
  * every translation unit is assigned to one static library:
        packages/<pkg>/...                                   -> <pkg>
        packages/chaosrwbuilder/dev/build/<grp>/<pkg>/...    -> <pkg>   (EA's bulk-build units)
        build/<grp>/<pkg>/...                                -> <pkg>
        sk8/code/<section>/...                               -> sk8_<section>

Outputs (all committed):
  cmake/sources/<library>.cmake    set(SK8_SOURCES_<library> ...) paths relative to source/
  cmake/sources/_libraries.cmake   set(SK8_LIBRARIES ...)
  cmake/sources/tu_map.tsv         file, class, library, included_by, excluded-by-rule
  cmake/sources/excluded.tsv       every file kept out of the PC build, with lane + reason

Re-run after adding/removing/renaming a source or editing a bulk unit's include list.
"""
import collections
import fnmatch
import os
import re
import sys

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ROOT = os.path.join(REPO, 'source')
OUT = os.path.join(REPO, 'cmake', 'sources')
EXCL = os.path.join(REPO, 'cmake', 'excluded_sources.tsv')
SRC_EXT = ('.cpp', '.c', '.cc', '.cxx')
INC_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^">]+)[">]', re.M)
# comments are stripped before the include scan (units carry commented-out member lists)
COMMENT_RE = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)

# canonical library name for package directories whose bulk units live elsewhere / differ in case
CANON = {}


DIRECTIVE_RE = re.compile(r'^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif|include)\b(.*)$', re.M)
XENON_RE = re.compile(r'(!?)\s*defined\s*\(?\s*(EA_PLATFORM_XENON|_XBOX|XBOX|_XENON)\b')


def pc_source_includes(txt):
    """Source files a unit #includes in the PC configuration: includes inside a block that is
    only active on Xbox 360 (#if defined(EA_PLATFORM_XENON) ...) are skipped, the matching
    #else/#elif branch is taken.  Other conditions are assumed true."""
    out = []
    stack = []      # per #if level: [active_now, some_branch_taken, is_platform_chain]
    for m in DIRECTIVE_RE.finditer(txt):
        kw, rest = m.group(1), m.group(2)
        live = all(s[0] for s in stack)
        if kw in ('if', 'ifdef', 'ifndef'):
            x = XENON_RE.search(rest) if kw == 'if' else None
            if kw == 'ifdef' and re.match(r'\s*(EA_PLATFORM_XENON|_XBOX|XBOX)\b', rest):
                stack.append([False, False, True])
            elif x:
                act = bool(x.group(1))          # "!defined(XENON)" is active on PC
                stack.append([act, act, True])
            else:
                stack.append([True, True, False])
        elif kw == 'elif' and stack:
            st = stack[-1]
            if st[2]:
                x = XENON_RE.search(rest)
                act = (not st[1]) and not (x and not x.group(1))
                st[0] = act
                st[1] = st[1] or act
        elif kw == 'else' and stack:
            st = stack[-1]
            if st[2]:
                st[0] = not st[1]
                st[1] = True
        elif kw == 'endif' and stack:
            stack.pop()
        elif kw == 'include' and live:
            mm = re.match(r'[ \t]*[<"]([^">]+)[">]', rest)
            if mm:
                out.append(mm.group(1))
    return out


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def walk_sources():
    out = []
    for top in ('sk8', 'packages', 'build'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, top)):
            dn[:] = [d for d in dn if d.lower() != 'xenonsdk']
            for f in fn:
                if f.lower().endswith(SRC_EXT):
                    out.append(rel(os.path.join(dp, f)))
    return sorted(out)


def include_roots():
    roots = ['', 'sk8/code', 'sk8']
    pk = os.path.join(ROOT, 'packages')
    for pkg in sorted(os.listdir(pk)):
        pd = os.path.join(pk, pkg)
        if not os.path.isdir(pd) or pkg.lower() == 'xenonsdk':
            continue
        CANON[pkg.lower()] = pkg
        roots.append('packages/' + pkg)
        for ver in sorted(os.listdir(pd)):
            vd = os.path.join(pd, ver)
            if not os.path.isdir(vd):
                continue
            roots.append('packages/%s/%s' % (pkg, ver))
            for sub in ('include', 'source', 'src', 'dev', 'include/rw', 'dev/generated',
                        'sk8network'):
                if os.path.isdir(os.path.join(vd, sub)):
                    roots.append('packages/%s/%s/%s' % (pkg, ver, sub))
    return roots


def library_of(f):
    p = f.split('/')
    if p[0] == 'sk8':
        if len(p) > 3:
            return 'sk8_' + p[2].lower()
        return 'sk8_main'           # sk8/code/pch.cpp and friends
    if p[0] == 'build':             # build/<grp>/<pkg>/<ver>/...
        return CANON.get(p[2].lower(), p[2])
    if p[1] == 'chaosrwbuilder':    # packages/chaosrwbuilder/dev/build/<grp>/<pkg>/...
        return CANON.get(p[5].lower(), p[5])
    return p[1]


def load_exclusions():
    rules = []
    if os.path.exists(EXCL):
        for ln in open(EXCL, encoding='utf-8'):
            ln = ln.rstrip('\n')
            if not ln.strip() or ln.startswith('#'):
                continue
            parts = [x.strip() for x in ln.split('\t')]
            while len(parts) < 3:
                parts.append('')
            rules.append(tuple(parts[:3]))
    return rules


def match_excl(rules, f):
    fl = f.lower()
    for pat, lane, why in rules:
        if fnmatch.fnmatchcase(fl, pat.lower()):
            return pat, lane, why
    return None


def main():
    allsrc = walk_sources()
    allset = {f.lower(): f for f in allsrc}
    bybase = collections.defaultdict(list)
    for f in allsrc:
        bybase[os.path.basename(f).lower()].append(f)
    roots = include_roots()

    def resolve(fromfile, inc):
        inc = inc.replace('\\', '/')
        cands = [os.path.normpath(os.path.join(os.path.dirname(fromfile), inc))]
        cands += [os.path.normpath(os.path.join(r, inc)) for r in roots]
        for c in cands:
            c = c.replace('\\', '/').lower()
            if c in allset:
                return allset[c]
        hits = bybase.get(os.path.basename(inc).lower())
        if hits:
            suff = [h for h in hits if h.lower().endswith(inc.lower().lstrip('./'))] or hits
            if len(suff) == 1:
                return suff[0]
            pk = '/'.join(fromfile.split('/')[:3])
            same = [h for h in suff if h.startswith(pk)]
            return (same or suff)[0]
        return None

    rules = load_exclusions()
    included_by = collections.defaultdict(set)
    xenon_by = collections.defaultdict(set)     # every includer, whatever the platform branch
    includes_of = {}
    unresolved = []
    for f in allsrc:
        ex = match_excl(rules, f)
        if ex and ex[1] == 'dead':      # a dead unit does not own its includes
            includes_of[f] = []
            continue
        txt = open(os.path.join(ROOT, f), encoding='utf-8', errors='replace').read()
        txt = COMMENT_RE.sub('', txt)
        lst = []
        for inc in pc_source_includes(txt):
            if inc.lower().endswith(SRC_EXT):
                tgt = resolve(f, inc)
                if tgt is None:
                    unresolved.append((f, inc))
                elif tgt != f:
                    lst.append(tgt)
                    included_by[tgt].add(f)
        includes_of[f] = lst
        # sources reached only through an Xbox-360-only branch of a unit: the PC build uses the
        # platform twin named in the other branch, so they are not translation units either
        for inc in INC_RE.findall(txt):
            if inc.lower().endswith(SRC_EXT):
                tgt = resolve(f, inc)
                if tgt is not None and tgt != f:
                    xenon_by[tgt].add(f)

    libs = collections.defaultdict(list)
    rows = []
    excluded = []
    warn = []
    for f in allsrc:
        if f in included_by:
            cls = 'member'
        elif includes_of[f]:
            cls = 'unit'
        else:
            cls = 'direct'
        lib = library_of(f)
        ex = match_excl(rules, f)
        if cls == 'member':
            if ex:
                # an excluded member must be guarded inside the unit that includes it
                live = [u for u in included_by[f] if not match_excl(rules, u)]
                for u in live:
                    warn.append('excluded member %s is still #included by live unit %s' % (f, u))
            # an excluded member, or one whose every includer is excluded, is out of the build
            if ex:
                excluded.append((f, ex[1], ex[2]))
            elif all(match_excl(rules, u) for u in included_by[f]):
                first = sorted(included_by[f])[0]
                r = match_excl(rules, first)
                excluded.append((f, r[1], 'member of excluded unit %s' % first))
        elif ex:
            excluded.append((f, ex[1], ex[2]))
        elif f in xenon_by:
            cls = 'xenon-member'
            excluded.append((f, 'xenon', 'Xbox 360 branch of %s; the PC build compiles the twin '
                             'in the other branch' % sorted(xenon_by[f])[0]))
        else:
            libs[lib].append(f)
        rows.append((f, cls, lib, ';'.join(sorted(included_by.get(f, []))), ex[0] if ex else ''))

    os.makedirs(OUT, exist_ok=True)
    keep = {'_libraries.cmake', 'tu_map.tsv', 'excluded.tsv'}
    for lib, files in sorted(libs.items()):
        name = lib + '.cmake'
        keep.add(name)
        with open(os.path.join(OUT, name), 'w', encoding='utf-8', newline='\n') as o:
            o.write('# Generated by tools/gen_sources.py - do not edit.\n')
            o.write('set(SK8_SOURCES_%s\n' % lib)
            for f in files:
                o.write('  "%s"\n' % f)
            o.write(')\n')
    for f in os.listdir(OUT):
        if f not in keep:
            os.remove(os.path.join(OUT, f))
    with open(os.path.join(OUT, '_libraries.cmake'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('# Generated by tools/gen_sources.py - do not edit.\n')
        o.write('set(SK8_LIBRARIES\n')
        for lib in sorted(libs, key=str.lower):
            o.write('  %s\n' % lib)
        o.write(')\n')
    with open(os.path.join(OUT, 'tu_map.tsv'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('file\tclass\tlibrary\tincluded_by\texcluded_by_rule\n')
        for r in rows:
            o.write('\t'.join(r) + '\n')
    with open(os.path.join(OUT, 'excluded.tsv'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('file\tlane\treason\n')
        for r in sorted(excluded):
            o.write('\t'.join(r) + '\n')

    cnt = collections.Counter(r[1] for r in rows)
    ntu = sum(len(v) for v in libs.values())
    print('sources: %d  (unit %d, member %d, direct %d)' % (len(rows), cnt['unit'], cnt['member'],
                                                          cnt['direct']))
    print('libraries: %d   translation units: %d   excluded files: %d' % (len(libs), ntu,
                                                                           len(excluded)))
    lanes = collections.Counter(e[1] for e in excluded)
    print('excluded by lane: ' + ', '.join('%s %d' % kv for kv in sorted(lanes.items())))
    for f, inc in unresolved:
        print('UNRESOLVED source include: %s -> %s' % (f, inc))
    for w in warn:
        print('WARNING: ' + w)
    if '-v' in sys.argv:
        for lib in sorted(libs, key=str.lower):
            print('  %-28s %4d' % (lib, len(libs[lib])))
    return 0


if __name__ == '__main__':
    sys.exit(main())
