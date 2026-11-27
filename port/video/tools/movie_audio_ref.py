"""Reference decode of a movie's audio (SND9 GSTR / EA-XA R2) with FFmpeg's adpcm_ea_r2 (PyAV), written as a
float WAV of the first N seconds, for audio_path_check.py against sk8movie_path_test's Dac output.

usage: python -I movie_audio_ref.py <movie.vp6> <out.wav> [seconds]
"""
import sys, os, struct
import numpy as np
import av
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'audio', 'tools'))
import wavio


def main(movie, out, seconds=20):
    seconds = float(seconds)
    d = open(movie, 'rb').read(64 << 20)
    pos = 0; ch = 1; rate = 48000; pk = []
    while pos + 8 <= len(d):
        tag = d[pos:pos + 4]; size = struct.unpack_from('<I', d, pos + 4)[0]
        if size < 8:
            break
        if tag == b'SCHl':
            p = pos + 16; tags = {}
            while d[p] != 0xFF:
                t = d[p]
                if t in (0xFC, 0xFD, 0xFE):
                    p += 1; continue
                s = d[p + 1]; tags[t] = int.from_bytes(d[p + 2:p + 2 + s], 'big'); p += 2 + s
            ch = tags.get(0x82, 1); rate = tags.get(0x84, 48000)
        elif tag == b'SCDl':
            pk.append(d[pos + 8:pos + size])
        pos += size
    dec = av.CodecContext.create('adpcm_ea_r2', 'r')
    dec.sample_rate = rate
    dec.layout = {1: 'mono', 2: 'stereo', 6: '5.1'}.get(ch, 'mono')
    dec.open()
    outs = []; n = 0
    for p in pk:
        hdr = struct.unpack_from('>%dI' % (1 + ch), p, 0)
        p = struct.pack('<%dI' % (1 + ch), *hdr) + p[4 * (1 + ch):]
        for fr in dec.decode(av.Packet(p)):
            a = fr.to_ndarray().reshape(ch, -1)
            outs.append(a); n += a.shape[1]
        if n > seconds * rate:
            break
    a = np.concatenate(outs, axis=1).astype(np.float32)
    if np.abs(a).max() > 2:
        a /= 32768.0
    wavio.write_wav_f32(out, a[:, :int(seconds * rate)], rate)
    print('reference', a.shape, rate)


if __name__ == '__main__':
    main(*sys.argv[1:])
