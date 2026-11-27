"""Structure walk of every shipped grain bank (.grain; GrainPlayer AudBoard::Initialze reads it raw, big-endian as
shipped): f32 grain size (s), f32 sample length (s), i32 part count, u32 28 in every file (not read; the PC build's converted-data check),
i32 part offsets[count] (from the sound data), then the sound data: per part an SndPlayer1 sound (SNR header +
chunks, endian neutral). Checks: the 28, sizes plausible, every offset starts an SNR header whose chunks end at the
next offset (or the end, within padding), part lengths add up to the sample length.

usage: python -I grain_check.py <data root> [<out dir> [--convert <sk8convert.exe>]]
  with <out dir>: also writes each bank and the little-endian image the converter must write (<name>.expected:
  the four header words and the part offsets reversed; port/converter/src/fmt_aud_misc.cpp) for sk8grain_test;
  with --convert <sk8convert.exe> also the converter's own output (<name>.converted, sk8convert fmt-convert)
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eaaudio import parse_snr, plausible_snr, walk_chunks


def walk(b):
    probs = []
    gs, fl, n, pad = struct.unpack_from('>ffiI', b, 0)
    if pad != 28:
        probs.append('word 3 is %d, not 28' % pad)
    if not (0 < gs < 10 and 0 < fl < 3600 and 0 < n < 100000):
        probs.append('header %r %r %d' % (gs, fl, n))
        return gs, fl, n, probs
    offs = struct.unpack_from('>%di' % n, b, 16)
    data = 16 + 4 * n
    ends = sorted(set(offs)) + [len(b) - data]
    total = 0
    for i, o in enumerate(offs):
        h = parse_snr(b, data + o)
        if not plausible_snr(h):
            probs.append('part %d: no SNR header' % i); continue
        nc, s, nb, ok, xok, tb = walk_chunks(b, data + o + h['hdrsize'], h['codec'], h['channels'], target=h['numsamples'])
        nxt = min(e for e in ends if e > o)
        end = o + h['hdrsize'] + nb
        if not ok or s != h['numsamples'] or not (0 <= nxt - end < 128):
            probs.append('part %d: ends %d next %d' % (i, end, nxt))
        total += h['numsamples'] / h['rate']
    if abs(total - fl) > 0.05 * fl + gs:
        probs.append('parts %.3f s vs length %.3f s' % (total, fl))
    return gs, fl, n, probs


def words(b):
    n = struct.unpack_from('>i', b, 8)[0]
    return [(4 * i, 4) for i in range(4 + n)]


def iter_grains(root):
    from xma_manifest import iter_blobs
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data', 'audio')):
        if name.lower().endswith('.grain'):
            yield label, name, get()


def main(root, out=None, conv=None):
    n = bad = 0
    if out:
        os.makedirs(out, exist_ok=True)
        lst = open(os.path.join(out, 'list.txt'), 'w')
    for label, name, b in iter_grains(root):
        gs, fl, parts, probs = walk(b)
        if out and not probs:
            e = bytearray(b)
            for o, w in words(b):
                e[o:o + w] = e[o:o + w][::-1]
            fn = '%02d_%s' % (n, name)
            open(os.path.join(out, fn), 'wb').write(b)
            open(os.path.join(out, fn + '.expected'), 'wb').write(bytes(e))
            if conv:
                import subprocess
                subprocess.run([conv, 'fmt-convert', os.path.join(out, fn), os.path.join(out, fn + '.converted')],
                               check=True, stdout=subprocess.DEVNULL)
            lst.write(fn + '\n')
        n += 1
        if probs:
            bad += 1
            print(label, name, 'PROBLEMS', probs[:4])
    print('%d grain banks, %d with problems' % (n, bad))


if __name__ == '__main__':
    a = sys.argv[1:]
    conv = None
    if '--convert' in a:
        i = a.index('--convert')
        conv = a[i + 1]
        del a[i:i + 2]
    main(*a[0:2], conv=conv)
