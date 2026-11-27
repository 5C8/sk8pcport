"""Checks a sk8audio_path_test WAV (6-channel Dac output) against the sound's direct sk8xma decode
(sk8xma_census --wav): where the sound starts in the output, its length (to the header's sample count), the
gain and channel mapping the mix applied, and the SNR after alignment (resampled to 48 kHz when the sound is not).

usage: python -I audio_path_check.py <out.wav> <reference.wav> [--plot out.png]
"""
import sys, os, struct
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xma_compare import read_wav_f32


def wav_rate(path):
    b = open(path, 'rb').read(64)
    return struct.unpack_from('<I', b, 24)[0]


def main(out_path, ref_path, plot=None):
    out = read_wav_f32(out_path).astype(np.float64)
    ref = read_wav_f32(ref_path).astype(np.float64)
    ro, rr = wav_rate(out_path), wav_rate(ref_path)
    if rr != ro:
        # linear-phase resample of the reference to the output rate (polyphase through FFT size change)
        n = int(round(ref.shape[1] * ro / rr))
        F = np.fft.rfft(ref, axis=1)
        G = np.zeros((ref.shape[0], n // 2 + 1), complex)
        k = min(F.shape[1], G.shape[1])
        G[:, :k] = F[:, :k]
        ref = np.fft.irfft(G, n, axis=1) * (n / ref.shape[1])
    ch_rms = np.sqrt((out ** 2).mean(axis=1))
    print('output: %d ch, %d frames (%.2f s), rms per channel (dBFS): %s' % (
        out.shape[0], out.shape[1], out.shape[1] / ro, ' '.join('%.1f' % (20 * np.log10(x) if x > 0 else -999) for x in ch_rms)))
    act = np.nonzero(np.abs(out).max(axis=0) > 1e-5)[0]
    if not len(act):
        print('SILENT'); return 1
    print('signal from %.3f s to %.3f s (%.3f s)' % (act[0] / ro, act[-1] / ro, (act[-1] - act[0]) / ro))
    # alignment on the first reference channel against every output channel
    r0 = ref[0]
    best = None
    for c in range(out.shape[0]):
        o = out[c]
        if ch_rms[c] == 0:
            continue
        L = 1 << int(np.ceil(np.log2(len(o) + len(r0))))
        xc = np.fft.irfft(np.fft.rfft(o, L) * np.conj(np.fft.rfft(r0, L)), L)
        lag = int(np.argmax(np.abs(xc[:len(o)])))
        if best is None or abs(xc[lag]) > best[2]:
            best = (c, lag, abs(xc[lag]))
    c0, lag, _ = best
    print('reference channel 0 is output channel %d, starting at output frame %d (%.4f s)' % (c0, lag, lag / ro))
    n = min(out.shape[1] - lag, ref.shape[1])
    res = []
    for rc in range(ref.shape[0]):
        r = ref[rc, :n]
        bestc = None
        for c in range(out.shape[0]):
            o = out[c, lag:lag + n]
            g = (o @ r) / max(r @ r, 1e-30)
            e = o - g * r
            snr = 10 * np.log10((g * g * (r @ r)) / max(e @ e, 1e-30))
            if bestc is None or snr > bestc[2]:
                bestc = (c, g, snr)
        res.append(bestc)
        print('reference ch %d -> output ch %d, gain %.4f (%.2f dB), SNR %.1f dB' % (rc, bestc[0], bestc[1],
              20 * np.log10(abs(bestc[1])), bestc[2]))
    tail = out[:, lag + n:]
    print('compared %d frames (%.3f s) = reference length %d; output after the sound: peak %.2e' % (
        n, n / ro, ref.shape[1], np.abs(tail).max() if tail.size else 0))
    if plot:
        import matplotlib
        matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        fig, ax = plt.subplots(2, 1, figsize=(12, 5), sharex=True)
        t = np.arange(out.shape[1]) / ro
        for c in range(out.shape[0]):
            ax[0].plot(t, out[c], lw=0.3, label='out %d' % c)
        ax[0].legend(fontsize=6); ax[0].set_title(os.path.basename(out_path))
        tr = (np.arange(ref.shape[1]) + lag) / ro
        for c in range(ref.shape[0]):
            ax[1].plot(tr, ref[c] * res[c][1], lw=0.3, label='ref %d' % c)
        ax[1].legend(fontsize=6); ax[1].set_xlabel('s')
        fig.savefig(plot, dpi=110)
    return 0


if __name__ == '__main__':
    a = sys.argv[1:]
    plot = None
    if '--plot' in a:
        i = a.index('--plot'); plot = a[i + 1]; del a[i:i + 2]
    sys.exit(main(a[0], a[1], plot))
