#!/usr/bin/env python3
"""port_copy.py - the OffBoard mod's port copies of the Skate 3 decomp (MOD_DESIGN.md 1.7, checklist step 2).

Copies the decomp sources the mod needs from skate3-offboard-decomp/src into mods/offboard/src/port/ and applies
the mechanical rewrites, then the hand fixes kept as patches in mods/offboard/port_fixes/. Re-run it whenever the
decomp changes: the generated tree is never edited by hand (edit it, then `--save-fixes` turns the edits into the
fixes patch).

Rewrites (all mechanical):
  * layout: decomp `packages/<a>/<b>/<pkg>/dev/include[/common]/X` -> port/inc/X; sources -> port/src/<pkg>/...
    Headers of classes Skate 1 already has (same relative path in Skate1PC source/sk8/code) are NOT copied: the
    port compiles against Skate 1's header, and the members Skate 1 lacks come from the mod's proxies (glue/).
  * includes: `support/sk3_x.h` -> `sk3_x.h`; `packages/.../include/[common/]X` -> `X`; every port file starts
    with `#include "glue/port_prelude.h"` (proxies, mod constants, the Skate 1 headers the decomp shares).
  * namespaces: `namespace Sk8 { ... }` -> `namespace Sk8 { namespace OB { ... } }`; each namespace N opened
    directly inside gets `using namespace ::Sk8::N;`. Ported classes live in Sk8::OB::*, where the mod's
    proxies (ProcessedPhysIn, Skeleton, PhysOut ...) shadow Skate 1's names, and every other Skate 1 name is
    still found through the using-directives.
  * sk83 state numbers: the decomp spells them PHYSICS_STATE_BIPED_* / PHYSICS_CATEGORY_OFFBOARD; those names are
    the mod constants 800..803 / 800 (glue/port_prelude.h), so the source text needs no change.

Usage: python port_copy.py [--decomp DIR] [--no-fixes] [--save-fixes] [--list]
"""
import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MOD = os.path.dirname(HERE)
SK8SRC = os.path.normpath(os.path.join(MOD, '..', '..', 'source', 'sk8', 'code'))
DEFAULT_DECOMP = os.environ.get('OFFBOARD_DECOMP', 'skate3-offboard-decomp')
OUT = os.path.join(MOD, 'src', 'port')
FIXES = os.path.join(MOD, 'port_fixes')

# Decomp sources the phase-1 mod ports (paths below src/). Phase 2 (pushing), scoring and the guest-only files
# are left out (DECISIONS 2026-11-22: no off-board scoring, pushing deferred).
SOURCES = [
    # physics states + systems
    'packages/skate/gameplay/physstates/dev/source/common/biped_ground.cpp',
    'packages/skate/gameplay/physstates/dev/source/common/biped_air.cpp',
    'packages/skate/gameplay/physstates/dev/source/common/landingondeck.cpp',
    'packages/skate/gameplay/physstates/dev/source/common/state_toolkit.cpp',
    'packages/skate/gameplay/phystypes/dev/source/common/grabbableobjects.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/biped_spu.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/landingondeckmanager.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/offboardfeetik.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/offboardgroundanalyzer.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/offboardgroundanalyzer_b2.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/offboardtrajectoryselector.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/offboardtrajectoryselector_b2.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/skateboardcontroller.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/skeletoncontroller.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/playergrabspline.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/statechanger.cpp',
    'packages/skate/gameplay/physsystems/dev/source/common/physicswipeout.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/physicsskeleton.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/physicsskeleton_b2.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/physicsskeleton_animattributes_b2.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/physicsskeletonbody.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/skeletonik.cpp',
    'packages/skate/gameplay/physskeleton/dev/source/common/skateboardwobble.cpp',
    'packages/skate/gameplay/physskateboard/dev/source/common/mutators.cpp',
    'packages/skate/gameplay/physskateboard/dev/source/common/physicsskateboard.cpp',
    'packages/skate/gameplay/physskater/dev/source/physicalplayer.cpp',
    'packages/skate/gameplay/physutility/dev/source/common/physicspidcontroller.cpp',
    'packages/skate/gameplay/physutility/dev/source/common/physicsutility.cpp',
    'packages/skate/gameplay/physutility/dev/source/common/splineutils.cpp',
    'packages/skate/gameplay/physstates/dev/source/common/iphysicsstate.cpp',
    'packages/engine/core/sk8math/1.00.00/source/math.cpp',
    # animation
    'packages/skate/gameplay/andale/dev/source/animatable.cpp',
    'packages/skate/gameplay/andale/dev/source/treenodes/clip.cpp',
    'packages/skate/gameplay/andale/dev/source/treenodes/selectionspace.cpp',
    # graph classes
    'packages/skate/gameplay/skater/dev/source/state/ActionGraphConditions.cpp',
    'packages/skate/gameplay/skater/dev/source/state/commonconditions_isgrabbingobject.cpp',
    'packages/skate/gameplay/skater/dev/source/state/motiongraphbehaviours_e2.cpp',
    'packages/skate/gameplay/skater/dev/source/state/motiongraphbehaviours_offboard.cpp',
    'packages/skate/gameplay/skater/dev/source/state/motiongraphconditions_board.cpp',
    'packages/skate/gameplay/skater/dev/source/state/motiongraphconditions_e2.cpp',
    'packages/skate/gameplay/skater/dev/source/state/motiongraphconditions_offboard.cpp',
    'packages/skate/gameplay/sk8gamecamera/dev/source/cameragraph_offboard.cpp',
    # input
    'game/source/entity/actiongraphinputlistener.cpp',
    'game/source/entity/actor.cpp',
    'game/source/ui/playerui.cpp',
    # audio
    'game/source/audio/SFXObj/SFXObj_OffBoard.cpp',
    'game/source/audio/footstepcommon.cpp',
    'game/source/audio/audiosystem.cpp',
    'game/source/audio/audiosystem_b2.cpp',
    'game/source/audio/splicevoice.cpp',
    'packages/skate/gameplay/physout/dev/source/common/conditioners/audioconditioner.cpp',
]

