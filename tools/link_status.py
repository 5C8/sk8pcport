#!/usr/bin/env python3
"""Link status of the sk8pc executable: how far the PC build is from linking.

    python tools/link_status.py [preset] [--build] [-j N] [--reachable] [--top N]

    preset          CMake preset (default win32-relwithdebinfo); must be configured
    --build         first build what the link needs that ninja can build on its own: sk8_platform,
                    sk8rhi and the executable's object (the game libraries are left to
                    tools/build_status.py, which builds every TU that compiles)
    -j N            ninja job count for --build
    --reachable     link archives instead of every object: only what main() reaches is pulled
                    (meaningful once scaffold, which holds main(), compiles)
    --top N         symbols listed per owner in the report (default 40)

Method: every object that exists in the build tree for a current translation unit (the TUs that
compiled; a library with failing TUs has no .lib of its own) is linked into the executable like
CMake's sk8pc target (lld through the clang driver, the same system libraries) with no error
limit: every compiled TU is part of the shipped executable, so each undefined symbol is a
definition still missing somewhere.  With --reachable the objects go into a temporary archive
per library (out/build/<preset>/link_status/<lib>.lib) and only what main() reaches is pulled.

Each undefined symbol gets an owner lane:
  1. by name (D3D / XG / renderengine -> graphics, XAudio / XMA -> audio, XNet / XOnline / Plasma /
     DirtySock -> network, XContent / memcard -> save, XMVector -> cpu, Dm / PIX / XInput ... ->
     platform);
  2. else by where the source tree defines it (a definition-line index of every source, mapped
     to its library through cmake/sources/tu_map.tsv, the library to its lane); the defining
     file's TU state from docs/build_status.tsv says why it is missing (TU failed / excluded);
  3. else "unknown".

Writes docs/link_status.md and docs/link_status.tsv (symbol, owner, defining library / file, TU
state, referenced by).
"""
import collections
import datetime
import json
import os
import re
import shlex
import subprocess
import sys

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
SRC = os.path.join(REPO, 'source')
CLANG = r'C:/Program Files/LLVM/bin/clang++.exe'
LLVM_LIB = r'C:/Program Files/LLVM/bin/llvm-lib.exe'
SYSTEM_LIBS = ['kernel32', 'user32', 'gdi32', 'winspool', 'shell32', 'ole32', 'oleaut32', 'uuid',
               'comdlg32', 'advapi32', 'oldnames', 'd3d12', 'dxgi', 'dxguid', 'ws2_32', 'winmm',
               'dbghelp', 'msvcrt', 'ucrt', 'vcruntime', 'msvcprt']

# ---- owners ----------------------------------------------------------------------------------
LIB_LANE = {}
for lane, libs in {
    'graphics': 'renderengine_base sk8_render receffects receffectmaterialresolver materialman lionrec '
                'imageoperate_base colourcube tga scope',
    'audio': 'rwaudiocore Nicotine GrainPlayer spch path sk8_audio',
    'video': 'vp6 rwmovie',
    'network': 'dirtysdk PlasmaSDK sk8network netdriver GameTalk massive trap2 JuiceConsole sk8_net sk8_juice',
    'save': 'realmemcard_core realmemcard_xenon',
    'platform': 'scaffold rwfilesystem rwtimer sk8_platform sk8rhi sk8pc',
    'foundation': 'EABase EASTL eaassert eathread coreallocator endian ppmalloc xcore rwcore rwstdc rwmath '
                  'job_manager job_util rwarena_base rwbigfile rwcodec rwxml',
}.items():
    for l in libs.split():
        LIB_LANE[l] = lane

# Symbol-name rules (first match wins), applied before the definition index.
NAME_RULES = [
    ('graphics', r'\bD3D|\bXG[A-Z]|renderengine::|\bRender::|rw::graphics|\bPIXELFORMAT|Direct3D|\bD3DX'),
    ('audio', r'\bXAudio|\bXMA[A-Z]|rw::audio|\bXMP[A-Z]|\bXHV|Csis'),
    ('network', r'\bXNet|\bXOnline|\bXUser|\bXNotify|\bXShow|\bXSession|\bXFriends|\bXPresence|\bXStorage|'
                r'\bXInvite|\bXGetOverlapped|\bXCancelOverlapped|\bXEnumerate|\bXCustom|\bXTitleServer|'
                r'\bFesl::|\bPlasma|\bDirtySock|\bNetConn|\bProto[A-Z]|\bSocket[A-Z]|\bMassive|GameTalk|'
                r'\bJuice::|\bSk8::Net::|\bNet::|\bWSA|\bXLaunchNewImage|\bXRegisterThreadNotifyRoutine|'
                r'\bXGetLanguage|\bXGetLocale'),
    ('save', r'\bXContent|EA::Memcard|\bRealMemcard|\brmc::|\bMemcard'),
    ('cpu', r'__gregister_get|__mftb|\b__dcb|\b__lwsync|\bXMVector|\bXMMatrix|\bXMConvert|\bXMComparison|\b__v[a-z]+|\bXMQuaternion'),
    ('platform', r'\bDm[A-Z]|\bPIX[A-Z]|\bPMC[A-Z]|\bXTrace|\bXInput|\bXSetThreadProcessor|\bXPhysical|'
                 r'\bXMem[A-Z]|\bXMountUtilityDrive|\bXFlushUtilityDrive|\bXGetGameRegion|'
                 r'\bXGetLaunchData|\bXSetLaunchData|\bsk8pc::|\brhi::'),
]
NAME_RULES = [(lane, re.compile(rx)) for lane, rx in NAME_RULES]

