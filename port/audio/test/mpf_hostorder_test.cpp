// sk8mpf_test: reads a converted PathFinder map (.mpf, written little-endian by the converter,
// port/converter/src/fmt_aud_path.cpp) as the PC game does (no swap) and dumps every node, branch, event and action
// through the host-order bit-field structs of pathi.h. mpf_dump.py writes the same dump straight from the shipped
// big-endian file; the two must be identical (bit positions of every field).
//   sk8mpf_test <converted map.mpf>  > dump.txt
// --mus: checks a converted music stream header (.mus) against the shipped one: every PATHNODEOFFSETS entry read
// natively (as pathrwaudiocore.cpp's FindSampleOffsets lookups do) equals a big-endian read of the shipped entry,
// both lookups find every entry, and the header checksum read natively (pathtrack.cpp PATHI_verifymusfile) equals
// one of the converted map's PATHTRACKINFO::muschecksum words.
//   sk8mpf_test --mus <shipped.mus> <converted.mus> <converted map.mpf>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "path/path.h"
// pathi.h defines a few functions (the library has them too): renamed here.
#define PATHI_getnode mpftest_getnode
#define PATHI_getevent mpftest_getevent
#define PATHI_gettrackinfo mpftest_gettrackinfo
#define PATHI_getchannelset mpftest_getchannelset
#define PATHI_readyfornewrequest mpftest_readyfornewrequest
#include "source/cmn/pathi.h"
#undef PATHI_getnode
#undef PATHI_getevent
#undef PATHI_gettrackinfo
#undef PATHI_getchannelset
#undef PATHI_readyfornewrequest

static const int kMapFileID = 'PFDx';   // pathinit.cpp

static std::vector<char> ReadHead(const char *path, size_t n)
{
    std::vector<char> m(n);
    FILE *f = fopen(path, "rb");
    if (!f)
        return std::vector<char>();
    m.resize(fread(m.data(), 1, m.size(), f));
    fclose(f);
    return m;
}

static unsigned BE32(const char *p)
{
    const unsigned char *b = (const unsigned char *)p;
    return (unsigned)b[0] << 24 | (unsigned)b[1] << 16 | (unsigned)b[2] << 8 | b[3];
}

