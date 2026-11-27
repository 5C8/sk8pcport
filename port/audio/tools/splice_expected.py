"""Writes every shipped splicer bank (.bnk) to <out> with the little-endian image the converter must write
(port/converter/src/fmt_aud_misc.cpp; <name>.expected: every multi-byte field splice_check.py walks byte-reversed,
the first splice's pSampleRefList set to the converted marker 1) and, with --convert, the converter's own output
(<name>.converted, sk8convert fmt-convert), for sk8splice_test.

usage: python -I splice_expected.py <data root> <out dir> [--convert <sk8convert.exe>]
"""
import sys, os, struct, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import splice_check


def main(root, out, conv=None):
    os.makedirs(out, exist_ok=True)
    lst = open(os.path.join(out, 'list.txt'), 'w')
    n = 0
    for label, name, b in splice_check.iter_banks(root):
        ns, refs, nsamp, words, probs = splice_check.walk(b)
        assert not probs, (name, probs)
        e = bytearray(b)
        for o, w in words:
            e[o:o + w] = e[o:o + w][::-1]
        if ns:
            e[8 + 16:8 + 20] = struct.pack('<I', 1)
        fn = '%02d_%s' % (n, name)
        open(os.path.join(out, fn), 'wb').write(b)
        open(os.path.join(out, fn + '.expected'), 'wb').write(bytes(e))
        if conv:
            subprocess.run([conv, 'fmt-convert', os.path.join(out, fn), os.path.join(out, fn + '.converted')],
                           check=True, stdout=subprocess.DEVNULL)
        lst.write(fn + '\n')
        n += 1
    print(n, 'banks')


if __name__ == '__main__':
    a = sys.argv[1:]
    conv = None
    if '--convert' in a:
        i = a.index('--convert')
        conv = a[i + 1]
        del a[i:i + 2]
    main(a[0], a[1], conv)
