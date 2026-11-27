"""Reference EA-XMA decoder for verification (host tool, not shipped): splits each chunk's per-pair data into
2048-byte XMA packets and decodes every pair with FFmpeg's xma2 decoder through PyAV (FFmpeg 8 build).

EA-XMA layout (rwaudiocore EaXmaDec::Service): chunk payload = for each stereo pair (and a trailing mono
stream): u32 BE (bytes incl. the word << 2 | decoder table), then that pair's XMA packets, fed to the XMA
context in 2048-byte pieces; every chunk holds 10 XMA frames (5120 samples) per pair. The pair packet
streams are continuous across chunks (one XMA context per pair for the whole sound).
"""
import struct
import numpy as np
import av

XMA_PACKET = 2048
XMA_INVALID_SAMPLES = 384   # eaxmafileformat.h: the hardware outputs this many invalid samples first


def split_chunks(data, pos, channels, target):
    """Yields (samples_in_chunk, [pair bytes ...]) for each chunk."""
    total = 0
    pairs = (channels + 1) // 2
    while pos + 8 <= len(data):
        w, s = struct.unpack_from('>II', data, pos)
        size = w & 0x7FFFFFFF
        q = pos + 8
        out = []
        for _ in range(pairs):
            pw = struct.unpack_from('>I', data, q)[0]
            n = pw >> 2
            out.append(data[q + 4:q + n])
            q += n
        yield s, out, pw & 3
        total += s
        pos += size
        if (w >> 31) or total >= target:
            break


def xma2_extradata(channels, rate):
    # XMA2WAVEFORMATEX tail (34 bytes): FFmpeg 8 reads NumStreams (u16 LE) and ChannelMask (u32 LE) from it.
    # One decoder per EA pair, so one stream.
    return struct.pack('<HI', 1, 0x4 if channels == 1 else 0x3) + bytes(28)


class PairDecoder:
    def __init__(self, nch, rate):
        self.c = av.CodecContext.create('xma2', 'r')
        self.c.sample_rate = rate
        self.c.layout = 'mono' if nch == 1 else 'stereo'
        self.c.extradata = xma2_extradata(nch, rate)
        self.c.options = {'block_align': str(XMA_PACKET)}
        self.c.open()
        self.nch = nch
        self.out = []
        self.errors = []
        self.npk = 0

    def feed(self, b):
        for i in range(0, len(b), XMA_PACKET):
            pkt = av.Packet(b[i:i + XMA_PACKET])
            try:
                for fr in self.c.decode(pkt):
                    self.out.append(fr.to_ndarray().reshape(self.nch, -1))
            except av.error.InvalidDataError:
                self.errors.append((self.npk, len(b[i:i + XMA_PACKET])))
            self.npk += 1

    def finish(self):
        try:
            for fr in self.c.decode(None):
                self.out.append(fr.to_ndarray().reshape(self.nch, -1))
        except av.error.EOFError:
            pass
        return np.concatenate(self.out, axis=1) if self.out else np.zeros((self.nch, 0), np.float32)


def decode_eaxma(data, pos, channels, rate, numsamples, skip=XMA_INVALID_SAMPLES):
    """Returns float32 array (channels, numsamples) and info dict."""
    pairs = []
    left = channels
    while left > 0:
        n = 2 if left >= 2 else 1
        pairs.append(PairDecoder(n, rate)); left -= n
    chunks = 0; chunk_samples = []; tables = set()
    for s, pd, tb in split_chunks(data, pos, channels, numsamples):
        chunks += 1; chunk_samples.append(s); tables.add(tb)
        for dec, b in zip(pairs, pd):
            dec.feed(b)
    outs = [p.finish() for p in pairs]
    L = min(o.shape[1] for o in outs)
    pcm = np.concatenate([o[:, :L] for o in outs], axis=0)
    info = dict(errors=[p.errors for p in pairs], chunks=chunks, decoded=L, numsamples=numsamples, skip=skip, tables=sorted(tables))
    return pcm[:, skip:skip + numsamples], info
