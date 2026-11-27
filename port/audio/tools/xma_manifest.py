"""Manifest of every EA-XMA sound of the data for the 32-bit decode census (sk8xma_census): one line per sound
with the file and absolute offset of its chunk stream, so the native tool reads the data straight from the
shipped files (BIG members of the audio archives are stored, not compressed; nested BIGs add their offsets).

Same walk and the same sound list as audio_census.py (section 1 of docs/audio_video_plan.md).

usage: python -I xma_manifest.py <data root> <out manifest.tsv>
  columns: id  label  name  kind  channels  rate  samples  file  offset  loopstart (-1: no loop)
"""
import sys, os, struct, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eabig
from eaaudio import parse_snr, plausible_snr, walk_chunks


def parse_big_bytes(d):
    if d[:4] not in (b'BIG4', b'BIGF'):
        return None
    count, hs = struct.unpack_from('>II', d, 8)
    out = []; p = 16
    for _ in range(count):
        off, size = struct.unpack_from('>II', d, p); p += 8
        e = d.index(b'\0', p); out.append((d[p:e].decode('latin-1'), off, size)); p = e + 1
    return out


def iter_blobs(root):
    """(label, name, bytes-getter, file, absolute offset of the member)"""
    for p in eabig.walk(root):
        rel = os.path.relpath(p, root)
        if p.lower().endswith('.big'):
            if os.path.getsize(p) < (1 << 31):
                yield from iter_big(rel, open(p, 'rb').read(), p, 0)
        else:
            yield rel, os.path.basename(p), (lambda p=p: open(p, 'rb').read()), p, 0


def iter_big(label, data, path, base):
    m = parse_big_bytes(data)
    if m is None:
        return
    for name, off, size in m:
        blob = data[off:off + size]
        if blob[:4] in (b'BIG4', b'BIGF'):
            yield from iter_big(label + ':' + name, blob, path, base + off)
        else:
            if eabig.is_refpack(blob):
                print('refpack member (not addressable):', label, name, file=sys.stderr)
            yield label, name, (lambda blob=blob: blob), path, base + off


rows = []


def add(label, name, kind, h, path, off):
    if h['codec'] != 3:
        return
    rows.append((label, name, kind, h['channels'], h['rate'], h['numsamples'], path, off, h['loopstart']))


def main(root, out):
    blobs = collections.OrderedDict()
    for label, name, get, path, off in iter_blobs(root):
        blobs[(label, name)] = (get, path, off)
    by_name = {}
    for (label, name), v in blobs.items():
        by_name.setdefault(name.lower(), []).append((label, v))

    for (label, name), (get, path, boff) in blobs.items():
        ext = name.rsplit('.', 1)[-1].lower()
        if ext == 'snr':
            b = get(); h = parse_snr(b)
            sns = name[:-4] + '.sns'
            cand = by_name.get(sns.lower(), [])
            lang = label.split(os.sep)[0] + os.sep if os.sep in label else ''
            cand = [c for c in cand if c[0].startswith(lang)] if lang else [c for c in cand if os.sep not in c[0]]
            cand = [c for c in cand if lang in c[0]] or cand
            if cand and plausible_snr(h):
                _, (g2, p2, o2) = cand[0]
                add(label + ':' + name, sns, 'snr+sns', h, p2, o2)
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
                if plausible_snr(h) and h['playtype'] == 0:
                    add(label, '%s#%d' % (name, k), 'abk', h, path, boff + i + off + h['hdrsize'])
        elif ext == 'sth':
            b = get()
            dat = by_name.get((name[:-4] + '.dat').lower(), [])
            dat = [c for c in dat if c[0] == label.split(':')[0]] or dat
            if not dat:
                continue
            _, (g2, p2, o2) = dat[0]
            p = 0; k = 0
            while p + 12 <= len(b):
                off = struct.unpack_from('>I', b, p)[0]
                h = parse_snr(b, p + 4)
                if not plausible_snr(h):
                    break
                add(label, '%s#%d' % (name, k), 'speech', h, p2, o2 + off)
                p += 4 + h['hdrsize']; k += 1
        elif ext == 'mus':
            fpath = os.path.join(root, label)
            with open(fpath, 'rb') as f:
                hdr = f.read(40)
                nent = struct.unpack_from('<i', hdr, 4)[0]
                ents = f.read(28 * nent)
                for k in range(nent):
                    chk, idx, sub, snro, snso, snrb, snsb, gs = struct.unpack_from('>IHHIIIII', ents, 28 * k)
                    f.seek(snro << 4); hb = f.read(64)
                    h = parse_snr(hb)
                    if not plausible_snr(h):
                        continue
                    data_off = (snso << 7) if snso else (snro << 4) + h['hdrsize']
                    add(label, 'entry%d' % k, 'mus', h, fpath, data_off)
        elif ext in ('grain', 'bnk'):
            b = get(); i = 0; L = len(b) - 16
            while i < L:
                if b[i] <= 0x05:
                    h = parse_snr(b, i)
                    if plausible_snr(h) and h['playtype'] == 0:
                        n, s, nb, ok, xok, tb = walk_chunks(b, i + h['hdrsize'], h['codec'], h['channels'],
                                                            target=h['numsamples'])
                        if ok and s == h['numsamples']:
                            add(label, name + '@%x' % i, ext, h, path, boff + i + h['hdrsize'])
                            i += h['hdrsize'] + nb; continue
                i += 1

    with open(out, 'w', encoding='utf-8') as f:
        f.write('id\tlabel\tname\tkind\tchannels\trate\tsamples\tfile\toffset\tloopstart\n')
        for n, r in enumerate(rows):
            f.write('%d\t%s\n' % (n, '\t'.join(str(x) for x in r)))
    print('%d EA-XMA sounds' % len(rows))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
