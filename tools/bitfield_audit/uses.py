"""For each bit-field record: lines that mention the record's name together with a raw-storage pattern,
plus the record's own body lines that are not bit-fields (union siblings, operators, constructors)."""
import json, os, re, sys, collections

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
d = json.load(open(sys.argv[1]))
recs = collections.OrderedDict()
for o in d:
    recs.setdefault((o['file'], o['record'], o['rline']), []).append(o)

files = []
for base in ('source', 'port'):
    for dp, dn, fn in os.walk(os.path.join(ROOT, base)):
        low = dp.lower().replace('\\', '/')
        if 'xenonsdk' in low or '/out/' in low or 'converter/build' in low:
            continue
        for f in fn:
            if f.lower().endswith(('.h', '.hpp', '.inl', '.cpp', '.c', '.cc')):
                files.append(os.path.join(dp, f))
texts = {}
for p in files:
    texts[p] = open(p, encoding='latin-1').read().split('\n')

RAW = re.compile(r'memcpy|memcmp|memset|reinterpret_cast|\(\s*(?:const\s+)?(?:unsigned|uint\d*|u?int\d+_t|int|char|u8|u16|u32|uint)\b[^)]*\*\s*\)|\*\s*\(\s*(?:unsigned|uint|u?int\d+_t|int|u32)[^)]*\*\s*\)|operator\s+(?:unsigned|int|uint)|[Hh]ash|Serial|Write|Read|Send|Recv|Pack|Swap|Endian|<<|>>|0x[0-9A-Fa-f]{4,}')
names = set()
for (f, r, l), v in recs.items():
    last = r.split('::')[-1] if r else ''
    if last and not last.startswith('<anon'):
        names.add(last)
fieldnames = collections.defaultdict(set)
for (f, r, l), v in recs.items():
    for x in v:
        fieldnames[x['name']].add(r)

res = collections.defaultdict(list)
pat = re.compile(r'\b(' + '|'.join(sorted(names, key=len, reverse=True)) + r')\b')
for p, lines in texts.items():
    rel = os.path.relpath(p, ROOT).replace('\\', '/')
    for i, line in enumerate(lines, 1):
        for m in pat.finditer(line):
            if RAW.search(line):
                res[m.group(1)].append('%s:%d: %s' % (rel, i, line.strip()[:200]))
with open(sys.argv[2], 'w') as fo:
    for n in sorted(res):
        fo.write('=== %s (%d)\n' % (n, len(res[n])))
        for l in res[n][:60]:
            fo.write(l + '\n')
print(len(res), 'records with suspicious mentions')
