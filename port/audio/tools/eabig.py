"""Minimal BIGF/BIG4 reader (read-only) for the audio census. Members are returned raw;
RefPack-compressed members (10 FB / 90 FB header) are flagged, not decompressed."""
import struct, os

def read_big(path):
    with open(path, 'rb') as f:
        hdr = f.read(16)
        magic = hdr[:4]
        if magic not in (b'BIG4', b'BIGF', b'BIG '):
            return None
        count, hsize = struct.unpack('>II', hdr[8:16])
        f.seek(0)
        toc = f.read(hsize if hsize > 16 else 1 << 20)
    out = []
    p = 16
    for _ in range(count):
        off, size = struct.unpack('>II', toc[p:p + 8]); p += 8
        e = toc.index(b'\0', p)
        name = toc[p:e].decode('latin-1'); p = e + 1
        out.append((name, off, size))
    return out

def member_bytes(path, off, size, limit=None):
    with open(path, 'rb') as f:
        f.seek(off)
        return f.read(size if limit is None else min(size, limit))

def is_refpack(b):
    return len(b) >= 2 and (b[0] & 0x3E) == 0x10 and b[1] == 0xFB

def walk(root):
    for dp, dn, fn in os.walk(root):
        dn.sort()
        for n in sorted(fn):
            yield os.path.join(dp, n)
