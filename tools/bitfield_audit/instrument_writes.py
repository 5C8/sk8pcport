"""Instruments every statement that writes a bit-field (named in bf.json from scan.py) with
SK8_BFW2(site, object): per written object the writer thread is tracked; an object whose writer
alternates between threads (16 switches) is logged once with the two threads and their sites.

  python instrument_writes.py bf.json <tree> sites.tsv      # rewrites <tree> in place (use a worktree!)

Write statements recognised (one per line, the statement starting the line or after `{` / `;` / `)`):
  lvalue.field OP= expr;   lvalue->field OP= expr;   field OP= expr;   ++/-- x.field;   x.field++/--;
with OP= one of = |= &= ^= += -= <<= >>=. The statement becomes `SK8_BFW(n), <statement>`, a comma
expression, so it stays one statement under an unbraced if / for. Constructor initialiser lists and
whole-object writes (memset, copies) are not instrumented.
"""
import json, os, re, sys, collections

bf = json.load(open(sys.argv[1]))
tree = sys.argv[2]
out_tsv = sys.argv[3]

fields = collections.defaultdict(set)      # field name -> records
for o in bf:
    fields[o['name']].add((o['file'], o['record'] or '', o['rline']))
names = sorted((n for n in fields if len(n) > 1 and n not in ('int', 'pad', 'padding', 'unused', 'reserved', 'value', 'id', 'type', 'index', 'next', 'count')), key=len, reverse=True)
# generic names that also appear as plain variables everywhere are left out unless qualified
generic = {'value', 'id', 'type', 'index', 'next', 'count', 'node', 'op', 'on', 'by', 'ms', 'flip', 'when', 'note', 'offset',
           'done', 'repeat', 'notes', 'beats', 'bars', 'paused', 'volume', 'control', 'opcode', 'dest', 'operand', 'operand1',
           'operand2', 'x', 'y', 'sign', 'mSize', 'mSlot', 'local', 'ghosted', 'opacity', 'playerIndex', 'priority', 'voices'}
NAMES = '|'.join(re.escape(n) for n in names)
OPS = r'(?:<<=|>>=|\|=|&=|\^=|\+=|-=|=(?!=))'
LV = r'(?:[A-Za-z_]\w*(?:\[[^\]\n]*\])?(?:\.|->))*'
pat_assign = re.compile(r'(^|[{;)]\s*|\belse\s+)(\s*)((' + LV + r')(' + NAMES + r')\s*' + OPS + r'[^;]*;)')
pat_inc = re.compile(r'(^|[{;)]\s*|\belse\s+)(\s*)((?:\+\+|--)\s*(' + LV + r')(' + NAMES + r')\s*;|(' + LV + r')(' + NAMES + r')\s*(?:\+\+|--)\s*;)')

SKIP_DIRS = ('xenonsdk', '/out/', 'converter', 'tools', 'rhi_test', '/tests', 'shaders/Source')
sites = []
nfiles = 0
for base in ('source',):
    for dp, dn, fn in os.walk(os.path.join(tree, base)):
        low = dp.replace('\\', '/')
        if any(s in low for s in SKIP_DIRS):
            continue
        for f in fn:
            if not f.endswith(('.cpp', '.h', '.inl', '.c', '.hpp')):
                continue
            p = os.path.join(dp, f)
            raw = open(p, encoding='latin-1').read()
            if not re.search(NAMES, raw):
                continue
            lines = raw.split('\n')
            changed = False
            in_comment = False
            for i, line in enumerate(lines):
                s = line.strip()
                if in_comment:
                    if '*/' in s:
                        in_comment = False
                    continue
                if s.startswith('/*') and '*/' not in s:
                    in_comment = True
                    continue
                if s.startswith(('//', '#', '*')):
                    continue
                code = line.split('//')[0]
                for pat, kind in ((pat_assign, 'a'), (pat_inc, 'i')):
                    m = pat.search(code)
                    if not m:
                        continue
                    if kind == 'a':
                        lv, name = m.group(4), m.group(5)
                    else:
                        lv, name = (m.group(4), m.group(5)) if m.group(5) else (m.group(6), m.group(7))
                    if name in generic and not lv:
                        continue
                    # declarations (`unsigned int x = ...;`, `Type *p = ...`) are not writes
                    pre = code[:m.start(3)]
                    if re.search(r'[A-Za-z_>\*&]\s+$', pre) and not re.search(r'\b(else|return|do)\s+$', pre):
                        continue
                    n = len(sites)
                    rel = os.path.relpath(p, tree).replace('\\', '/')
                    sites.append((n, rel, i + 1, lv + name, name))
                    start = m.start(3)
                    if lv.endswith('.'):
                        obj = '&(%s)' % lv[:-1]
                    elif lv.endswith('->'):
                        obj = '(%s)' % lv[:-2]
                    else:
                        obj = 'this'
                    lines[i] = line[:start] + 'SK8_BFW2(%d, %s), ' % (n, obj) + line[start:]
                    changed = True
                    break
            if changed:
                nfiles += 1
                if not f.endswith('.c'):
                    pass
                open(p, 'w', encoding='latin-1', newline='').write('\n'.join(lines))
with open(out_tsv, 'w') as fo:
    for s in sites:
        fo.write('%d\t%s\t%d\t%s\t%s\n' % s)
print(len(sites), 'sites in', nfiles, 'files')