UNDEF_RE = re.compile(r'(?:error|warning): undefined symbol: (.*)$')
DUP_RE = re.compile(r'(?:error|warning): duplicate symbol: (.*)$')


def run(cmd, cwd=None):
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace')


def game_running():
    r = run(['tasklist'])
    names = ('sk83_na_m.exe', 'sk83t.exe', 'sk83zt.exe', 'skate3.exe', 'sk8_na', 'xenia')
    return any(n.lower() in r.stdout.lower() for n in names)


def executable_targets(bdir):
    """CMake executable targets of the build tree (their link rules name them)."""
    names = set()
    for p in (os.path.join(bdir, 'build.ninja'), os.path.join(bdir, 'CMakeFiles', 'rules.ninja')):
        if os.path.exists(p):
            for m in re.finditer(r'^rule C(?:XX)?_EXECUTABLE_LINKER__(\S+?)_(?:Debug|Release|RelWithDebInfo|MinSizeRel)\b',
                                 open(p, encoding='utf-8', errors='replace').read(), re.M):
                names.add(m.group(1))
    return names


_TEXT = {}


def file_mentions(relf, word):
    """Whether source file relf names word (a class or namespace) at all."""
    if relf not in _TEXT:
        try:
            _TEXT[relf] = open(os.path.join(SRC, relf), encoding='latin-1').read()
        except OSError:
            _TEXT[relf] = ''
    return re.search(r'\b%s\b' % re.escape(word), _TEXT[relf]) is not None


def lib_of_object(obj):
    m = re.search(r'CMakeFiles[\\/]([^\\/]+)\.dir[\\/]', obj)
    return m.group(1) if m else None


def c_name(sym):
    """'_Foo@8' / '_Foo' (undecorated C / stdcall symbols) -> 'Foo'; None for C++ names."""
    if ' ' in sym or '::' in sym or not sym.startswith('_'):
        return None
    return sym[1:].split('@')[0]


def short_symbol(sym):
    """Strips calling conventions / return types so the index lookup sees 'A::B::f'."""
    c = c_name(sym)
    if c:
        return c
    s = sym
    s = re.sub(r'\b(?:public|private|protected): ', '', s)
    s = re.sub(r'\b(?:virtual|static) ', '', s)
    s = re.sub(r'\b__(?:cdecl|stdcall|thiscall|fastcall|vectorcall)\b', '', s)
    s = s.split('(')[0].strip()
    # drop the return type: the qualified name is the last whitespace-separated token that is
    # not inside template brackets
    depth = 0
    last = 0
    for i, c in enumerate(s):
        if c == '<':
            depth += 1
        elif c == '>':
            depth -= 1
        elif c == ' ' and depth == 0:
            last = i + 1
    s = s[last:]
    s = re.sub(r'<[^<>]*>', '', s)
    s = re.sub(r'<[^<>]*>', '', s)
    return s.lstrip('*&')