# NEW headers that must not be copied: they redeclare Skate 1 types (the prelude / Skate 1 headers provide them)
# or belong to left-out parts. Relative include paths.
SKIP_HEADERS = {
    'physics/phystypes_states.h',          # sk83 ePhysicsState numbering: Skate 1's physdata.h + mod constants
    'physics/physdata_types.h',            # GrindPrimitive / SurfaceQueryResult: Skate 1's (glue adds the rest)
    'physics/animoutphysin.h',             # sk83 AnimOutPhysIn layout: Skate 1's + glue AnimSideChannel
    # the decomp's partial attribute classes of classes Skate 1 already has (keys added via offboard_ext_*)
    'generated/attribsys/classes/anim_motion.h',
    'generated/attribsys/classes/anim_motion_jumping.h',
    'generated/attribsys/classes/physics.h',
    'generated/attribsys/classes/physics_airstates.h',
    'generated/attribsys/classes/physics_jump.h',
    'generated/attribsys/classes/physics_skeleton.h',
    'generated/attribsys/classes/physics_wipeout.h',
    'generated/attribsys/classes/scoring2_states.h',
    'generated/attribsys/classes/physics_deck_wobble.h',
    # new classes the data lane regenerated from the vault (mods/offboard/generated/attribsys/classes)
    'generated/attribsys/classes/livingworld_dynamicobject_characteristics.h',
}

# NEW attribute classes the data lane regenerated from offboard.vlt (mods/offboard/generated/attribsys/classes):
# not copied, the include line is kept so it finds the generated header.
PASS_HEADERS = {
    'generated/attribsys/classes/physics_biped.h',
    'generated/attribsys/classes/physics_landingondeck.h',
    'generated/attribsys/classes/physics_skatecontroller.h',
    'generated/attribsys/classes/physics_state_offboard.h',
    'generated/attribsys/classes/physics_state_offboard_air.h',
    'generated/attribsys/classes/physics_state_offboard_pushing.h',
}

PKG_INC = re.compile(r'^(?:src/)?packages/[^/]+/[^/]+/[^/]+/dev/include/(?:common/)?(.*)$')
PKG_INC2 = re.compile(r'^(?:src/)?packages/[^/]+/[^/]+/[^/]+/dev/(generated/.*)$')
GAME_INC = re.compile(r'^(?:src/)?game/source/(.*)$')


def rel_of_header(path):
    """Decomp header path (below src/) -> the include path code uses."""
    p = path.replace('\\', '/')
    for rx in (PKG_INC, PKG_INC2, GAME_INC):
        m = rx.match(p)
        if m:
            return m.group(1)
    return None


