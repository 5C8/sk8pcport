"""Audio census of the Skate 1 Xbox 360 data: every sample header (SNR) in every container, its codec,
channels, rate, play type, duration, and a check of its sample data (chunk walk; for EA-XMA the per-pair
block sizes must add up to every chunk).

usage: python -I audio_census.py <data root> <out.tsv>
"""
import sys, os, struct, collections, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eabig
from eaaudio import parse_snr, plausible_snr, walk_chunks, CODECS, PLAYTYPES


def iter_blobs(root):
    """(path label, name, bytes-getter, size) for loose files and BIG members (nested BIGs included)."""
    for p in eabig.walk(root):
        rel = os.path.relpath(p, root)
        if p.lower().endswith('.big'):
            yield from iter_big(rel, open(p, 'rb').read() if os.path.getsize(p) < (1 << 31) else None, p)
        else:
            yield rel, os.path.basename(p), (lambda p=p: open(p, 'rb').read()), os.path.getsize(p)


def iter_big(label, data, path=None):
    if data is None:
        return
    m = parse_big_bytes(data)
    if m is None:
        return
    for name, off, size in m:
        blob = data[off:off + size]
        if blob[:4] in (b'BIG4', b'BIGF'):
            yield from iter_big(label + ':' + name, blob)
        else:
            yield label, name, (lambda blob=blob: blob), size


def parse_big_bytes(d):
    if d[:4] not in (b'BIG4', b'BIGF'):
        return None
    count, hs = struct.unpack_from('>II', d, 8)
    out = []; p = 16
    for _ in range(count):
        off, size = struct.unpack_from('>II', d, p); p += 8
        e = d.index(b'\0', p); out.append((d[p:e].decode('latin-1'), off, size)); p = e + 1
    return out


rows = []


def add(container, name, kind, h, data_ok, xma_ok, data_samples, data_bytes, note='', tables=()):
    rows.append(dict(container=container, name=name, kind=kind, codec=CODECS.get(h['codec'], h['codec']),
                     ch=h['channels'], rate=h['rate'], play=PLAYTYPES.get(h['playtype'], h['playtype']),
                     loop=h['loop'], samples=h['numsamples'], seconds=h['numsamples'] / h['rate'],
                     data_samples=data_samples, data_bytes=data_bytes, data_ok=data_ok, xma_ok=xma_ok,
                     table='/'.join(str(t) for t in sorted(tables)), note=note))


def ram_data(b, h, pos):
    n, s, nb, ok, xok, tb = walk_chunks(b, pos, h['codec'], h['channels'], target=h['numsamples'])
    return ok and s >= h['numsamples'], xok if h['codec'] == 3 else '', s, nb, tb


def scan_heuristic(container, name, b, kind):
    """Finds RAM sample headers anywhere: a plausible SNR followed by a chunk stream whose sample count
    matches the header."""
    found = 0; i = 0; L = len(b) - 16
    while i < L:
        c0 = b[i]
        if c0 <= 0x05:
            h = parse_snr(b, i)
            if plausible_snr(h) and h['playtype'] == 0:
                ok, xok, s, nb, tb = ram_data(b, h, i + h['hdrsize'])
                if ok and s == h['numsamples']:
                    add(container, name + '@%x' % i, kind, h, ok, xok, s, nb, tables=tb)
                    found += 1; i += h['hdrsize'] + nb; continue
        i += 1
    return found


