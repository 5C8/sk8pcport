"""Compares vp6_test's raw I420 output with FFmpeg's VP6 decoder (PyAV) frame by frame, writes PNGs of a few
frames, and decodes the movie's audio track (SND9 GSTR header, EA-XA "R2" frames with a big-endian count and channel offsets in SCDl) as a sanity check.

usage: python -I vp6_compare.py <movie.vp6> <ours.yuv> <frames> <png dir>
"""
import sys, os, struct
import numpy as np
import av
from PIL import Image


def yuv_to_rgb(y, u, v):
    # BT.601 limited range (VP6 / FFmpeg default for this content)
    u = np.repeat(np.repeat(u, 2, 0), 2, 1)[:y.shape[0], :y.shape[1]].astype(np.float32) - 128
    v = np.repeat(np.repeat(v, 2, 0), 2, 1)[:y.shape[0], :y.shape[1]].astype(np.float32) - 128
    yy = (y.astype(np.float32) - 16) * 1.164
    r = yy + 1.596 * v
    g = yy - 0.392 * u - 0.813 * v
    b = yy + 2.017 * u
    return np.clip(np.stack([r, g, b], -1), 0, 255).astype(np.uint8)


def psnr(a, b):
    m = np.mean((a.astype(np.float64) - b) ** 2)
    return 99.0 if m == 0 else 10 * np.log10(255 * 255 / m)


def main(movie, ours, n, outdir):
    n = int(n)
    os.makedirs(outdir, exist_ok=True)
    c = av.open(movie)
    vs = c.streams.video[0]
    W, H = vs.codec_context.width, vs.codec_context.height
    fs = W * H * 3 // 2
    raw = open(ours, 'rb')
    res = []
    for i, fr in enumerate(c.decode(vs)):
        if i >= n:
            break
        planes = fr.to_ndarray(format='yuv420p')  # (H*3/2, W)
        fy = planes[:H]; fu = planes[H:H + H // 4].reshape(H // 2, W // 2); fv = planes[H + H // 4:].reshape(H // 2, W // 2)
        b = np.frombuffer(raw.read(fs), np.uint8)
        oy = b[:W * H].reshape(H, W); ou = b[W * H:W * H + W * H // 4].reshape(H // 2, W // 2); ov = b[W * H + W * H // 4:].reshape(H // 2, W // 2)
        # VP6 keeps frames bottom-up (the game's renderer flips them): flip to compare
        oy, ou, ov = oy[::-1], ou[::-1], ov[::-1]
        same = np.array_equal(fy, oy) and np.array_equal(fu, ou) and np.array_equal(fv, ov)
        res.append((i, fr.key_frame, same, round(psnr(fy, oy), 2), int(np.abs(fy.astype(int) - oy).max())))
        if i in (0, n // 2, n - 1):
            Image.fromarray(yuv_to_rgb(oy, ou, ov)).save(os.path.join(outdir, 'ours_%03d.png' % i))
            Image.fromarray(yuv_to_rgb(fy, fu, fv)).save(os.path.join(outdir, 'ffmpeg_%03d.png' % i))
    exact = sum(1 for r in res if r[2])
    print('frames compared', len(res), 'bit-exact', exact, 'min Y psnr', min(r[3] for r in res))
    for r in res[:5] + res[-3:]:
        print('  frame %d key %s exact %s Y psnr %.2f max|dY| %d' % r)
    if exact < len(res):
        bad = [r for r in res if not r[2]][:5]
        print('  first differing frames', bad)

    # audio track: SCHl (GSTR) + SCDl blocks -> FFmpeg adpcm_ea_r2 (count/offsets swapped to LE for it; u32 BE samples, u32 BE per-channel offsets)
    d = open(movie, 'rb').read(64 << 20)
    pos = 0; ch = None; pk = []
    while pos + 8 <= len(d):
        tag = d[pos:pos + 4]; size = struct.unpack_from('<I', d, pos + 4)[0]
        if size < 8:
            break
        if tag == b'SCHl':
            p = pos + 8 + 8  # 'GSTR' + version bytes
            tags = {}
            while d[p] != 0xFF:
                t = d[p]
                if t in (0xFC, 0xFD, 0xFE):
                    p += 1; continue
                s = d[p + 1]; v = int.from_bytes(d[p + 2:p + 2 + s], 'big'); tags[t] = v; p += 2 + s
            ch = tags.get(0x82, 1); rate = tags.get(0x84, 48000); frames = tags.get(0x85, 0); rep = tags.get(0xA0, 10)
            print('audio header GSTR tags', {hex(k): v for k, v in tags.items()}, '-> channels', ch, 'rate', rate,
                  'frames', frames, '(%.2f s)' % (frames / rate), 'samplerep', rep)
        elif tag == b'SCDl':
            pk.append(d[pos + 8:pos + size])
        pos += size
    dec = av.CodecContext.create('adpcm_ea_r2', 'r')
    dec.sample_rate = rate
    dec.layout = {1: 'mono', 2: 'stereo', 6: '5.1'}.get(ch, 'mono')
    dec.open()
    out = []; bad = []
    for p in pk:
        # SND9 writes the sample count and the per-channel offsets big-endian; FFmpeg's R2 reads them LE
        hdr = struct.unpack_from('>%dI' % (1 + ch), p, 0)
        p = struct.pack('<%dI' % (1 + ch), *hdr) + p[4 * (1 + ch):]
        try:
            for fr in dec.decode(av.Packet(p)):
                out.append(fr.to_ndarray().reshape(ch, -1))
        except av.error.InvalidDataError:
            bad.append(len(out))
    a = np.concatenate(out, axis=1).astype(np.float64) / (32768.0 if np.abs(np.concatenate(out, axis=1)).max() > 2 else 1.0)
    secs = a.shape[1] / rate
    print('undecodable blocks', len(bad), bad[:5])
    print('audio blocks in first 64 MB', len(pk), 'samples', a.shape[1], '(%.2f s)' % secs,
          'rms dB per channel', [round(float(10 * np.log10(max((x ** 2).mean(), 1e-20))), 1) for x in a])


if __name__ == '__main__':
    main(*sys.argv[1:])
