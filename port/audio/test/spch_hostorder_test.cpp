// sk8spch_test: checks the converter's little-endian speech data (port/converter fmt_aud_spch.cpp) against the
// images port/audio/tools/spch_expected.py derives from the shipped big-endian files, then reads it through spch:
//   .evt  every event's ID, priority and sentence count through VoxData / VoxEvent and iSPCH_GetOffset16 equal the
//         big-endian values of the shipped file; SPCH_GetEventDatInfo; the converted-data marker
//   .hdr  SPCH_AddBank (one bank table per speech set), the header fields and every valid parameter mask
//         (BANKHDR_GetValidParmMask) equal the shipped values
//   .sth  each entry's stream offset read natively equals the shipped big-endian word; the SNR header unchanged
//   .hla  count and words read natively equal the shipped big-endian words
//   sk8spch_test <dir of spch_expected.py ... --convert>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "../../../source/packages/spch/3.21.00/source/library/cmn/Spchlib.h"

static std::vector<char> Read(const std::string &p)
{
    std::vector<char> d;
    FILE *f = fopen(p.c_str(), "rb");
    if (!f)
        return d;
    fseek(f, 0, SEEK_END);
    d.resize(ftell(f));
    fseek(f, 0, SEEK_SET);
    fread(d.data(), 1, d.size(), f);
    fclose(f);
    return d;
}

static unsigned Be16(const std::vector<char> &b, size_t o)
{
    return (unsigned char)b[o] << 8 | (unsigned char)b[o + 1];
}

static unsigned Be32(const std::vector<char> &b, size_t o)
{
    return (unsigned)(unsigned char)b[o] << 24 | (unsigned char)b[o + 1] << 16 | (unsigned char)b[o + 2] << 8 |
           (unsigned char)b[o + 3];
}

// Reader checks on the converted image c (kept alive: the bank table points at it) against the shipped file s.
static const char *CheckEvt(std::vector<char> &c, const std::vector<char> &s)
{
    VoxData *v = (VoxData *)c.data();
    if (v->pad1 != 0x48)
        return "marker";
    int proj, dat;
    SPCH_GetEventDatInfo(c.data(), &proj, &dat);
    if (proj != (unsigned char)s[8] || dat != (unsigned char)s[9])
        return "project / dat ID";
    if ((unsigned)v->csisOffset != Be32(s, 4) || v->numEvents != Be16(s, 16) || v->eventFilterLength != Be16(s, 20))
        return "header";
    unsigned short *offsets = (unsigned short *)(v + 1);
    for (int e = 0; e < v->numEvents; ++e)
    {
        VoxEvent *ev = (VoxEvent *)iSPCH_GetOffset16((unsigned char *)v, offsets, e);
        const size_t o = (size_t)Be16(s, 24 + 2 * e) * 4;
        if ((char *)ev != c.data() + o || ev->ID != Be16(s, o) || ev->priority != Be16(s, o + 4) ||
            ev->numSentences != (unsigned char)s[o + 6])
            return "event";
        unsigned short *sentences = (unsigned short *)(ev + 1);
        for (int k = 0; k < ev->numSentences; ++k)
            if (sentences[k] != Be16(s, o + 12 + 2 * k))
                return "sentence offset";
    }
    return NULL;
}

static const char *CheckHdr(std::vector<char> &c, const std::vector<char> &s)
{
    VOXBANKHDR *h = (VOXBANKHDR *)c.data();
    if (h->pad2 != 0x48)
        return "marker";
    if (h->type != Be16(s, 0) || h->subID != Be32(s, 4) || h->bankBlocks != Be16(s, 10) || h->numSubBanks != Be16(s, 12))
        return "header";
    const unsigned char *masks = BANKHDR_GetValidParmMask(h);
    for (int p = 0; p < BANKHDR_NUMPARMS(h); ++p)
        if (((const unsigned int *)masks)[p] != Be32(s, (const char *)masks - c.data() + 4 * p))
            return "valid parameter mask";
    if (SPCH_AddBank(c.data()) < 0)
        return "SPCH_AddBank";
    // the table stays sorted by (type, subID) and holds this header
    bool found = false;
    for (int i = 0; i < gBankCount; ++i)
    {
        found |= gVoxBanks[i].voxHdr == h;
        if (i && (gVoxBanks[i - 1].voxHdr->type > gVoxBanks[i].voxHdr->type ||
                  (gVoxBanks[i - 1].voxHdr->type == gVoxBanks[i].voxHdr->type &&
                   gVoxBanks[i - 1].voxHdr->subID >= gVoxBanks[i].voxHdr->subID)))
            return "bank table order";
    }
    if (!found)
        return "bank table";
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;
    const std::string dir = argv[1];
    FILE *l = fopen((dir + "/list.txt").c_str(), "r");
    if (!l)
        return 2;
    std::vector<std::vector<char> *> keep;   // banks stay in the table until it is reset
    std::vector<char> bankMem(SPCH_GetBankPtrMemSize(2048));
    std::string group;
    char name[256], label[1024];
    int n = 0, bad = 0, counts[4] = {0, 0, 0, 0};
    while (fscanf(l, "%255s %1023s", name, label) == 2)
    {
        if (group != label)
        {
            group = label;
            SPCH_InitBankMem(2048, bankMem.data());
            gBankCount = 0;   // SPCH_InitBankMem leaves the count (the game sets the table up once)
            for (std::vector<char> *k : keep)
                delete k;
            keep.clear();
        }
        std::vector<char> s = Read(dir + "/" + name), e = Read(dir + "/" + name + ".expected");
        std::vector<char> *c = new std::vector<char>(Read(dir + "/" + name + ".converted"));
        keep.push_back(c);
        ++n;
        const char *why = NULL;
        if (s.empty() || c->size() != e.size() || c->size() != s.size())
            why = "missing or size";
        else if (memcmp(c->data(), e.data(), e.size()) != 0)
            why = "differs from the expected image";
        else
        {
            c->resize(c->size() + 64);   // room for the readers' alignment reads
            if (strstr(name, ".evt"))
                why = CheckEvt(*c, s), ++counts[0];
            else if (strstr(name, ".hdr"))
                why = CheckHdr(*c, s), ++counts[1];
            else if (strstr(name, ".sth"))
            {
                ++counts[2];
                for (size_t o = 0; o + 12 <= s.size() && !why; o += 12)
                    if (*(unsigned int *)(c->data() + o) != Be32(s, o) || memcmp(c->data() + o + 4, s.data() + o + 4, 8))
                        why = "entry";
            }
            else
            {
                ++counts[3];
                for (size_t o = 0; o + 4 <= s.size() && !why; o += 4)
                    if (*(unsigned int *)(c->data() + o) != Be32(s, o))
                        why = "word";
            }
        }
        if (why && bad++ < 10)
            printf("%s (%s): %s\n", name, label, why);
    }
    fclose(l);
    printf("%d files (%d evt, %d hdr, %d sth, %d hla), %d fail\n", n, counts[0], counts[1], counts[2], counts[3], bad);
    return bad ? 3 : 0;
}