def skate1_has(rel):
    if os.path.isfile(os.path.join(SK8SRC, rel)):
        return True
    # case-insensitive match (ui/playerui.h vs ui/PlayerUI.h)
    d, f = os.path.split(os.path.join(SK8SRC, rel))
    return os.path.isdir(d) and f.lower() in (x.lower() for x in os.listdir(d))


# Decomp include paths whose Skate 1 counterpart lives elsewhere.
INCLUDE_MAP = {
    'EAJobs/jobinstancehandle.h': 'job_manager/job_instance_handle.h',
}


def rewrite_include(line):
    m = re.match(r'(\s*#\s*include\s*)"([^"]+)"(.*)$', line)
    if not m:
        return line
    pre, inc, post = m.groups()
    inc2 = inc
    if inc.startswith('support/'):
        inc2 = inc[len('support/'):]
    else:
        r = rel_of_header(inc)
        if r:
            inc2 = r
    inc2 = INCLUDE_MAP.get(inc2, inc2)
    if inc2 in SKIP_HEADERS:
        return '%s"glue/skipped_header.h"%s  // port_copy: was %s' % (pre, post, inc)
    return '%s"%s"%s' % (pre, inc2, post)


def strip_code(text):
    """Text with comments and string/char literals blanked (same length), for brace tracking."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(''.join('\n' if ch == '\n' else ' ' for ch in text[i:j])); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            j += 1
            out.append(' ' * (j - i)); i = j
        else:
            out.append(c); i += 1
    return ''.join(out)


def wrap_namespaces(text):
    """namespace Sk8 { X } -> namespace Sk8 { namespace OB { X } }, with using-directives for each direct child."""
    code = strip_code(text)
    inserts = []  # (pos, string)
    stack = []    # entries: (kind, name)
    i = 0
    rx_ns = re.compile(r'namespace\s+([A-Za-z_]\w*)\s*\{')
    while i < len(code):
        m = rx_ns.match(code, i) if code[i] == 'n' and (i == 0 or not (code[i - 1].isalnum() or code[i - 1] == '_')) else None
        if m:
            name = m.group(1)
            end = m.end()
            if name == 'Sk8' and not any(k == 'Sk8' for k, _ in stack):
                inserts.append((end, ' namespace OB {'))
                stack.append(('Sk8', name))
            elif stack and stack[-1][0] == 'Sk8':
                inserts.append((end, ' using namespace ::Sk8::%s;' % name))
                stack.append(('ns', name))
            else:
                stack.append(('ns', name))
            i = end
            continue
        c = code[i]
        if c == '{':
            stack.append(('brace', None))
        elif c == '}':
            if stack:
                k, _ = stack.pop()
                if k == 'Sk8':
                    inserts.append((i, '} '))
        i += 1
    for pos, s in sorted(inserts, reverse=True):
        text = text[:pos] + s + text[pos:]
    return text


def rename_guard(text):
    """#ifndef X_H / #define X_H -> OBSHARED_X_H: the decomp copy of a Skate 1 header must not share its guard."""
    m = re.search(r'^#ifndef\s+(\w+)\s*\n#define\s+\1\b', text, re.M)
    if m:
        g = m.group(1)
        text = re.sub(r'\b%s\b' % g, 'OBSHARED_' + g, text)
    return text


RX_QUAL = re.compile(r'(?<![:\w])Sk8::(?!OB::)')
SK8_NAMESPACES = set()


def qualify(text):
    """Sk8::X -> Sk8::OB::X outside comments / strings (the port lives in Sk8::OB; every Sk8::N is mirrored)."""
    code = strip_code(text)
    out = []
    last = 0
    for m in RX_QUAL.finditer(code):
        out.append(text[last:m.start()])
        out.append('Sk8::OB::')
        last = m.end()
    out.append(text[last:])
    return ''.join(out)


# The mod's states derive from the glue PhysicsState (glue/ob_physicsstate.h), whose Update() runs sk83's
# PreUpdate and then the state's update: the decomp states' Update() becomes UpdateState().
RX_STATE_UPDATE_DECL = re.compile(r'(SK3_VIRTUAL\(2\)\s+void\s+)Update\(\)')
RX_STATE_UPDATE_DEF = re.compile(r'(void\s+PhysState_\w+::)Update\(\)')


