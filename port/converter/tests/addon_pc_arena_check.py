# Mirrors the AASkate add-on's PC read path (arenafunctions.cpp:2050-2160): Arena header (0x44),
# numDescriptors=4 descriptors + 4 used, numResources=5 target resources, manifest right after,
# types, external arenas (+3-word struct), subrefs, atoms, dictionary at dictStart x numEntries.
import struct, sys, os, collections
le = "<"
stats = collections.Counter(); bad = []
def check(path, d):
    u = lambda o: struct.unpack_from("<I", d, o)[0]
    if d[:4] != b"\x89RW4" or d[4:8] != b"w32\x00": return "magic/platform"
    if d[12] != 0: return "isBigEndian"
    off = 0x44
    desc = [struct.unpack_from("<II", d, off + 8*i) for i in range(4)]; off += 32
    used = [struct.unpack_from("<II", d, off + 8*i) for i in range(4)]; off += 32
    tres = [u(off + 4*i) for i in range(5)]; off += 20
    if off != 0x98 or u(0x34) != off: return "sections offset %x" % u(0x34)
    if u(off) != 0x10004: return "manifest type"
    n = u(off + 4); off += 12 + 4*n
    if u(off) != 0x10005: return "types section"
    nt = u(off + 4); types = [u(off + 12 + 4*i) for i in range(nt)]; off += 12 + 4*nt
    if u(off) != 0x10006: return "external arenas"
    ne = u(off + 4); off += 12 + 12 + 4*ne
    if u(off) != 0x10007: return "subrefs"
    off += 28
    if u(off) != 0x10008: return "atoms"
    dict_start, num_entries, num_used = u(0x30), u(0x20), u(0x24)
    if num_entries != num_used: stats["numEntries != numUsed (add-on reads numEntries)"] += 1
    if sum(s for s, a in desc) != len(d): return "descriptor sizes %d != file %d" % (sum(s for s, a in desc), len(d))
    res_start = [0, desc[0][0], desc[0][0] + desc[1][0], desc[0][0] + desc[1][0] + desc[2][0]]
    for i in range(num_entries):
        o = dict_start + 24*i
        ptr, reloc, size, align, ti, tid = struct.unpack_from("<6I", d, o)
        if tid == 0x10031: return "Xbox PHYSICAL type id in a PC arena"
        if ti >= nt or types[ti] != tid: return "type index"
        if tid == 0x10030:
            if res_start[1] + ptr + size > res_start[2]: return "disposable object outside class 1"
            stats["base resource blocks (0x10030)"] += 1
        elif not (0x10030 <= tid <= 0x1003F):
            if ptr + size > desc[0][0]: return "main object outside class 0"
    if 0x10031 in types: stats["0x10031 still listed in the Types section"] += 1
    stats["arenas"] += 1
    return None
root = sys.argv[1]
for dp, _, fs in os.walk(root):
    for f in fs:
        if f.lower().endswith(".rw4"):
            p = os.path.join(dp, f); r = check(p, open(p, "rb").read())
            if r: bad.append((p, r))
print(dict(stats)); print("failures", len(bad)); print(bad[:5])
