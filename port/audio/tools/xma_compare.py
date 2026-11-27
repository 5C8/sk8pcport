"""Compares sk8xma decodes (WAVs written by `sk8xma_census --wav`) against FFmpeg 8's own xma2 decoder (PyAV,
eaxma_ref.py) for a set of sounds of the manifest: length of each, SNR over the common length, max difference.

usage: python -I xma_compare.py <manifest.tsv> <wav dir> <out.tsv> [ids...]   (default: every WAV in the dir)
"""
import sys, os, struct
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eaxma_ref


def read_wav_f32(path):
    b = open(path, 'rb').read()
    p = 12; ch = 1
    while p + 8 <= len(b):
        tag = b[p:p + 4]; n = struct.unpack_from('<I', b, p + 4)[0]
        if tag == b'fmt ':
            ch = struct.unpack_from('<H', b, p + 10)[0]
        elif tag == b'data':
            a = np.frombuffer(b, np.float32, n // 4, p + 8)
            return a.reshape(-1, ch).T
        p += 8 + n + (n & 1)
    return None


def main(manifest, wavdir, out, ids):
    rows = {}
    for line in open(manifest, encoding='utf-8').read().splitlines()[1:]:
        c = line.split('\t')
        rows[int(c[0])] = dict(label=c[1], name=c[2], kind=c[3], ch=int(c[4]), rate=int(c[5]), samples=int(c[6]),
                               file=c[7], offset=int(c[8]))
    if not ids:
        ids = sorted(int(f[:-4]) for f in os.listdir(wavdir) if f.endswith('.wav'))
    res = []
    for i in ids:
        r = rows[i]
        ours = read_wav_f32(os.path.join(wavdir, '%d.wav' % i))
        with open(r['file'], 'rb') as f:
            f.seek(r['offset'])
            data = f.read(max(1 << 16, r['samples'] * r['ch'] + (1 << 20)))
        ref, info = eaxma_ref.decode_eaxma(data, 0, r['ch'], r['rate'], r['samples'], skip=0)
        ref_len = info['decoded']
        n = min(ours.shape[1], ref.shape[1])
        a = ours[:, :n].astype(np.float64); b = ref[:, :n].astype(np.float64)
        err = a - b
        snr = 10 * np.log10((b ** 2).sum() / max((err ** 2).sum(), 1e-30)) if n else 0
        mx = float(np.abs(err).max()) if n else 0
        ref_errors = sum(len(e) for e in info['errors'])
        res.append((i, r['kind'], r['ch'], r['rate'], r['samples'], ours.shape[1], ref_len, n, snr, mx, ref_errors,
                    r['label'], r['name']))
        print('%6d %-7s ch%d hdr %8d ours %8d ref %8d  snr %6.1f dB  maxdiff %.2e  ref_err %d  %s' %
              (i, r['kind'], r['ch'], r['samples'], ours.shape[1], ref_len, snr, mx, ref_errors, r['name']))
    with open(out, 'w', encoding='utf-8') as f:
        f.write('id\tkind\tch\trate\tsamples\tours\tref\tcompared\tsnr_db\tmax_diff\tref_packet_errors\tlabel\tname\n')
        for r in res:
            f.write('%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%.2f\t%.3g\t%d\t%s\t%s\n' % r)
    snrs = np.array([r[8] for r in res])
    print('%d sounds: SNR min %.1f / median %.1f dB; length = header for %d of ours, %d of ref' %
          (len(res), snrs.min(), np.median(snrs), sum(r[5] == r[4] for r in res), sum(r[6] == r[4] for r in res)))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3], [int(x) for x in sys.argv[4:]])