def rename_state_update(text):
    if 'PhysState_' not in text:
        return text
    text = RX_STATE_UPDATE_DECL.sub(r'\1UpdateState()', text)
    return RX_STATE_UPDATE_DEF.sub(r'\1UpdateState()', text)


# Skate 1's IPhysical::GetPhysOut() returns Skate 1's PhysOut; the decomp reads the sk83 blocks through it, so the
# port reads the player's sk83 view instead (glue/player.cpp ViewOf: an all-zero view for unknown players).
RX_GETPHYSOUT = re.compile(r'(?<![\w:])((?:[A-Za-z_]\w*(?:\(\))?(?:->|\.))*[A-Za-z_]\w*(?:\(\))?)->GetPhysOut\(\)')


def view_physout(text):
    code = strip_code(text)
    out, last = [], 0
    for m in RX_GETPHYSOUT.finditer(code):
        out.append(text[last:m.start()])
        out.append('::Sk8::OB::Physics::ViewOf(%s->GetPhysOut())' % text[m.start(1):m.end(1)])
        last = m.end()
    out.append(text[last:])
    return ''.join(out)


def transform(text, is_header, shared=False):
    if shared:
        text = rename_guard(text)
    text = rename_state_update(text)
    text = view_physout(text)
    for m in re.finditer(r'\bSk8::(\w+)::', strip_code(text)):
        SK8_NAMESPACES.add(m.group(1))
    text = qualify(text)
    lines = text.split('\n')
    lines = [rewrite_include(l) for l in lines]
    text = '\n'.join(lines)
    text = wrap_namespaces(text)
    head = '// GENERATED by mods/offboard/tools/port_copy.py from the skate3-offboard-decomp source; do not edit:\n' \
           '// change the decomp, or record a fix with port_copy.py --save-fixes (mods/offboard/port_fixes/).\n'
    if is_header:
        return head + text
    return head + '#include "glue/port_prelude.h"\n' + text


def collect(decomp):
    src = os.path.join(decomp, 'src')
    files = []
    for s in SOURCES:
        files.append((s, os.path.join('src', re.sub(r'^packages/[^/]+/[^/]+/([^/]+)/dev/source/(?:common/)?', r'\1/', s)
                                       .replace('game/source/', 'game/'))))
    for root, _, names in os.walk(src):
        for n in names:
            if not n.endswith('.h'):
                continue
            full = os.path.join(root, n)
            relsrc = os.path.relpath(full, src).replace('\\', '/')
            if relsrc.startswith('support/') or relsrc.startswith('hooks/') or relsrc.startswith('externals/'):
                continue
            rel = rel_of_header(relsrc)
            if not rel or rel in SKIP_HEADERS or rel in PASS_HEADERS:
                continue
            if skate1_has(rel):
                # The decomp's (sk83-shaped) view of a class Skate 1 has: copied to inc/obshared/ under its own
                # include guard; glue/port_prelude.h includes the ones the mod binds (value blocks / proxies).
                files.append((relsrc, os.path.join('inc', 'obshared', rel)))
                continue
            files.append((relsrc, os.path.join('inc', rel)))
    return files


