"""Audio codec prototype over real Skate 1 streams.

For each picked sound: extract SNR header + chunk data, decode EA-XMA with the reference (PyAV FFmpeg 8 xma2)
and with our 32-bit sk8xma build (sk8audio_proto decode), check durations and signal sanity, then produce
the candidate PC forms (XAS1 via the game's encoder port; Opus via libopus) and decode them back.

usage: python -I proto_audio.py <data root> <sk8audio_proto.exe> <work dir> [report.md]
"""
import sys, os, struct, subprocess, time, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import av
import eabig, eaaudio, eaxma_ref, wavio
from audio_census import parse_big_bytes


def big_members(path):
    return {n: (o, s) for n, o, s in eabig.read_big(path)}


def nested(path, inner_name):
    m = big_members(path)
    inner = eabig.member_bytes(path, *m[inner_name])
    return {n: inner[o:o + s] for n, o, s in parse_big_bytes(inner)}


def pick(root):
    """Returns list of (label, snr bytes, data bytes, data offset)."""
    out = []
    A = os.path.join(root, 'audio')
    # 1+2: music streams (.mus): one 6ch interactive-world cue and one stereo licensed song
    for mus, want_ch in (('World_Stream.mus', 6), ('Ipod_Stream.mus', 2)):
        p = os.path.join(A, 'music', mus)
        with open(p, 'rb') as f:
            hdr = f.read(40); n = struct.unpack_from('<i', hdr, 4)[0]
            ents = [struct.unpack_from('>IHHIIIII', f.read(28)) for _ in range(n)]
            best = None
            for e in ents:
                f.seek(e[3] << 4); h = eaaudio.parse_snr(f.read(32))
                if h and h['channels'] == want_ch and e[4]:
                    if best is None or h['numsamples'] > best[1]['numsamples']:
                        best = (e, h)
            e, h = best
            f.seek(e[3] << 4); snr = f.read(h['hdrsize'])
            f.seek(e[4] << 7); data = f.read(e[6] * 128 + 65536 if e[6] else 1 << 25)
        out.append(('mus %s #%d' % (mus, ents.index(e)), snr, data))
    # 3: speech, mono 44.1 kHz (living world)
    p = os.path.join(A, 'english', 'livingworldspeech.big')
    m = big_members(p)
    sth_big = [n for n in m if n.endswith('sth.big')][0]
    sths = nested(p, sth_big)
    found = False
    for name in sorted(sths):
        sth = sths[name]
        for k in range(0, len(sth) - 11, 12):
            off = struct.unpack_from('>I', sth, k)[0]; h = eaaudio.parse_snr(sth, k + 4)
            if h['channels'] == 1 and h['numsamples'] > 3 * h['rate']:
                dat = eabig.member_bytes(p, *m[name[:-4] + '.dat'])
                out.append(('speech %s' % name, sth[k + 4:k + 4 + h['hdrsize']], dat[off:off + (1 << 22)]))
                found = True; break
        if found:
            break
    # 4: ambience quad stream
    m = big_members(os.path.join(A, 'ambienceresident.big'))
    snr = eabig.member_bytes(os.path.join(A, 'ambienceresident.big'), *m['00_Quad_Tunnels.snr'])
    m2 = big_members(os.path.join(A, 'ambience.big'))
    out.append(('ambience 00_Quad_Tunnels', snr, eabig.member_bytes(os.path.join(A, 'ambience.big'), *m2['00_Quad_Tunnels.sns'])))
    # 5: NIS 6ch 44.1 kHz cutscene stream
    p = os.path.join(A, 'english', 'nis.big')
    res = nested(p, 'nisresident.big')
    m = big_members(p)
    best = None
    for n, b in res.items():
        h = eaaudio.parse_snr(b)
        if h['channels'] == 6 and (best is None or h['numsamples'] > best[1]['numsamples']):
            best = (n, h, b)
    n, h, b = best
    out.append(('nis %s' % n, b[:h['hdrsize']], eabig.member_bytes(p, *m[n[:-4] + '.sns'])))
    # 6: RAM sfx from an AEMS bank (stereo 48 kHz), 7: a grain (mono)
    p = os.path.join(A, 'emitters.big'); m = big_members(p)
    b = eabig.member_bytes(p, *m['Church_Bells.abk'])
    i = b.find(b'S10A'); cnt = struct.unpack_from('>I', b, i + 8)[0]
    best = None
    for k in range(cnt):
        o = struct.unpack_from('>I', b, i + 12 + 4 * k)[0]
        if o == 0xFFFFFFFF: continue
        h = eaaudio.parse_snr(b, i + o)
        if h['channels'] == 2 and h['playtype'] == 0 and (best is None or h['numsamples'] > best[1]['numsamples']):
            best = (i + o, h)
    o, h = best
    out.append(('abk Church_Bells', b[o:o + h['hdrsize']], b[o + h['hdrsize']:]))
    return out


