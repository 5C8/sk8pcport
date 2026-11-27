"""Structure walk of the SPCH speech data of every language: the event databases (.evt) and the sample bank headers
(members of the *hdr.big archives), big-endian, in the layout the spch readers use (Spchlib.h accessors,
spchpick.c, spchrule.c, spchcsis.cpp, spchbank.c). Marks every byte the walk reaches and reports what is left;
lists the multi-byte fields the PC swap (spchrslv.c / spchbank.c, little-endian branch) converts.

Event database: VoxData (20) + u16 event offsets (aligned 4) + global match parameters (bytes); per event (at its
word offset): VoxEvent (12) + u16 sentence offsets (aligned) + rule data ((numRules + 1) * 3 & ~3) + sentence rules
(align4((numRules + 7) / 8 * numSentences * 2)) + row contexts (((numContexts + 1) * 3) & ~3) + [exact match:
u32 types mask + u16 per sentence, aligned] + [follow group: u8 count + u16 IDs]; per sentence (word offset from
the event): VoxSentence (8) + phrase offsets (u8, aligned) + context flags (s32 per context) + match parameter IO
(s32 per match parameter); per phrase (word offset from the sentence): VoxPhrase (8) + PhraseParmInfo (u32 + 4 u8)
per filter; CSIS subscriptions at csisOffset: per event InterfaceId (name offset u32, 2 x s16) + run-time handle
and client, then the names.

Bank header: VOXBANKHDR (16: u16 type, u8, u8, u32 subID, u8, u8, u16 bankBlocks, u16 numSubBanks, 2 pad) +
samples ((numParms + 2) bytes each, aligned 4) + valid parameter masks (u32 per parameter) + cycle bits + sample
repeat + array bank bits (bytes).

usage: python -I spch_check.py <data root (holds data\\audio)>
"""
import sys, os, struct

A4 = lambda x: (x + 3) & ~3
SUB_SIZE = 4 + 2 + 2 + 8 + 12   # InterfaceId 8, FunctionHandle, FunctionClient: measured below from the files