def main(root, out):
    blobs = collections.OrderedDict()
    for label, name, get, size in iter_blobs(root):
        blobs[(label, name)] = (get, size)
    by_name = {}
    for (label, name), v in blobs.items():
        by_name.setdefault(name.lower(), []).append((label, v))

    for (label, name), (get, size) in blobs.items():
        ext = name.rsplit('.', 1)[-1].lower()
        if ext == 'snr':
            b = get(); h = parse_snr(b)
            sns = name[:-4] + '.sns'
            cand = by_name.get(sns.lower(), [])
            # the same language folder as the header
            lang = label.split(os.sep)[0] + os.sep if os.sep in label else ''
            cand = [c for c in cand if c[0].startswith(lang)] if lang else [c for c in cand if os.sep not in c[0]]
            cand = [c for c in cand if lang in c[0]] or cand
            if cand:
                d = cand[0][1][0]()
                n, s, nb, ok, xok, tb = walk_chunks(d, 0, h['codec'], h['channels'], target=h['numsamples'])
                add(label + ':' + name, sns, 'snr+sns', h, ok and s >= h['numsamples'], xok if h['codec'] == 3 else '',
                    s, nb, tables=tb)
            else:
                add(label + ':' + name, name, 'snr', h, '', '', 0, 0, 'no .sns')
        elif ext == 'abk':
            b = get(); i = b.find(b'S10A')
            if i < 0:
                continue
            ver, cnt = struct.unpack_from('>II', b, i + 4)
            for k in range(cnt):
                off = struct.unpack_from('>I', b, i + 12 + 4 * k)[0]
                if off == 0xFFFFFFFF:
                    continue
                h = parse_snr(b, i + off)
                if not plausible_snr(h):
                    rows.append(dict(container=label, name='%s#%d' % (name, k), kind='abk', codec='?', note='bad header'))
                    continue
                if h['playtype'] == 0:
                    ok, xok, s, nb, tb = ram_data(b, h, i + off + h['hdrsize'])
                    add(label, '%s#%d' % (name, k), 'abk', h, ok, xok, s, nb, tables=tb)
                else:
                    add(label, '%s#%d' % (name, k), 'abk', h, '', '', 0, 0, 'streamed part elsewhere')
        elif ext == 'sth':
            b = get()
            dat = by_name.get((name[:-4] + '.dat').lower(), [])
            dat = [c for c in dat if c[0] == label.split(':')[0]] or dat
            d = dat[0][1][0]() if dat else b''
            p = 0; k = 0
            while p + 12 <= len(b):
                off = struct.unpack_from('>I', b, p)[0]
                h = parse_snr(b, p + 4)
                if not plausible_snr(h):
                    break
                n, s, nb, ok, xok, tb = walk_chunks(d, off, h['codec'], h['channels'], target=h['numsamples'])
                add(label, '%s#%d' % (name, k), 'speech', h, ok and s >= h['numsamples'], xok if h['codec'] == 3 else '',
                    s, nb, tables=tb)
                p += 4 + h['hdrsize']; k += 1
        elif ext == 'mus':
            path = os.path.join(root, label)
            with open(path, 'rb') as f:
                hdr = f.read(40)
                nent = struct.unpack_from('<i', hdr, 4)[0]
                ents = f.read(28 * nent)
                for k in range(nent):
                    chk, idx, sub, snro, snso, snrb, snsb, gs = struct.unpack_from('>IHHIIIII', ents, 28 * k)
                    f.seek(snro << 4); hb = f.read(64)
                    h = parse_snr(hb)
                    if not plausible_snr(h):
                        rows.append(dict(container=label, name='entry%d' % k, kind='mus', codec='?', note='bad header'))
                        continue
                    if snso:
                        f.seek(snso << 7)
                    else:
                        f.seek((snro << 4) + h['hdrsize'])
                    d = f.read(min(max(snsb, snrb) * 128 + (1 << 16), 1 << 26))
                    n, s, nb, ok, xok, tb = walk_chunks(d, 0, h['codec'], h['channels'], target=h['numsamples'])
                    add(label, 'entry%d' % k, 'mus', h, ok and s >= h['numsamples'], xok if h['codec'] == 3 else '', s, nb,
                        note='sns' if snso else 'ram', tables=tb)
        elif ext in ('grain', 'bnk'):
            b = get()
            c = scan_heuristic(label, name, b, ext)
            if c == 0 and ext in ('grain', 'bnk'):
                rows.append(dict(container=label, name=name, kind=ext, codec='?', note='no RAM header found'))

    cols = ['container', 'name', 'kind', 'codec', 'ch', 'rate', 'play', 'loop', 'samples', 'seconds', 'data_samples',
            'data_bytes', 'data_ok', 'xma_ok', 'table', 'note']
    with open(out, 'w', encoding='utf-8') as f:
        f.write('\t'.join(cols) + '\n')
        for r in rows:
            f.write('\t'.join(('%.3f' % r[c]) if isinstance(r.get(c), float) else str(r.get(c, '')) for c in cols) + '\n')

    # summary
    agg = collections.defaultdict(lambda: [0, 0.0, 0, 0, 0])
    for r in rows:
        key = (r['kind'], r['codec'], r.get('ch', ''), r.get('rate', ''), r.get('play', ''))
        a = agg[key]; a[0] += 1; a[1] += r.get('seconds', 0) or 0; a[2] += r.get('data_bytes', 0) or 0
        a[3] += 1 if r.get('data_ok') is False else 0
        a[4] += 1 if r.get('xma_ok') is False else 0
    print('kind\tcodec\tch\trate\tplay\tcount\thours\tdata MB\tdata_bad\txma_bad')
    for k in sorted(agg, key=lambda k: tuple(str(x) for x in k)):
        a = agg[k]
        print('\t'.join(str(x) for x in k) + '\t%d\t%.2f\t%.1f\t%d\t%d' % (a[0], a[1] / 3600, a[2] / 1e6, a[3], a[4]))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