def stats(pcm, rate, bounds):
    d = {}
    d['finite'] = bool(np.isfinite(pcm).all())
    d['peak_db'] = float(20 * np.log10(max(np.abs(pcm).max(), 1e-9)))
    d['rms_db'] = [round(float(10 * np.log10(max((c.astype(np.float64) ** 2).mean(), 1e-20))), 1) for c in pcm]
    # 99% energy bandwidth over the mixed-down signal
    x = pcm.mean(axis=0).astype(np.float64)
    N = 4096
    if len(x) >= N:
        segs = len(x) // N
        S = np.zeros(N // 2 + 1)
        w = np.hanning(N)
        for s in range(segs):
            S += np.abs(np.fft.rfft(x[s * N:(s + 1) * N] * w)) ** 2
        c = np.cumsum(S) / S.sum()
        d['bw99_hz'] = int(np.searchsorted(c, 0.99) * rate / N)
    # click check at chunk boundaries: mean |first difference| at boundaries / overall
    dx = np.abs(np.diff(pcm, axis=1)).mean(axis=0)
    b = [k - 1 for k in bounds if 1 <= k < len(dx)]
    if b:
        d['boundary_diff_ratio'] = round(float(dx[b].mean() / max(dx.mean(), 1e-12)), 2)
    return d


def best_lag(ref, test, span=2048):
    """Lag (test index - ref index) maximising the cross-correlation on the loudest channel."""
    c = int(np.argmax((ref.astype(np.float64) ** 2).sum(axis=1)))
    n = min(ref.shape[1], test.shape[1]) - 2 * span
    if n <= 4096:
        return 0
    a = ref[c, span:span + n].astype(np.float64)
    b = test[c, :n + 2 * span].astype(np.float64)
    N = 1 << int(np.ceil(np.log2(n + 4 * span)))
    x = np.fft.irfft(np.fft.rfft(b, N) * np.conj(np.fft.rfft(a, N)), N)
    return int(np.argmax(x[:2 * span + 1])) - span


def shift(ref, test, lag):
    if lag > 0:
        test = test[:, lag:]
    elif lag < 0:
        ref = ref[:, -lag:]
    n = min(ref.shape[1], test.shape[1])
    return ref[:, :n], test[:, :n]


def lsd_db(ref, test, lag=0, N=2048, rate=48000):
    """Log-spectral distance in dB (RMS over bins up to 16 kHz, mean over frames that carry signal)."""
    ref, test = shift(ref, test, lag)
    w = np.hanning(N); out = []
    k = int(min(16000, rate / 2) / rate * N)
    for c in range(ref.shape[0]):
        for s in range(0, ref.shape[1] - N, N * 4):
            A = np.abs(np.fft.rfft(ref[c, s:s + N] * w)) ** 2
            if A[1:k].mean() < 1e-7:
                continue
            B = np.abs(np.fft.rfft(test[c, s:s + N] * w)) ** 2
            out.append(np.sqrt(np.mean((10 * np.log10((A[1:k] + 1e-9) / (B[1:k] + 1e-9))) ** 2)))
    return float(np.mean(out)) if out else 0.0


def snr_db(ref, test, lag=0):
    ref, test = shift(ref, test, lag)
    n = min(ref.shape[1], test.shape[1])
    e = ((ref[:, :n].astype(np.float64) - test[:, :n]) ** 2).sum()
    s = (ref[:, :n].astype(np.float64) ** 2).sum()
    return float(10 * np.log10(s / max(e, 1e-30)))


def opus_roundtrip(pcm, rate, kbps_per_ch):
    ch = pcm.shape[0]
    layout = {1: 'mono', 2: 'stereo', 4: 'quad', 6: '5.1'}[ch]
    enc = av.CodecContext.create('libopus', 'w')
    enc.sample_rate = 48000; enc.layout = layout; enc.format = 'flt'
    enc.bit_rate = int(kbps_per_ch * 1000 * ch)
    enc.open()
    fs = enc.frame_size
    inter = np.ascontiguousarray(pcm.T.astype(np.float32))
    pkts = []
    t0 = time.perf_counter()
    for i in range(0, inter.shape[0], fs):
        blk = inter[i:i + fs]
        if blk.shape[0] < fs:
            blk = np.vstack([blk, np.zeros((fs - blk.shape[0], ch), np.float32)])
        fr = av.AudioFrame.from_ndarray(blk.reshape(1, -1), format='flt', layout=layout)
        fr.sample_rate = 48000; fr.pts = i
        pkts += [bytes(p) for p in enc.encode(fr)]
    pkts += [bytes(p) for p in enc.encode(None)]
    t1 = time.perf_counter()
    dec = av.CodecContext.create('opus', 'r')
    dec.sample_rate = 48000; dec.layout = layout
    if enc.extradata:
        dec.extradata = enc.extradata
    dec.open()
    outs = []
    t2 = time.perf_counter()
    for p in pkts:
        for fr in dec.decode(av.Packet(p)):
            outs.append(fr.to_ndarray().reshape(-1, ch).T if fr.format.is_packed else fr.to_ndarray())
    t3 = time.perf_counter()
    y = np.concatenate(outs, axis=1)
    # FFmpeg's opus decoder already drops the 312-sample pre-skip; the encoder delay is left (aligned by best_lag)
    y = y[:, :pcm.shape[1] + 2048]
    size = sum(len(p) for p in pkts)
    return y, size, t1 - t0, t3 - t2


def main(root, exe, work, report=None):
    os.makedirs(work, exist_ok=True)
    results = []
    for label, snr, data in pick(root):
        h = eaaudio.parse_snr(snr)
        tag = ''.join(ch if ch.isalnum() else '_' for ch in label)[:48]
        r = dict(label=label, codec=eaaudio.CODECS[h['codec']], ch=h['channels'], rate=h['rate'],
                 play=eaaudio.PLAYTYPES[h['playtype']], header_samples=h['numsamples'],
                 seconds=round(h['numsamples'] / h['rate'], 2))
        n, s, nb, ok, xok, tb = eaaudio.walk_chunks(data, 0, h['codec'], h['channels'], target=h['numsamples'])
        data = data[:nb]
        r['xma_bytes'] = nb; r['xma_kbps'] = round(nb * 8 / (h['numsamples'] / h['rate']) / 1000, 1)
        r['chunks'] = n; r['chunk_samples'] = s; r['struct_ok'] = bool(ok and xok)
        open(os.path.join(work, tag + '.snr'), 'wb').write(snr)
        open(os.path.join(work, tag + '.sns'), 'wb').write(data)
        # reference decode (PyAV / FFmpeg 8)
        t0 = time.perf_counter()
        ref, info = eaxma_ref.decode_eaxma(data, 0, h['channels'], h['rate'], h['numsamples'], skip=0)
        r['ref_decoded'] = info['decoded']; r['ref_time_s'] = round(time.perf_counter() - t0, 3)
        wavio.write_wav_f32(os.path.join(work, tag + '.ref.wav'), ref, h['rate'])
        # chunk boundaries in output samples
        bounds = []; acc = 0; pos = 0
        while pos < len(data):
            w, cs = struct.unpack_from('>II', data, pos); acc += cs; bounds.append(acc); pos += w & 0x7FFFFFFF
        r['ref_stats'] = stats(ref, h['rate'], bounds[:-1])
        # our 32-bit sk8xma decode
        o = subprocess.run([exe, 'decode', os.path.join(work, tag + '.snr'), os.path.join(work, tag + '.sns'),
                            os.path.join(work, tag + '.sk8.wav')], capture_output=True, text=True)
        r['sk8_log'] = o.stdout.strip() or o.stderr.strip()
        sk8, _ = wavio.read_wav_f32(os.path.join(work, tag + '.sk8.wav'))
        lag = best_lag(ref, sk8)
        a, b = shift(ref, sk8, lag)
        r['sk8_decoded'] = sk8.shape[1]
        r['sk8_vs_ref_lag'] = lag
        r['sk8_vs_ref_maxdiff'] = round(float(np.abs(a - b).max()), 6)
        r['sk8_vs_ref_snr_db'] = round(snr_db(ref, sk8, lag), 1)
        r['sk8_stats'] = stats(sk8, h['rate'], bounds[:-1])
        # candidate (b): XAS1 through the game's encoder, decoded back. XMA output overshoots 0 dBFS (peaks to
        # +1.8 dB seen) and the 3.02 encoder does not clip, so the converter must clip first; compare to the clip.
        clipped = np.clip(ref, -1.0, 32767.0 / 32768.0)
        wavio.write_wav_f32(os.path.join(work, tag + '.clip.wav'), clipped, h['rate'])
        r['clip_snr_db'] = round(snr_db(ref, clipped), 1)
        o = subprocess.run([exe, 'xas1', os.path.join(work, tag + '.clip.wav'), os.path.join(work, tag + '.xas1'),
                            os.path.join(work, tag + '.xas1.wav')], capture_output=True, text=True)
        os.remove(os.path.join(work, tag + '.clip.wav'))
        r['xas1_log'] = o.stdout.strip() or o.stderr.strip()
        xas, _ = wavio.read_wav_f32(os.path.join(work, tag + '.xas1.wav'))
        r['xas1_bytes'] = os.path.getsize(os.path.join(work, tag + '.xas1'))
        r['xas1_snr_db'] = round(snr_db(clipped, xas), 1)
        r['xas1_lsd_db'] = round(lsd_db(clipped, xas, 0, rate=h['rate']), 2)
        os.remove(os.path.join(work, tag + '.xas1.wav'))
        r['xas1_size_ratio'] = round(r['xas1_bytes'] / nb, 2)
        # candidate (c): Opus (48 kHz sources only here; 44.1 kHz ones would be resampled at conversion)
        if h['rate'] == 48000:
            for kb in (48, 64):
                y, size, te, td = opus_roundtrip(ref, h['rate'], kb)
                r['opus%d_bytes' % kb] = size
                r['opus%d_size_ratio' % kb] = round(size / nb, 2)
                lg = best_lag(ref, y)
                r['opus%d_lag' % kb] = lg
                r['opus%d_snr_db' % kb] = round(snr_db(ref, y, lg), 1)
                r['opus%d_lsd_db' % kb] = round(lsd_db(ref, y, lg), 2)
                r['opus%d_dec_cpu_pct' % kb] = round(100 * td / r['seconds'], 3)
        results.append(r)
        print(json.dumps(r, indent=None))
    if report:
        with open(report, 'w') as f:
            json.dump(results, f, indent=1)


if __name__ == '__main__':
    main(*sys.argv[1:])
