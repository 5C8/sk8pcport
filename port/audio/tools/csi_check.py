"""Structure walk of every Csis interface file (.csi, 'MOIR') of the data: the 40-byte SystemDesc, the function and
class descriptors (12 bytes: clients, name offset, crc + key) and the global variable descriptors (16 bytes: clients,
current value, name offset, crc + key), all big-endian, then the names. Checks that the tables and the names cover
the file exactly (every byte consumed), that every name offset points at a NUL-terminated printable name, and that
the run-time fields (clients, keys, pointers) are zero. This is the layout csis.cpp Csis::System::Subscribe reads
and the PC swap (csis.cpp, little-endian branch) converts.

usage: python -I csi_check.py <data root (holds data\\audio)>
"""
import sys, os, struct, glob


def check(b):
    if b[:4] != b'MOIR':
        return 'no MOIR'
    ver, platform, resolved = b[4], b[8], b[9]
    nf, nc, ng, crc = struct.unpack_from('>HHHh', b, 10)
    if any(b[20:40]):
        return 'run-time header fields not zero'
    p = 40
    names = []
    for i in range(nf + nc):
        clients, name, ck = struct.unpack_from('>IIi', b, p)
        if clients != 0 or (ck & 0xFFFF) != 0:
            return 'descriptor %d run-time fields not zero' % i
        names.append(name); p += 12
    for i in range(ng):
        clients, val, name, ck = struct.unpack_from('>IIIi', b, p)
        if clients != 0 or (ck & 0xFFFF) != 0:
            return 'global %d run-time fields not zero' % i
        names.append(name); p += 16
    end = p
    covered = set()
    for n in names:
        if n < end or n >= len(b):
            return 'name offset %d outside the name area' % n
        e = b.index(b'\0', n)
        s = b[n:e]
        if not s or any(c < 0x20 or c > 0x7E for c in s):
            return 'name at %d not printable' % n
        covered.add((n, e + 1))
    pos = end
    for n, e in sorted(covered):
        if n != pos:
            return 'gap or overlap in the names at %d (expected %d)' % (n, pos)
        pos = e
    tail = b[pos:]
    if any(tail) or len(tail) > 3:
        return 'trailing %d bytes after the names' % len(tail)
    return 'ok ver %d platform %d functions %d classes %d globals %d, %d bytes' % (ver, platform, nf, nc, ng, len(b))


def members(root, ext):
    """(label, bytes) of every loose file and BIG member (nested BIGs included) with the extension."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from xma_manifest import iter_blobs
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data')):
        if name.lower().endswith(ext):
            yield label + ':' + name, get()


def main(root):
    bad = n = 0
    for label, b in members(root, '.csi'):
        r = check(b)
        bad += not r.startswith('ok'); n += 1
        print(label, r)
    print('%d files, %d bad' % (n, bad))


if __name__ == '__main__':
    main(sys.argv[1])