def build_definition_index():
    """name -> set(file): 'Class::method' and bare 'function' of every definition-looking line."""
    idx = collections.defaultdict(set)
    line_re = re.compile(r'^[A-Za-z_~][^;{}]*?\b((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*)\s*\([^;]*$')
    # variables / static members defined at file scope (sources only: headers declare)
    var_re = re.compile(r'^(?!extern\b|typedef\b|return\b|using\b|#)[A-Za-z_][\w:<>,\s\*&]*?[\s\*&]'
                        r'((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*(?:=|\[[^\]]*\]\s*[=;{]|;|\{)')
    for top in ('sk8', 'packages', 'build'):
        base = os.path.join(SRC, top)
        for dp, dn, fn in os.walk(base):
            rel = os.path.relpath(dp, SRC).replace('\\', '/')
            if rel.startswith('packages/xenonsdk') or '/_types' in rel or rel.startswith('_'):
                dn[:] = []
                continue
            for f in fn:
                if not f.lower().endswith(('.cpp', '.c', '.cc', '.h', '.hpp', '.inl')):
                    continue
                p = os.path.join(dp, f)
                relf = (rel + '/' + f)
                is_source = f.lower().endswith(('.cpp', '.c', '.cc'))
                try:
                    text = open(p, encoding='latin-1').read()
                except OSError:
                    continue
                for line in text.split('\n'):
                    m = line_re.match(line)
                    if not m and is_source:
                        m = var_re.match(line)
                    if not m:
                        continue
                    name = m.group(1)
                    if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof', 'defined'):
                        continue
                    parts = name.split('::')
                    idx['::'.join(parts[-2:])].add(relf)
                    idx[parts[-1]].add(relf)
    return idx


def load_tu_map():
    """source file -> (class, library, included_by, excluded_rule)."""
    m = {}
    p = os.path.join(REPO, 'cmake', 'sources', 'tu_map.tsv')
    for line in open(p, encoding='utf-8'):
        cols = line.rstrip('\n').split('\t')
        if len(cols) >= 3 and cols[0] != 'file':
            m[cols[0]] = cols[1:]
    return m


def load_tu_status():
    st = {}
    p = os.path.join(REPO, 'docs', 'build_status.tsv')
    if os.path.exists(p):
        for line in open(p, encoding='utf-8'):
            cols = line.rstrip('\n').split('\t')
            if len(cols) >= 3 and cols[0] != 'library':
                st[cols[1]] = cols[2]
    return st


def owning_tu(f, tu_map):
    """The translation unit that compiles file f (headers: unknown)."""
    seen = set()
    while f in tu_map and f not in seen:
        seen.add(f)
        cls, lib, inc = tu_map[f][0], tu_map[f][1], tu_map[f][2] if len(tu_map[f]) > 2 else ''
        if cls == 'member' and inc:
            f = inc.split(',')[0]
            continue
        return f, cls, lib
    return f, None, None


