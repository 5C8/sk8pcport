"""Inputs of sk8audio_path_test (port/audio/test): a music track, a bank sound and a speech line, as the game
hands them to rwaudiocore's SndPlayer1 (sample header in RAM, sample data streamed from the shipped file at an
offset, or the whole RAM sample of a bank).

usage: python -I make_audio_test_cases.py <data root (holds data\\audio)> <out dir>
writes <out>/cases.tsv: name  kind  channels  rate  samples  header_file  ram_file  stream_path  stream_offset
(stream_path is a game path, d:\\data\\...; header / RAM blobs are files in <out>)
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from eaaudio import parse_snr, walk_chunks


def big_entries(d):
    count, hs = struct.unpack_from('>II', d, 8)
    out = {}; p = 16
    for _ in range(count):
        off, size = struct.unpack_from('>II', d, p); p += 8
        e = d.index(b'\0', p); out[d[p:e].decode('latin-1')] = (off, size); p = e + 1
    return out


def main(root, out):
    os.makedirs(out, exist_ok=True)
    audio = os.path.join(root, 'data', 'audio')
    rows = []

    # music: Ipod_Stream.mus entry 1169 (stereo, 48 kHz, 17.6 s; docs/audio_video_plan.md), streamed
    mus = os.path.join(audio, 'music', 'Ipod_Stream.mus')
    with open(mus, 'rb') as f:
        hdr = f.read(40)
        nent = struct.unpack_from('<i', hdr, 4)[0]
        ents = f.read(28 * nent)
        k = 1169
        chk, idx, sub, snro, snso, snrb, snsb, gs = struct.unpack_from('>IHHIIIII', ents, 28 * k)
        f.seek(snro << 4); hb = f.read(64)
    h = parse_snr(hb)
    open(os.path.join(out, 'music.snr'), 'wb').write(hb[:h['hdrsize']])
    rows.append(('music', 'stream', h, 'music.snr', '', r'd:\data\audio\music\Ipod_Stream.mus', snso << 7))

    # bank: emitters.big Church_Bells.abk sample 0 (stereo, 48 kHz, 19.8 s, RAM)
    eb = open(os.path.join(audio, 'emitters.big'), 'rb').read()
    off, size = big_entries(eb)['Church_Bells.abk']
    abk = eb[off:off + size]
    i = abk.find(b'S10A')
    so = struct.unpack_from('>I', abk, i + 12)[0]
    h = parse_snr(abk, i + so)
    n, s, nb, ok, xok, tb = walk_chunks(abk, i + so + h['hdrsize'], h['codec'], h['channels'], target=h['numsamples'])
    open(os.path.join(out, 'bank.ram'), 'wb').write(abk[i + so:i + so + h['hdrsize'] + nb])
    rows.append(('bank', 'ram', h, '', 'bank.ram', '', 0))

    # speech: the first line of the first bank of english\maincastspeech.big (.sth in maincaststh.big, data in
    # the bank's .dat), streamed from the speech archive
    spb = os.path.join(audio, 'english', 'maincastspeech.big')
    sd = open(spb, 'rb').read()
    top = big_entries(sd)
    sthbig_off, sthbig_size = top['maincaststh.big']
    sthbig = sd[sthbig_off:sthbig_off + sthbig_size]
    sth_name, (so2, ss2) = sorted(big_entries(sthbig).items(), key=lambda kv: kv[1][0])[0]
    sth = sthbig[so2:so2 + ss2]
    entry = 3
    p = 0
    for _ in range(entry):
        hh = parse_snr(sth, p + 4); p += 4 + hh['hdrsize']
    data_off = struct.unpack_from('>I', sth, p)[0]
    h = parse_snr(sth, p + 4)
    open(os.path.join(out, 'speech.snr'), 'wb').write(sth[p + 4:p + 4 + h['hdrsize']])
    dat = sth_name[:-4] + '.dat'
    dat_off = top[dat][0]
    rows.append(('speech', 'stream', h, 'speech.snr', '', r'd:\data\audio\english\maincastspeech.big', dat_off + data_off))

    with open(os.path.join(out, 'cases.tsv'), 'w') as f:
        for name, kind, h, hf, rf, sp, so in rows:
            f.write('\t'.join(str(x) for x in (name, kind, h['channels'], h['rate'], h['numsamples'], hf, rf, sp, so)) + '\n')
            print(name, kind, h['channels'], h['rate'], h['numsamples'], '%.2f s' % (h['numsamples'] / h['rate']), sp, so)

    # AEMS (sk8audio_path_test --aems): the SK8_AEMS_FE interface file and three of its module banks as shipped,
    # each played as audiosystem.cpp does: PlayFrontEndSample / PlayHudSample (id, volume, pitch, azimuth),
    # released right away (a local wrapper), and the held Play_Loading_Screen loop (created at volume 0 and faded
    # in by UpdateLoadScreen: here at the faded-in 0x7FFF)
    fe = open(os.path.join(audio, 'fe.big'), 'rb').read()
    fe_ents = big_entries(fe)
    for member in ('SK8_AEMS_FE.csi', 'FE.abk', 'HUD.abk', 'Loading_Screens.abk'):
        off, size = fe_ents[member]
        open(os.path.join(out, member), 'wb').write(fe[off:off + size])
    aems = [
        # name, bank, interface file, class, system CRC, interface CRC, hold, seconds, member data
        ('fe_sample0', 'FE.abk', 'SK8_AEMS_FE.csi', 'PlayFrontEndSample', 3263, 7741, 0, 3, (0, 0x7FFF, 4096, 0)),
        ('fe_sample5_pitch', 'FE.abk', 'SK8_AEMS_FE.csi', 'PlayFrontEndSample', 3263, 7741, 0, 3, (5, 0x4000, 6144, 0)),
        ('hud_sample2', 'HUD.abk', 'SK8_AEMS_FE.csi', 'PlayHudSample', 3263, 5587, 0, 3, (2, 0x7FFF, 4096, 0)),
        ('loading_loop', 'Loading_Screens.abk', 'SK8_AEMS_FE.csi', 'Play_Loading_Screen', 3263, 21868, 1, 8, (0, 0x7FFF, 4096, 0x7FFF)),
    ]
    with open(os.path.join(out, 'aems_cases.tsv'), 'w') as f:
        for name, bank, csi, cls, sc, ic, hold, sec, params in aems:
            f.write('\t'.join(str(x) for x in (name, bank, csi, cls, sc, ic, hold, sec) + params) + '\n')
            print('aems', name, bank, cls, params)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
