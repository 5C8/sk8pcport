"""Structure walk of every shipped splicer bank (.bnk, read by AudioAssetManager::ResolveData and
SpliceManager::LoadSpliceData; big-endian as shipped). Layout from the reading code:

  i32 sizeData, i32 numSplices
  SPLICE_Data[numSplices] (20 bytes: u32 NameHash, u16 SpliceIndex, s8 eSpliceType, u8 Num_SampleRefs,
      u16 Volume, u16 Pitch, s16 RND_Pitch, u16 RND_Vol, u32 pSampleRefList (run time))
  SPLICE_SampleRef[sum Num_SampleRefs] (24 bytes: u16 SampleIndex, s8 eSpliceType, pad, u16 Volume, u16 Pitch,
      u16 Offset, s8 Az, pad, u16 Duration, u16 FadeIn, u16 FadeOut, u16 RND_Vol, s16 RND_Pitch, u8 Priority,
      u8 eRollOffType)                                          -- sizeData bytes in all
      (the bytes after eSpliceType and Az hold tool data, e.g. Az's low byte: read as single bytes, not swapped)
  u32 numSamples, i32 toc[numSamples] (offsets from the sample data), sample data: per sample an SndPlayer1
      SNR header + chunks (endian neutral / read big-endian by SndPlayer1)

Checks: sizeData == 20 * numSplices + 24 * refs; pSampleRefList words 0 (the PC swap's marker); sample indexes < numSamples; every toc entry starts a plausible
SNR header whose chunk walk ends at the next entry (or the end of the file, within alignment padding).
Prints the multi-byte field offsets the PC swap must reverse (splice_expected.py uses walk()).

usage: python -I splice_check.py <data root>
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eaaudio import parse_snr, plausible_snr, walk_chunks

DATA_WORDS = ((0, 4), (4, 2), (8, 2), (10, 2), (12, 2), (14, 2))          # pSampleRefList is set at load
REF_WORDS = ((0, 2), (4, 2), (6, 2), (8, 2), (12, 2), (14, 2), (16, 2), (18, 2), (20, 2))


def walk(b):
    """Returns (numSplices, refs, numSamples, words, problems)."""
    probs = []
    size, n = struct.unpack_from('>ii', b, 0)
    words = [(0, 4), (4, 4)]
    p = 8; refs = 0
    for i in range(n):
        for o, w in DATA_WORDS:
            words.append((p + o, w))
        refs += b[p + 7]
        if b[p + 16:p + 20] != bytes(4):
            probs.append('splice %d: pSampleRefList word not 0 (the PC swap marks it)' % i)
        if b[p + 6] != 0xFF and b[p + 6] > 40:
            probs.append('splice %d type %d' % (i, b[p + 6]))
        p += 20
    for k in range(refs):
        for o, w in REF_WORDS:
            words.append((p + o, w))
        p += 24
    if size != 20 * n + 24 * refs:
        probs.append('sizeData %d != %d' % (size, 20 * n + 24 * refs))
    sb = 8 + size
    ns = struct.unpack_from('>I', b, sb)[0]
    words.append((sb, 4))
    toc = list(struct.unpack_from('>%di' % ns, b, sb + 4))
    words += [(sb + 4 + 4 * i, 4) for i in range(ns)]
    data = sb + 4 + 4 * ns
    q = 8 + 20 * n
    for k in range(refs):
        si = struct.unpack_from('>H', b, q + 24 * k)[0]
        if si >= ns:
            probs.append('ref %d sample %d >= %d' % (k, si, ns))
    ends = sorted(set(toc)) + [len(b) - data]
    for i, o in enumerate(toc):
        h = parse_snr(b, data + o)
        if not plausible_snr(h):
            probs.append('sample %d: no SNR header at %d' % (i, o)); continue
        nxt = min(e for e in ends if e > o)
        nc, s, nb, ok, xok, tb = walk_chunks(b, data + o + h['hdrsize'], h['codec'], h['channels'], target=h['numsamples'])
        end = o + h['hdrsize'] + nb
        if not ok or s != h['numsamples'] or not (0 <= nxt - end < 128):
            probs.append('sample %d: chunks end %d, next %d, samples %d/%d' % (i, end, nxt, s, h['numsamples']))
    return n, refs, ns, words, probs


def iter_banks(root):
    from xma_manifest import iter_blobs
    seen = set()
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data', 'audio')):
        if name.lower().endswith('.bnk'):
            b = get()
            if len(b) >= 12 and struct.unpack_from('>i', b, 0)[0] + 12 <= len(b):
                yield label, name, b


def main(root):
    nb = bad = 0
    for label, name, b in iter_banks(root):
        n, refs, ns, words, probs = walk(b)
        nb += 1
        if probs:
            bad += 1
            print(label, name, 'PROBLEMS', probs[:4])
        else:
            print(label, name, 'ok: %d splices, %d refs, %d samples, %d bytes' % (n, refs, ns, len(b)))
    print('%d splicer banks, %d with problems' % (nb, bad))


if __name__ == '__main__':
    main(sys.argv[1])
