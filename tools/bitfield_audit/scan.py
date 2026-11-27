"""Bit-field inventory over source/ and port/ (minus _types, xenonsdk, HLSL shader sources)."""
import json, os, re, sys, collections, bisect

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

BF = re.compile(r'^\s*(?:mutable\s+|volatile\s+|const\s+)*((?:unsigned|signed|struct|enum)?\s*[A-Za-z_][\w:<>]*(?:\s+(?:int|char|short|long))*)\s+([A-Za-z_]\w*)\s*:\s*(\d+|[A-Za-z_]\w*)\s*(?:=[^;]*)?;')
EV = re.compile(r'\b(struct|class|union)\b(?:\s*__declspec\([^)]*\))?\s*([A-Za-z_]\w*)?[^;{}()=]*?\{|\{|\}')

def strip(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\\n])'", "' '", text)
    return text

out = []
for base in ('source', 'port'):
    for dp, dn, fn in os.walk(os.path.join(ROOT, base)):
        low = dp.lower().replace('\\', '/')
        if '/_types' in low or '/out/' in low or 'converter/build' in low or 'xenonsdk' in low or 'shaders/source' in low:
            continue
        for f in fn:
            if not f.lower().endswith(('.h', '.hpp', '.inl', '.cpp', '.c', '.cc')):
                continue
            p = os.path.join(dp, f)
            raw = open(p, encoding='latin-1').read()
            t = strip(raw)
            linestarts = [0] + [m.end() for m in re.finditer(r'\n', t)]
            lineof = lambda pos: bisect.bisect_right(linestarts, pos)
            events = list(EV.finditer(t))
            bfs = []
            for ln, line in enumerate(t.split('\n'), 1):
                m = BF.match(line)
                if not m or '?' in line:
                    continue
                if line.strip().startswith(('case', 'default', 'public', 'private', 'protected', 'return', 'goto')):
                    continue
                w = m.group(3)
                if not (w.isdigit() or re.search(r'BITS?$|WIDTH|_bits|Bits', w)):
                    continue
                bfs.append((linestarts[ln - 1] + m.start(2), ln, m))
            stack = []
            ei = 0
            for pos, ln, m in bfs:
                while ei < len(events) and events[ei].start() < pos:
                    mm = events[ei]
                    if mm.group(0) == '}':
                        if stack:
                            stack.pop()
                    elif mm.group(1):
                        stack.append((mm.group(1), mm.group(2), lineof(mm.start())))
                    else:
                        stack.append(('block', None, lineof(mm.start())))
                    ei += 1
                recs = [s for s in stack if s[0] in ('struct', 'class', 'union')]
                rec = recs[-1] if recs else None
                path = '::'.join((s[1] or '<anon %s@%d>' % (s[0], s[2])) for s in recs)
                out.append(dict(file=os.path.relpath(p, ROOT).replace('\\', '/'), line=ln, type=m.group(1).strip(), name=m.group(2), width=w,
                                record=path, rkind=rec[0] if rec else None, rline=rec[2] if rec else None,
                                in_union=any(s[0] == 'union' for s in recs)))
json.dump(out, open(sys.argv[1], 'w'), indent=0)
recs = collections.OrderedDict()
for o in out:
    recs.setdefault((o['file'], o['record'], o['rline']), []).append(o)
print(len(out), 'bit-fields in', len(recs), 'records')
with open(sys.argv[2], 'w') as fo:
    for k, v in recs.items():
        fo.write('%d %s:%s %s %s | %s\n' % (len(v), k[0], k[2], k[1], 'UNION' if v[0]['in_union'] else '', ' '.join(x['name'] + ':' + x['width'] for x in v)[:160]))
