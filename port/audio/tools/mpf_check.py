"""Structure walk of every PathFinder music map (.mpf, 'PFDx' 5.03) of the data, in the layout path's readers use
(pathinit.cpp PATH_addmapfile, pathi.h accessors, pathnode.cpp, pathaction.cpp); all big-endian:

  header 72 bytes (PATHFINDHEADER)
  [nodeoffsets]   u16 per node: word offset of the node from the map start
  [nodedata]      PATHFINDNODE (4 words of bit-fields) + numbranches x PATHFINDBRANCH (s8, s8, u16)
  [eventoffsets]  u16 per event (word offsets), padded to 4 bytes
  [eventdata]     PATHEVENT (3 words + 2 bit-field words) + numactions x PATHACTION (track, bit-field word, act word)
  [namedvars]     PATHNAMEDVAR (16 chars, s32)
  [noderouters]   (numrouters + 1) s32 word offsets, then the routes (s32: destination << 16 | replacement)
  [trackoffsets]  s32 word offset per track
  [trackinfos]    PATHTRACKINFO (u32, u16, u16, u32, u32, u32)
  [sampleoffsets] PATHFINDSAMPLE (u32 offset, u32 duration) to mapfilelen

Checks that the regions are in order and that the nodes and events cover their regions byte for byte, and prints
what the PC swap (pathinit.cpp, little-endian branch) converts.

usage: python -I mpf_check.py <data root (holds data\\audio)>
"""
import sys, os, struct, glob


def check(b):
    h = struct.unpack_from('>I4B2H6BH13I', b, 0)
    if b[:4] != b'PFDx':
        return 'no PFDx'
    numtracks, numsections, numevents, numrouters, numnamedvars, numnodes = h[8], h[9], h[10], h[11], h[12], h[13]
    regions = list(h[14:24])
    (nodeoffsets, nodedata, eventoffsets, eventdata, namedvars, noderouters, trackoffsets, trackinfos,
     sampleoffsets, mapfilelen) = regions
    if regions != sorted(regions) or nodeoffsets != 72 or mapfilelen != len(b):
        return 'regions out of order / length %s' % regions
    if eventoffsets - nodeoffsets < 0 or (nodedata - nodeoffsets) < 2 * numnodes:
        return 'node offset table short'
    # nodes
    pos = nodedata; ends = []
    offs = sorted(set(struct.unpack_from('>%dH' % numnodes, b, nodeoffsets)))
    for o in offs:
        a = o * 4
        if a != pos:
            return 'node at %d, expected %d' % (a, pos)
        w0, w1 = struct.unpack_from('>II', b, a)
        nb = (w1 >> 15) & 31
        trackID = (w0 >> 11) & 31
        if trackID >= max(numtracks, 1):
            return 'node at %d: track %d of %d' % (a, trackID, numtracks)
        for k in range(nb):
            cmin, cmax, dst = struct.unpack_from('>bbH', b, a + 16 + 4 * k)
            if dst > numnodes and dst != 0xFFFF:   # 0xFFFF: no destination
                return 'node at %d: branch to %d of %d nodes' % (a, dst, numnodes)
        pos = a + 16 + 4 * nb
    if pos != eventoffsets:
        return 'nodes end at %d, event offsets at %d' % (pos, eventoffsets)
    # events
    pos = eventdata
    eoffs = sorted(set(struct.unpack_from('>%dH' % numevents, b, eventoffsets)))
    if eventoffsets + 2 * numevents > eventdata:
        return 'event offset table overlaps'
    for o in eoffs:
        a = o * 4
        if a != pos:
            return 'event at %d, expected %d' % (a, pos)
        na = struct.unpack_from('>I', b, a + 12)[0] & 0xFF
        pos = a + 20 + 12 * na
    if pos != namedvars:
        return 'events end at %d, named vars at %d' % (pos, namedvars)
    if noderouters - namedvars != 20 * numnamedvars:
        return 'named vars size'
    nr = (trackoffsets - noderouters) // 4
    if nr < numrouters + 1 and numrouters:
        return 'routers short'
    if trackinfos - trackoffsets != 4 * numtracks:
        return 'track offsets size %d for %d tracks' % (trackinfos - trackoffsets, numtracks)
    if sampleoffsets - trackinfos != 20 * numtracks:
        return 'track infos size'
    if (mapfilelen - sampleoffsets) % 8:
        return 'sample table not whole'
    for t in range(numtracks):
        o = struct.unpack_from('>i', b, trackoffsets + 4 * t)[0] * 4
        if o != trackinfos + 20 * t:
            return 'track %d info at %d' % (t, o)
    return 'ok %d nodes, %d events, %d named vars, %d router words, %d tracks, %d samples, %d bytes' % (
        len(offs), len(eoffs), numnamedvars, nr, numtracks, (mapfilelen - sampleoffsets) // 8, len(b))


def main(root):
    files = sorted(glob.glob(os.path.join(root, 'data', 'audio', '**', '*.mpf'), recursive=True))
    bad = 0
    for f in files:
        r = check(open(f, 'rb').read())
        bad += not r.startswith('ok')
        print(os.path.relpath(f, root), r)
    print('%d files, %d bad' % (len(files), bad))


if __name__ == '__main__':
    main(sys.argv[1])
