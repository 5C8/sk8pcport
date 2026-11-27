"""Writes every shipped AEMS module bank (.abk) to <out>, each with the little-endian image the converter
(port/converter/src/fmt_aud_aems.cpp) must produce (<name>.expected: every multi-byte field aems_check.py finds
byte-reversed, the S10A sample bank header's serialNumber / numSamples and its sample offset table byte-reversed,
the samples as shipped, ModuleBank::platform set to the 0x48 marker), for sk8aems_test. An independent check of
the converter: this walk is Python, the converter's is C++.

usage: python -I aems_expected.py <data root (holds data\\audio) | dir of .abk files> <out dir>
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import struct
import aems_check

PLATFORM_OFFSET = 8
HOST_ORDER_MARKER = 0x48


def expected(b):
    swaps, seen, info = aems_check.walk(b)
    e = bytearray(b)
    for o, w in swaps:
        e[o:o + w] = b[o:o + w][::-1]
    n = len(swaps)
    sb = struct.unpack_from('>i', b, 32)[0]     # sfxbankoffset
    if sb:
        ns = struct.unpack_from('>i', b, sb + 8)[0]
        for o, w in [(sb + 6, 2), (sb + 8, 4)] + [(sb + 12 + 4 * i, 4) for i in range(ns)]:
            e[o:o + w] = b[o:o + w][::-1]
            n += 1
    e[PLATFORM_OFFSET] = HOST_ORDER_MARKER
    return bytes(e), n


def main(root, out):
    os.makedirs(out, exist_ok=True)
    n = fields = 0
    with open(os.path.join(out, 'list.txt'), 'w') as lst:
        for name, get in aems_check.iter_abk(root):
            b = get()
            e, k = expected(b)
            fn = '%03d.abk' % n
            open(os.path.join(out, fn), 'wb').write(b)
            open(os.path.join(out, fn + '.expected'), 'wb').write(e)
            lst.write('%s\t%s\n' % (fn, name))
            n += 1
            fields += k
    print(n, 'banks,', fields, 'fields')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