def write_namespaces(dest):
    """inc/ob_namespaces.h: Sk8::OB::N for every Sk8::N the decomp names (opened namespaces included)."""
    for root, _, names in os.walk(dest):
        for n in names:
            t = open(os.path.join(root, n), encoding='utf-8').read()
            for m in re.finditer(r'namespace OB \{(.*)', t):
                pass
            for m in re.finditer(r'using namespace ::Sk8::(\w+);', t):
                SK8_NAMESPACES.add(m.group(1))
    SK8_NAMESPACES.discard('OB')
    lines = ['// GENERATED by tools/port_copy.py: every Sk8::N the decomp names, mirrored in Sk8::OB::N.', '#pragma once',
             'namespace Sk8 {']
    for n in sorted(SK8_NAMESPACES):
        lines.append('namespace %s {}' % n)
    lines.append('namespace OB {')
    lines.append('using namespace ::Sk8;   // Sk8::OB::X finds Sk8::X when the port has no X of its own')
    for n in sorted(SK8_NAMESPACES):
        lines.append('namespace %s { using namespace ::Sk8::%s; }' % (n, n))
    lines.append('} // namespace OB')
    lines.append('} // namespace Sk8')
    os.makedirs(os.path.join(dest, 'inc'), exist_ok=True)
    with open(os.path.join(dest, 'inc', 'ob_namespaces.h'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


def generate(decomp, dest):
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    files = collect(decomp)
    for relsrc, out in files:
        with open(os.path.join(decomp, 'src', relsrc), 'r', encoding='utf-8', errors='replace') as f:
            text = f.read().replace('\r\n', '\n')
        text = transform(text, out.endswith('.h'), shared=out.replace('\\', '/').startswith('inc/obshared/'))
        p = os.path.join(dest, out)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
    write_namespaces(dest)
    for n in ('sk3_config.h', 'sk3_fpu.h', 'sk3_cvar.h', 'sk3_native.h', 'sk3_stategraph_base.h'):
        shutil.copy(os.path.join(decomp, 'src', 'support', n), os.path.join(MOD, 'src', 'support', n))
    return files


PATCH_EXE = r'C:\Program Files\Git\usr\bin\patch.exe'


def fix_name(rel):
    return rel.replace('/', '__') + '.patch'


def apply_fixes(dest, only=None):
    """Applies port_fixes/<file>.patch (one per hand-fixed file) to the fresh copies; fuzz absorbs decomp changes."""
    if not os.path.isdir(FIXES):
        return
    for n in sorted(os.listdir(FIXES)):
        if not n.endswith('.patch'):
            continue
        rel = n[:-len('.patch')].replace('__', '/')
        if only and rel not in only:
            continue
        exe = PATCH_EXE if os.path.exists(PATCH_EXE) else 'patch'
        r = subprocess.run([exe, '-p1', '-N', '--fuzz=3', '--no-backup-if-mismatch', '-r', '-', '-d', dest,
                            '-i', os.path.join(FIXES, n)], capture_output=True, text=True)
        if r.returncode != 0:
            print('FIXES FAILED %s:\n%s%s' % (rel, r.stdout, r.stderr))


def save_fixes(decomp, only=None):
    """Writes the hand edits of the port copies as port_fixes/<file>.patch (only: these relative paths)."""
    tmp = os.path.join(MOD, 'tools', '_pristine')
    generate(decomp, tmp)
    os.makedirs(FIXES, exist_ok=True)
    count = 0
    for root, _, names in os.walk(OUT):
        for n in sorted(names):
            p = os.path.join(root, n)
            rel = os.path.relpath(p, OUT).replace('\\', '/')
            if only and rel not in only:
                continue
            q = os.path.join(tmp, rel)
            a = open(q, encoding='utf-8').read().split('\n') if os.path.exists(q) else []
            b = open(p, encoding='utf-8').read().split('\n')
            fp = os.path.join(FIXES, fix_name(rel))
            if a == b:
                if os.path.exists(fp):
                    os.remove(fp)
                continue
            lines = [l + '\n' for l in difflib.unified_diff(a, b, 'a/' + rel, 'b/' + rel, lineterm='', n=3)]
            with open(fp, 'w', encoding='utf-8', newline='\n') as f:
                f.writelines(lines)
            count += 1
    shutil.rmtree(tmp)
    print('saved fixes for %d files' % count)


def regen_files(decomp, rels):
    """Regenerates only these port files (fresh copy + their fixes), leaving the rest of the tree alone."""
    tmp = os.path.join(MOD, 'tools', '_pristine')
    generate(decomp, tmp)
    for rel in rels:
        src = os.path.join(tmp, rel)
        dst = os.path.join(OUT, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy(src, dst)
    apply_fixes(OUT, set(rels))
    shutil.rmtree(tmp)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--decomp', default=os.environ.get('OFFBOARD_DECOMP', DEFAULT_DECOMP))
    ap.add_argument('--no-fixes', action='store_true')
    ap.add_argument('--save-fixes', action='store_true')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--files', nargs='*', help='with --save-fixes / --regen: only these port paths (src/..., inc/...)')
    ap.add_argument('--regen', action='store_true', help='regenerate only --files')
    a = ap.parse_args()
    if a.save_fixes:
        save_fixes(a.decomp, set(a.files) if a.files else None)
        return
    if a.regen:
        regen_files(a.decomp, a.files)
        return
    if a.list:
        for s, o in collect(a.decomp):
            print(o, '<-', s)
        return
    files = generate(a.decomp, OUT)
    print('%d files -> %s' % (len(files), OUT))
    if not a.no_fixes:
        apply_fixes(OUT)


if __name__ == '__main__':
    main()
