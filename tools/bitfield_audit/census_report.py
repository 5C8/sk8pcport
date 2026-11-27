"""Joins the [bfw] log lines of an instrumented run (instrument_writes.py) with the site table:
per bit-field record, which threads wrote which fields.

  python census_report.py bf.json sites.tsv run1.log [run2.log ...]
"""
import collections, json, re, sys

bf = json.load(open(sys.argv[1]))
byname = collections.defaultdict(list)
for o in bf:
    byname[o['name']].append(o)
sites = {}
for l in open(sys.argv[2]):
    n, f, line, lv, name = l.rstrip('\n').split('\t')
    sites[int(n)] = (f, int(line), lv, name)

names = {}
hits = collections.defaultdict(set)   # site -> thread names
for log in sys.argv[3:]:
    tid_name = {}
    raw = []
    for l in open(log, encoding='latin-1'):
        m = re.search(r'\[bfwname\] (\d+) (\S*)', l)
        if m:
            tid_name[m.group(1)] = m.group(2)
        m = re.search(r'\[bfw\] (\d+) (\S+) (\d+)', l)
        if m:
            raw.append((int(m.group(1)), m.group(2), m.group(3)))
    for n, tag, tid in raw:
        t = tag if tag != '?' else tid_name.get(tid, 'tid' + tid)
        hits[n].add(t)

# field -> threads, keyed by the field's candidate records (a name can belong to several)
field_threads = collections.defaultdict(lambda: collections.defaultdict(set))
for n, ths in hits.items():
    f, line, lv, name = sites[n]
    for o in byname[name]:
        key = (o['file'], o['record'], o['rline'])
        for t in ths:
            field_threads[key][name].add((t, '%s:%d' % (f, line)))

for key, fl in sorted(field_threads.items()):
    threads = set(t for v in fl.values() for t, s in v)
    if len(threads) < 2:
        continue
    print('== %s %s:%s threads=%s' % (key[1], key[0], key[2], sorted(threads)))
    for name, v in sorted(fl.items()):
        print('   %-32s %s' % (name, '; '.join(sorted('%s@%s' % (t, s) for t, s in v))[:400]))