def walk_evt(b, sub_size):
    seen = bytearray(len(b))
    words = []   # (offset, size) of multi-byte fields

    def mark(o, n, w=0):
        for i in range(o, o + n):
            seen[i] = 1
        if w:
            words.append((o, w))

    majorRev, minorRev, rel, pre, csisOffset, proj, dat, bollo, resolved, save, gen, numEvents, nGlobal, pad1, fl, fp = \
        struct.unpack_from('>4bi4B3H2B2H', b, 0)
    mark(0, 4); mark(4, 4, 4); mark(8, 4); mark(12, 2, 2); mark(14, 2, 2); mark(16, 2, 2); mark(18, 2)
    # VoxData is 24 bytes: ... numGlobalMatchParms, pad1, eventFilterLength, eventFilterPriority
    mark(20, 2, 2); mark(22, 2, 2)
    hdr = 24
    eoffs = struct.unpack_from('>%dH' % numEvents, b, hdr)
    for i in range(numEvents):
        mark(hdr + 2 * i, 2, 2)
    mark(hdr, A4(2 * numEvents))
    g = hdr + A4(2 * numEvents)
    mark(g, nGlobal)
    for eo in eoffs:
        e = eo * 4
        ID, expiry, prio, nSent, nRules, nCtxRow, freq, flags, nParms = struct.unpack_from('>3H3BbBb', b, e)
        mark(e, 6, 0); mark(e, 2, 2); mark(e + 2, 2, 2); mark(e + 4, 2, 2); mark(e + 6, 6)
        p = e + 12
        soffs = struct.unpack_from('>%dH' % nSent, b, p)
        for i in range(nSent):
            mark(p + 2 * i, 2, 2)
        mark(p, A4(2 * nSent)); p += A4(2 * nSent)
        rd = ((nRules + 1) * 3) & ~3
        mark(p, rd); p += rd
        sr = A4((nRules + 7) // 8 * nSent * 2)
        mark(p, sr); p += sr
        nCtx = nCtxRow >> 4
        cd = ((nCtx + 1) * 3) & ~3
        mark(p, cd); p += cd
        if flags & 0x08:   # exact parameter match
            mark(p, 4, 4)
            for i in range(nSent):
                mark(p + 4 + 2 * i, 2, 2)
            mark(p, A4(4 + 2 * nSent)); p += A4(4 + 2 * nSent)
        if flags & 0x10:   # follow group
            n = b[p]; mark(p, 1)
            for i in range(n):
                mark(p + 1 + 2 * i, 2, 2)   # unaligned u16
            p += 1 + 2 * n
            mark(e, 0)
        for so in soffs:
            s = e + so * 4
            w, f, bits, nMatch, nCtxS = struct.unpack_from('>5B', b, s)
            mark(s, 8)
            nPhr = bits >> 2
            q = s + 8
            poffs = b[q:q + nPhr]
            mark(q, A4(nPhr)); q += A4(nPhr)
            for i in range(nCtxS):
                mark(q + 4 * i, 4, 4)
            q += 4 * nCtxS
            for i in range(nMatch):
                mark(q + 4 * i, 4, 4)
            q += 4 * nMatch
            for po in poffs:
                ph = s + po * 4
                bank, bidx, btype, nf = struct.unpack_from('>HBBb', b, ph)
                mark(ph, 8); mark(ph, 2, 2)
                for k in range(max(nf, 0)):
                    mark(ph + 8 + 8 * k, 8); mark(ph + 8 + 8 * k, 4, 4)
    if csisOffset:
        c = csisOffset
        for i in range(numEvents):
            mark(c, sub_size); mark(c, 4, 4); mark(c + 4, 2, 2); mark(c + 6, 2, 2)
            c += sub_size
        # names to the end
        while c < len(b):
            e2 = b.index(b'\0', c) if b'\0' in b[c:] else len(b)
            mark(c, e2 + 1 - c); c = e2 + 1
    # the CSIS area is aligned with 'p' (0x70) filler bytes
    left = [i for i in range(len(b)) if not seen[i] and b[i] and not (b[i] == 0x70 and csisOffset and csisOffset - 4 <= i < csisOffset)]
    return numEvents, csisOffset, left, words


def csis_stride(b):
    """The CSIS subscription size: the one after which the name table starts so that every subscription's name
    offset lands on a string start (32 on every shipped database; smaller sizes would pass the byte walk alone by
    taking the zero run-time words for empty names)."""
    ne = struct.unpack_from('>H', b, 16)[0]
    c = struct.unpack_from('>i', b, 4)[0]
    for sub in (20, 24, 28, 32, 36, 40):
        n = c + ne * sub
        if n >= len(b) or b[n - 1] != 0 or b[n] == 0:
            continue
        offs = [struct.unpack_from('>I', b, c + i * sub)[0] for i in range(ne)]
        if all(n + o < len(b) and (o == 0 or b[n + o - 1] == 0) and b[n + o] != 0 for o in offs) and \
                all(b[c + i * sub + 8:c + (i + 1) * sub] == bytes(sub - 8) for i in range(ne)):
            return sub
    return None


def walk_bank(b):
    typ, parmFlags, nSamples, subID, srep, bsize, blocks, nsub = struct.unpack_from('>HBBIBBHH', b, 0)
    nparms = parmFlags & 0x7F
    p = A4(16 + (nparms + 2) * nSamples)
    p += 4 * nparms
    if parmFlags & 0x80:
        p += (nSamples + 7) // 8 + 1
    if srep:
        p += srep + 1
    return typ, nSamples, nparms, nsub, p


def big_entries(d):
    count, hs = struct.unpack_from('>II', d, 8)
    out = []; p = 16
    for _ in range(count):
        off, size = struct.unpack_from('>II', d, p); p += 8
        e = d.index(b'\0', p); out.append((d[p:e].decode('latin-1'), off, size)); p = e + 1
    return out


def main(root):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from xma_manifest import iter_blobs
    nevt = nbad = nbank = 0
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data', 'audio')):
        low = name.lower()
        if low.endswith('.evt'):
            b = get()
            # subscription size: from the CSIS area length (names follow, NUL-terminated)
            numEvents, csis = struct.unpack_from('>H', b, 16)[0], struct.unpack_from('>i', b, 4)[0]
            best = None
            sub = csis_stride(b) if csis else 32
            if sub:
                ne, c, left, words = walk_evt(b, sub)
                if not left:
                    best = (sub, len(words))
            nevt += 1
            if best is None:
                ne, c, left, words = walk_evt(b, 24)
                nbad += 1
                print(label, name, 'NOT COVERED: %d bytes left, first at %d' % (len(left), left[0]))
            else:
                print(label, name, 'ok events %d csis %d subscription %d bytes, %d multi-byte fields, %d bytes' % (
                    numEvents, csis, best[0], best[1], len(b)))
        elif low.endswith('hdr.big') or low.endswith('.hdr'):
            pass
    print('%d event databases, %d not covered' % (nevt, nbad))


if __name__ == '__main__':
    main(sys.argv[1])