def main():
    args = sys.argv[1:]
    preset = next((a for a in args if not a.startswith('-') and not a.isdigit()), 'win32-relwithdebinfo')
    jobs = None
    if '-j' in args:
        jobs = args[args.index('-j') + 1]
    top = int(args[args.index('--top') + 1]) if '--top' in args else 40
    bdir = os.path.join(REPO, 'out', 'build', preset)
    if not os.path.exists(os.path.join(bdir, 'build.ninja')):
        print('not configured:', bdir)
        return 2

    if '--build' in args:
        if jobs is None:
            jobs = str(max(1, (os.cpu_count() or 2) // 2)) if game_running() else str(os.cpu_count() or 2)
        r = run(['ninja', '-j', jobs, '-k', '0', 'sk8_platform', 'sk8rhi',
                 'CMakeFiles/sk8pc.dir/port/sk8pc/sk8pc_exe.cpp.obj'], cwd=bdir)
        if r.returncode != 0:
            print(r.stdout[-3000:])

    cc = json.load(open(os.path.join(bdir, 'compile_commands.json'), encoding='utf-8'))
    objs_by_lib = collections.defaultdict(list)
    missing_by_lib = collections.Counter()
    total_by_lib = collections.Counter()
    for e in cc:
        cmd = shlex.split(e['command'], posix=False)
        out = None
        for i, c in enumerate(cmd):
            if c == '-o' and i + 1 < len(cmd):
                out = cmd[i + 1].strip('"')
            elif c.startswith('-o') and len(c) > 2 and c != '-o':
                out = c[2:].strip('"')
        if not out:
            continue
        objp = os.path.normpath(os.path.join(e['directory'], out))
        lib = lib_of_object(objp)
        if not lib:
            continue
        total_by_lib[lib] += 1
        if os.path.exists(objp):
            objs_by_lib[lib].append(objp)
        else:
            missing_by_lib[lib] += 1

    exe_objs = objs_by_lib.pop('sk8pc', [])
    # the objects of the other executables (tests, tools) have their own main() and stubs: they
    # are not part of sk8pc
    for exe in executable_targets(bdir):
        if exe != 'sk8pc':
            objs_by_lib.pop(exe, None)
    if not exe_objs:
        print('the executable object is not built: run with --build')
        return 2

    work = os.path.join(bdir, 'link_status')
    os.makedirs(work, exist_ok=True)
    archives = []
    all_objects = '--reachable' not in args
    for lib, objs in sorted(objs_by_lib.items()):
        if lib == 'sk8rhi':
            continue
        if all_objects:
            continue
        a = os.path.join(work, lib + '.lib')
        rsp = os.path.join(work, lib + '.rsp')
        with open(rsp, 'w', encoding='utf-8') as f:
            for o in objs:
                f.write('"%s"\n' % o.replace('\\', '/'))
        if os.path.exists(a):
            os.remove(a)
        r = run([LLVM_LIB, '/nologo', '/out:' + a, '@' + rsp])
        if r.returncode != 0:
            print('llvm-lib failed for', lib, r.stdout[-500:], r.stderr[-500:])
            continue
        archives.append(a)
    rhi = os.path.join(bdir, 'sk8rhi', 'sk8rhi.lib')

    rsp = os.path.join(work, 'link.rsp')
    with open(rsp, 'w', encoding='utf-8') as f:
        for o in exe_objs:
            f.write('"%s"\n' % o.replace('\\', '/'))
        if all_objects:
            for lib, objs in objs_by_lib.items():
                if lib != 'sk8rhi':
                    for o in objs:
                        f.write('"%s"\n' % o.replace('\\', '/'))
        for a in archives:
            f.write('"%s"\n' % a.replace('\\', '/'))
        if os.path.exists(rhi):
            f.write('"%s"\n' % rhi.replace('\\', '/'))
        for l in SYSTEM_LIBS:
            f.write('-l%s\n' % l)
    exe = os.path.join(work, 'sk8pc_link_status.exe')
    cmd = [CLANG, '--target=i686-pc-windows-msvc', '-nostartfiles', '-nostdlib', '-fuse-ld=lld',
           '-Xlinker', '/subsystem:windows', '-Xlinker', '/errorlimit:0', '-Xlinker', '/debug:none',
           '-Xlinker', '/ignore:4217', '-Xlinker', '/ignore:4049',
           # duplicates are reported as warnings, so the undefined symbols are reported too
           '-Xlinker', '/force:multiple',
           '-o', exe, '@' + rsp]
    r = run(cmd, cwd=bdir)
    text = r.stdout + r.stderr
    open(os.path.join(work, 'link.log'), 'w', encoding='utf-8').write(text)
    linked_ok = r.returncode == 0 and os.path.exists(exe)
    # Keep the build directory lean: only the linker log stays.
    for f in os.listdir(work):
        if f != 'link.log':
            try:
                os.remove(os.path.join(work, f))
            except OSError:
                pass

    undefined = collections.OrderedDict()   # symbol -> set(referencing libs)
    duplicates = []
    current = None
    for line in text.splitlines():
        m = UNDEF_RE.search(line)
        if m:
            current = m.group(1).strip()
            undefined.setdefault(current, set())
            continue
        m = DUP_RE.search(line)
        if m:
            duplicates.append(m.group(1).strip())
            current = None
            continue
        if line.startswith('>>>') and current is not None:
            # '>>> referenced by <source>:<line>' then '>>>               <object>:(<function>)',
            # or '>>> referenced by <object>' without debug information
            mm = re.search(r'([A-Za-z0-9_]+)\.lib\(', line)
            lib = mm.group(1) if mm else lib_of_object(line)
            if lib:
                undefined[current].add(lib)
            continue
        current = None

    linked = linked_ok
    print('link:', 'OK' if linked else 'failed', '- undefined symbols: %d, duplicates: %d' % (len(undefined), len(duplicates)))

    tu_map = load_tu_map()
    tu_status = load_tu_status()
    index = build_definition_index() if undefined else {}

    rows = []
    for sym, refs in undefined.items():
        owner = None
        why = 'name'
        short = short_symbol(sym)
        for lane, rx in NAME_RULES:
            if rx.search(sym) or rx.search(short):
                owner = lane
                break
        parts = short.split('::')
        cands = index.get('::'.join(parts[-2:]), set()) if len(parts) >= 2 else set()
        if not cands and not re.search(r'\boperator\b', sym):
            # defined inside 'namespace x { ... }' or a class body: the bare name, in a file that
            # names the qualifier (a bare 'Start' otherwise matches any Start of any class)
            cands = index.get(parts[-1], set())
            if len(parts) >= 2:
                cands = {f for f in cands if file_mentions(f, parts[-2])}
        src_files = sorted(f for f in cands if f.lower().endswith(('.cpp', '.c', '.cc')))
        def_lib = ''
        def_file = ''
        state = ''
        for f in src_files:
            tu, cls, lib = owning_tu(f, tu_map)
            if lib:
                def_lib, def_file = lib, f
                if f in tu_map and len(tu_map[f]) > 3 and tu_map[f][3]:
                    state = 'excluded (%s)' % tu_map[f][3]
                elif cls == 'xenon-member':
                    state = 'Xbox-only member'
                else:
                    state = tu_status.get(tu, 'not in dashboard')
                    if state == 'fail':
                        state = 'TU fails to compile'
                break
        if not def_file and src_files:
            def_file = src_files[0]
            state = 'not a translation unit'
        if owner is None:
            if def_lib:
                owner = LIB_LANE.get(def_lib, 'game' if def_lib.startswith('sk8_') else 'packages')
                why = 'defined in ' + def_lib
            else:
                lanes = collections.Counter(LIB_LANE.get(l, 'game' if l.startswith('sk8_') else 'packages') for l in refs)
                owner = (lanes.most_common(1)[0][0] if lanes else 'unknown')
                why = 'no definition in the tree; lane of the referencing library'
                state = 'no definition in the tree'
        rows.append((owner, sym, def_lib, def_file, state, ','.join(sorted(refs)), why))

    by_owner = collections.defaultdict(list)
    for row in rows:
        by_owner[row[0]].append(row)
    by_state = collections.Counter(r[4] or 'no source definition' for r in rows)

    with open(os.path.join(REPO, 'docs', 'link_status.tsv'), 'w', encoding='utf-8') as f:
        f.write('owner\tsymbol\tdefining_library\tdefining_file\tdefining_tu_state\treferenced_by\treason\n')
        for row in sorted(rows):
            f.write('\t'.join(row) + '\n')

    md = []
    md.append('# sk8pc link status\n')
    md.append('Generated by `python tools/link_status.py` on %s (%s%s). Objects that compiled, archived per '
              'library, linked into `sk8pc.exe` from `main()`; see the script\'s docstring for the method.\n'
              % (datetime.date.today().isoformat(), preset, ', every object' if all_objects else ''))
    md.append('**%s: %d undefined symbols, %d duplicate symbols.**\n'
              % ('Linked' if linked else 'Does not link', len(undefined), len(duplicates)))
    md.append('## Undefined symbols by owner lane\n')
    md.append('| owner | symbols |')
    md.append('|---|---|')
    for owner, lst in sorted(by_owner.items(), key=lambda kv: -len(kv[1])):
        md.append('| %s | %d |' % (owner, len(lst)))
    md.append('')
    md.append('## Why the definition is missing\n')
    md.append('| state of the defining translation unit | symbols |')
    md.append('|---|---|')
    for st, n in by_state.most_common():
        md.append('| %s | %d |' % (st, n))
    md.append('')
    md.append('## Libraries: objects compiled / translation units\n')
    md.append('| library | lane | compiled | TUs |')
    md.append('|---|---|---|---|')
    for lib in sorted(total_by_lib):
        if lib in ('sk8pc',):
            continue
        n = total_by_lib[lib]
        md.append('| %s | %s | %d | %d |' % (lib, LIB_LANE.get(lib, 'game' if lib.startswith('sk8_') else 'packages'),
                                             n - missing_by_lib[lib], n))
    md.append('')
    for owner, lst in sorted(by_owner.items(), key=lambda kv: -len(kv[1])):
        md.append('## %s (%d)\n' % (owner, len(lst)))
        by_lib = collections.Counter(r[2] or '-' for r in lst)
        md.append('Defining library: ' + ', '.join('%s %d' % kv for kv in by_lib.most_common()) + '\n')
        md.append('| symbol | defined in | TU state | referenced by |')
        md.append('|---|---|---|---|')
        for row in sorted(lst, key=lambda r: (r[2], r[1]))[:top]:
            sym = row[1].replace('|', '\\|')
            if len(sym) > 140:
                sym = sym[:137] + '...'
            md.append('| `%s` | %s | %s | %s |' % (sym, row[3] or '-', row[4] or '-', row[5]))
        if len(lst) > top:
            md.append('| ... %d more (docs/link_status.tsv) | | | |' % (len(lst) - top))
        md.append('')
    if duplicates:
        md.append('## Duplicate symbols (%d)\n' % len(duplicates))
        for d in duplicates[:top]:
            md.append('- `%s`' % d.replace('|', '\\|')[:200])
        md.append('')
    open(os.path.join(REPO, 'docs', 'link_status.md'), 'w', encoding='utf-8').write('\n'.join(md) + '\n')

    for owner, lst in sorted(by_owner.items(), key=lambda kv: -len(kv[1])):
        print('  %-12s %d' % (owner, len(lst)))
    print('report: docs/link_status.md, docs/link_status.tsv; linker log: %s' % os.path.join(work, 'link.log'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
