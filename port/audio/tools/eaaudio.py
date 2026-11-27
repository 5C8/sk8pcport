"""EA audio formats of Skate 1 (rwaudiocore 3.02 SndPlayer1 'SNR' headers + chunked sample data).

SNR header (bit-packed, most significant bit first, read a byte at a time -> endian neutral):
  version:4 codec:4 channels-1:6 samplerate:18 | playtype:2 loop:1 numsamples:29
  [loopstart:32 if loop] [giga ram samples:32 if playtype 2] [loop stream offset:32 if loop and streamed]
Codec (SndPlayer1::sDecoderGuidLut): 0 XAS(Xas0) 1 EALayer3 v30 2 PCM16BE 3 EA-XMA 4 XAS1 5 EALayer3 v31.
Play type: 0 RAM, 1 stream, 2 gigasample.

Sample data = chunks: u32 (bit31 last chunk, bits 0..30 chunk size incl. this 8-byte header), u32 samples
in the chunk, payload. Both words are read natively by SndPlayer1 (CopyUnaligned32) -> big-endian on disk.
EA-XMA payload: per stereo pair (or trailing mono) a u32 BE word (bytes incl. the word << 2 | decoder table)
followed by that many bytes of XMA packets (2048-byte packets, the last one may be short).
"""
import struct

CODECS = {0: 'XAS0', 1: 'EALayer3', 2: 'PCM16BE', 3: 'EA-XMA', 4: 'XAS1', 5: 'EALayer31'}
PLAYTYPES = {0: 'ram', 1: 'stream', 2: 'giga'}
RATES = {8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000}


class Bits:
    def __init__(self, b, pos=0):
        self.b = b; self.p = pos * 8

    def get(self, n):
        v = 0
        while n:
            i, bp = divmod(self.p, 8)
            nb = min(8 - bp, n)
            v = (v << nb) | ((self.b[i] >> (8 - bp - nb)) & ((1 << nb) - 1))
            self.p += nb; n -= nb
        return v


def parse_snr(b, pos=0):
    """Returns dict or None. Raises nothing."""
    if len(b) < pos + 8:
        return None
    g = Bits(b, pos)
    h = {}
    h['version'] = g.get(4)
    h['codec'] = g.get(4)
    h['channels'] = g.get(6) + 1
    h['rate'] = g.get(18)
    h['playtype'] = g.get(2)
    h['loop'] = g.get(1)
    h['numsamples'] = g.get(29)
    need = 8 + 4 * (h['loop'] + (h['playtype'] == 2) + h['loop'])
    if len(b) < pos + need:
        return None
    h['loopstart'] = g.get(32) if h['loop'] else -1
    h['giga'] = g.get(32) if h['playtype'] == 2 else 0
    if h['loop'] and (h['playtype'] == 1 or (h['playtype'] == 2 and h['loopstart'] >= h['giga'])):
        h['loopoffset'] = g.get(32)
    else:
        h['loopoffset'] = 0
    h['hdrsize'] = g.p // 8 - pos
    return h


def plausible_snr(h):
    return (h is not None and h['version'] == 0 and h['codec'] in CODECS and h['channels'] <= 8
            and 4000 <= h['rate'] <= 48000 and h['playtype'] <= 2 and 0 < h['numsamples'] < (1 << 28))


def walk_chunks(b, pos, codec=None, channels=None, limit=None, target=None):
    """Walks a chunk stream until the last-chunk flag or `target` samples. Returns
    (chunks, samples, bytes, ok, xma_ok, tables). The last chunk of a sound may carry padding after its
    pair data (seen: up to a few dozen bytes), which is accepted."""
    n = 0; samples = 0; start = pos; ok = True; xma_ok = True; tables = set()
    end = len(b) if limit is None else min(len(b), pos + limit)
    while pos + 8 <= end:
        w, s = struct.unpack_from('>II', b, pos)
        size = w & 0x7FFFFFFF
        if size < 8 or pos + size > len(b):
            ok = False; break
        if codec == 3 and channels:
            q = pos + 8; pairs = (channels + 1) // 2; tot = 0
            for _ in range(pairs):
                if q + 4 > pos + size:
                    xma_ok = False; break
                pw = struct.unpack_from('>I', b, q)[0]
                tables.add(pw & 3)
                ps = pw >> 2
                if ps < 4:
                    xma_ok = False; break
                tot += ps; q += ps
            pad = size - 8 - tot
            if pad < 0 or (pad > 0 and not (w >> 31 or (target and samples + s >= target))) or pad >= 128:
                xma_ok = False
        n += 1; samples += s; pos += size
        if w >> 31 or (target is not None and samples >= target):
            break
    else:
        if n == 0:
            ok = False
    return n, samples, pos - start, ok, xma_ok, tables
