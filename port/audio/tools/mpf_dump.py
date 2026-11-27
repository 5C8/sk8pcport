"""The sk8mpf_test dump of a PathFinder map, decoded straight from the big-endian file with the console's bit-field
layout (fields from the most significant bit of each 32-bit word, in declaration order of pathi.h).

usage: python -I mpf_dump.py <map.mpf>  > dump.txt
"""
import sys, struct


def fields(word, widths):
    """Splits a word MSB-first into fields of the given widths; a negative width is a signed field."""
    out = []; pos = 32
    for w in widths:
        n = abs(w); pos -= n
        v = (word >> pos) & ((1 << n) - 1)
        if w < 0 and v >= 1 << (n - 1):
            v -= 1 << n
        out.append(v)
    return out


def main(path):
    b = open(path, 'rb').read()
    h = struct.unpack_from('>I4B2H6BH13I', b, 0)
    save, gen = h[5], h[6]
    numtracks, numevents, numnodes = h[8], h[10], h[13]
    nodeoffsets, nodedata, eventoffsets, eventdata = h[14:18]
    print('header %u %u %u %u nodes %u events %u tracks %u' % (save, gen, nodeoffsets, h[23], numnodes, numevents, numtracks))
    noffs = struct.unpack_from('>%dH' % numnodes, b, nodeoffsets)
    for i, o in enumerate(noffs):
        a = o * 4
        w0, w1, w2, w3 = struct.unpack_from('>4I', b, a)
        index, trackID, sectionID, repeat = fields(w0, [-16, 5, 6, -5])
        routerID, nb, controller, beats, bars = fields(w1, [12, 5, 3, 4, 8])
        partID, se, so, notes, synch, cb = fields(w2, [16, 4, 4, 4, 2, 1])
        ev, cs = fields(w3, [24, 4])
        fs, pb = fields(w3, [1, 1])
        print('node %u: %d %u %u %d | %u %u %u %u %u | %u %u %u %u %u %u | ev %u cs %u fs %u pb %u' % (
            i, index, trackID, sectionID, repeat, routerID, nb, controller, beats, bars, partID, se, so, notes, synch, cb,
            ev, cs, fs, pb))
        for k in range(nb):
            cmin, cmax, dst = struct.unpack_from('>bbH', b, a + 16 + 4 * k)
            print('  branch %d %d %u' % (cmin, cmax, dst))
    eoffs = struct.unpack_from('>%dH' % numevents, b, eventoffsets)
    for i, o in enumerate(eoffs):
        a = o * 4
        q, x, l, w3, w4 = struct.unpack_from('>5I', b, a)
        eid, na = fields(w3, [24, 8])
        cur, voices, prio, bump, filt, proj = fields(w4, [8, 4, -4, 1, 1, -3])
        print('event %u: %u %u %u %d %u %u %d' % (i, eid, na, voices, prio, bump, cur, proj))
        for k in range(na):
            track, w, act = struct.unpack_from('>iII', b, a + 20 + 12 * k)
            sec, typ, done, lv, rv, assess, comp, indent = fields(w, [-8, 7, 1, 2, 2, 3, 3, 3])
            tovol, fid, flip, ms = fields(act, [8, -7, 1, 16])
            node, ofs, imm = fields(act, [-16, -8, -1])
            wms, low = fields(act, [-16, -16])
            print('  action %d %d %u %u %u %u %u %u %u | fade %u %d %u %u | branch %d %d %d | wait %d %d' % (
                track, sec, typ, done, lv, rv, assess, comp, indent, tovol, fid, flip, ms, node, ofs, imm, wms, low))


if __name__ == '__main__':
    main(sys.argv[1])