static int MusCheck(const char *shipped, const char *converted, const char *map)
{
    std::vector<char> be = ReadHead(shipped, 1 << 20), le = ReadHead(converted, 1 << 20), m = ReadHead(map, 1 << 20);
    if (be.empty() || le.size() != be.size() || m.empty())
        return 2;
    int bad = 0, n = 0;
    PATHNODEOFFSETS *entries = (PATHNODEOFFSETS *)(le.data() + sizeof(PATHMUSHEADER));
    for (;; ++n)
    {
        const char *b = be.data() + sizeof(PATHMUSHEADER) + 28 * n;
        const PATHNODEOFFSETS &e = entries[n];
        if (e.nodechecksum != BE32(b) || e.index != (unsigned short)(BE32(b + 4) >> 16) ||
            e.subindex != (unsigned short)BE32(b + 4) || e.snroffset != BE32(b + 8) || e.snsoffset != BE32(b + 12) ||
            e.snrbytes != BE32(b + 16) || e.snsbytes != BE32(b + 20))
        {
            if (bad++ < 10)
                printf("entry %d differs\n", n);
        }
        if (e.snsoffset == 0)
            break;
    }
    // the two lookups (pathrwaudiocore.cpp, native reads as on the console)
    for (int k = 0; k < n; ++k)
    {
        int entry = 0;
        while (entries[k].index != entries[entry].index || entries[k].subindex != entries[entry].subindex)
            ++entry;
        PATHNODEOFFSETS *p = entries;
        const int offset = (int)entries[k].snsoffset;
        for (;; ++p)
        {
            if (p->snsoffset == 0 || offset <= (int)p->snsoffset)
            {
                if (p->snsoffset != 0 || offset <= (int)p->snroffset)
                    break;
            }
        }
        if (entry != k || p != entries + k)
        {
            if (bad++ < 10)
                printf("lookup of entry %d finds %d / %d\n", k, entry, (int)(p - entries));
        }
    }
    const unsigned filechecksum = ((PATHMUSHEADER *)le.data())->checksum;
    PATHFINDHEADER *h = (PATHFINDHEADER *)m.data();
    bool found = false;
    for (unsigned t = 0; t < h->numtracks; ++t)
        found |= ((PATHTRACKINFO *)(m.data() + h->trackinfos))[t].muschecksum == filechecksum;
    if (h->id != kMapFileID || !found)
    {
        printf("checksum %08X not in the map's track infos\n", filechecksum);
        ++bad;
    }
    printf("%s: %d entries, checksum %08X, %d bad\n", converted, n, filechecksum, bad);
    return bad ? 3 : 0;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;
    if (argc == 5 && strcmp(argv[1], "--mus") == 0)
        return MusCheck(argv[2], argv[3], argv[4]);
    FILE *f = fopen(argv[1], "rb");
    if (!f)
        return 2;
    std::vector<char> m(1 << 20);
    m.resize(fread(m.data(), 1, m.size(), f));
    fclose(f);
    char *pmap = m.data();
    PATHFINDHEADER *h = (PATHFINDHEADER *)pmap;
    if (h->id != kMapFileID)
    {
        printf("not a little-endian map (file ID %08X)\n", (unsigned)h->id);
        return 3;
    }
    printf("header %u %u %u %u nodes %u events %u tracks %u\n", h->saveIncrement, h->generateID, h->nodeoffsets,
           h->mapfilelen, h->numnodes, h->numevents, h->numtracks);
    const unsigned short *noffs = (const unsigned short *)(pmap + h->nodeoffsets);
    for (unsigned int i = 0; i < h->numnodes; ++i)
    {
        PATHFINDNODE *n = (PATHFINDNODE *)((int *)pmap + noffs[i]);
        printf("node %u: %d %u %u %d | %u %u %u %u %u | %u %u %u %u %u %u | ev %u cs %u fs %u pb %u\n", i, n->index,
               n->trackID, n->sectionID, n->repeat, n->routerID, n->numbranches, n->controller, n->beats, n->bars,
               n->partID, n->synchevery, n->synchoffset, n->notes, n->synch, n->channelbranching,
               n->extra.channelbranch.eventID, n->extra.channelbranch.channelset, n->extra.beat.forcesynch,
               n->extra.beat.playbeats);
        PATHFINDBRANCH *b = (PATHFINDBRANCH *)(n + 1);
        for (unsigned int k = 0; k < n->numbranches; ++k)
            printf("  branch %d %d %u\n", b[k].controlmin, b[k].controlmax, b[k].dstnode);
    }
    const unsigned short *eoffs = (const unsigned short *)(pmap + h->eventoffsets);
    for (unsigned int i = 0; i < h->numevents; ++i)
    {
        PATHEVENT *e = (PATHEVENT *)((int *)pmap + eoffs[i]);
        printf("event %u: %u %u %u %d %u %u %d\n", i, e->eventID, e->numactions, e->voices, e->priority, e->bumplower,
               e->currentaction, e->project);
        PATHACTION *a = (PATHACTION *)(e + 1);
        for (unsigned int k = 0; k < e->numactions; ++k)
            printf("  action %d %d %u %u %u %u %u %u %u | fade %u %d %u %u | branch %d %d %d | wait %d %d\n", a[k].track,
                   a[k].sectionID, a[k].type, a[k].done, a[k].leftvaluetype, a[k].rightvaluetype, a[k].assess,
                   a[k].comparison, a[k].indent, a[k].act.fade.tovol, a[k].act.fade.id, a[k].act.fade.flip,
                   a[k].act.fade.ms, a[k].act.branch.node, a[k].act.branch.ofsection, a[k].act.branch.immediate,
                   a[k].act.waittime.millisecs, a[k].act.waittime.lowest);
    }
    return 0;
}
