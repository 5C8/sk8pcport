"""Writes every shipped SPCH event database (.evt), speech bank header (.hdr), speech stream header (.sth) and
subtitle table (.hla) to <out>, each with the little-endian image the converter must write (<name>.expected: every
multi-byte field spch_check.py finds byte-reversed, the converted-data marker set in .evt / .hdr; .sth: each
12-byte entry's stream offset reversed, the SNR header kept; .hla: every word reversed), and, with --convert, the
converter's own output (<name>.converted, sk8convert fmt-convert), for sk8spch_test.

usage: python -I spch_expected.py <data root> <out dir> [--convert <sk8convert.exe>]
"""
import sys, os, struct, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xma_manifest import iter_blobs
import spch_check


def rev(b, o, n):
    b[o:o + n] = b[o:o + n][::-1]


def expected(kind, b):
    e = bytearray(b)
    if kind == 'evt':
        ne, c, left, words = spch_check.walk_evt(b, spch_check.csis_stride(b) or 32)
        assert not left
        for o, w in words:
            rev(e, o, w)
        e[19] = 0x48
    elif kind == 'hdr':
        typ, ns, np_, nsub, end = spch_check.walk_bank(b)
        for o, w in ((0, 2), (4, 4), (10, 2), (12, 2)):
            rev(e, o, w)
        vm = spch_check.A4(16 + (np_ + 2) * ns)
        for k in range(np_):
            rev(e, vm + 4 * k, 4)
        e[15] = 0x48
    elif kind == 'sth':
        assert len(b) % 12 == 0
        for o in range(0, len(b), 12):
            rev(e, o, 4)
    else:   # hla
        count = struct.unpack_from('>I', b, 0)[0]
        assert len(b) == 4 + 4 * count
        for o in range(0, len(b), 4):
            rev(e, o, 4)
    return bytes(e)


def main(root, out, conv=None):
    os.makedirs(out, exist_ok=True)
    n = 0
    lst = open(os.path.join(out, 'list.txt'), 'w')
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data', 'audio')):
        kind = os.path.splitext(name.lower())[1][1:]
        if kind not in ('evt', 'hdr', 'sth', 'hla'):
            continue
        b = get()
        fn = '%05d.%s' % (n, kind)
        open(os.path.join(out, fn), 'wb').write(b)
        open(os.path.join(out, fn + '.expected'), 'wb').write(expected(kind, b))
        if conv:
            subprocess.run([conv, 'fmt-convert', os.path.join(out, fn), os.path.join(out, fn + '.converted')],
                           check=True, stdout=subprocess.DEVNULL)
        # the group (archive or file) keeps the banks of one speech set apart: SPCH_AddBank keeps one table
        lst.write('%s %s\n' % (fn, label.replace(' ', '_')))
        n += 1
    print(n, 'files')


if __name__ == '__main__':
    a = sys.argv[1:]
    conv = None
    if '--convert' in a:
        i = a.index('--convert')
        conv = a[i + 1]
        del a[i:i + 2]
    main(a[0], a[1], conv)
