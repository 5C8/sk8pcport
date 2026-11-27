// sk8splice_test: converter test of the splicer banks. For every shipped bank, the converter's output
// (<name>.converted, sk8convert fmt-convert) must equal splice_expected.py's little-endian image byte for byte and
// pass the PC check (SpliceManager::CheckConverted, as AudioAssetManager::ResolveData calls it); then it is loaded
// with the real SpliceManager::LoadSpliceData and checks what the splicer reads: every splice's sample
// references inside the bank and of its type, every sample index below the sample count, and every table of
// contents entry inside the bank at an SndPlayer1 header (version 0, EA-XMA or another known codec).
//   sk8splice_test <dir of splice_expected.py ... --convert <sk8convert.exe>>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "audio/splicer/splicemanager.h"

// (spliceobjects.cpp defines it in the game)
SpliceManager *g_pSpliceManager;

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

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;
    const std::string dir = argv[1];
    FILE *l = fopen((dir + "/list.txt").c_str(), "r");
    if (!l)
        return 2;
    // LoadSpliceData only touches the splice containers: a zeroed instance (the constructor looks up plug-ins).
    alignas(16) static char storage[sizeof(SpliceManager)];
    SpliceManager *pManager = reinterpret_cast<SpliceManager *>(storage);
    char name[256];
    int n = 0, bad = 0, splices = 0, refs = 0, samples = 0;
    int type = 0;
    while (fscanf(l, "%255s", name) == 1)
    {
        std::vector<char> b = Read(dir + "/" + name + ".converted"), e = Read(dir + "/" + name + ".expected");
        ++n;
        SpliceManager::CheckConverted(b.data());   // logs a bank that is not little-endian
        if (b.size() != e.size() || memcmp(b.data(), e.data(), e.size()) != 0)
        {
            size_t i = 0;
            while (i < e.size() && b[i] == e[i])
                ++i;
            printf("%s: differs at %zu\n", name, i);
            ++bad;
            continue;
        }

        // ResolveData's reads, then the real load.
        int sizeData, numSplices;
        memcpy(&sizeData, b.data(), 4);
        memcpy(&numSplices, b.data() + 4, 4);
        const SPLICE_TYPE spliceType = static_cast<SPLICE_TYPE>(type++ % 20);
        pManager->LoadSpliceData(b.data() + 8, spliceType, sizeData, numSplices);

        const char *pBegin = b.data(), *pEnd = b.data() + b.size();
        bool ok = true;
        unsigned int numSamples;
        memcpy(&numSamples, b.data() + 8 + sizeData, 4);
        for (int s = 0; s < numSplices && ok; ++s)
        {
            SPLICE_Data *pSplice = pManager->FindSplice(spliceType, s);
            const char *r = reinterpret_cast<const char *>(pSplice->pSampleRefList);
            ok = pSplice->eSpliceType == spliceType && r >= pBegin + 8 &&
                 r + pSplice->Num_SampleRefs * sizeof(SPLICE_SampleRef) <= pBegin + 8 + sizeData;
            for (int k = 0; k < pSplice->Num_SampleRefs && ok; ++k)
                ok = pSplice->pSampleRefList[k].SampleIndex < numSamples && pSplice->pSampleRefList[k].eSpliceType == spliceType;
            refs += pSplice->Num_SampleRefs;
        }
        // the container's table of contents (the splicer plays from mpSampleData + toc[SampleIndex])
        const int *toc = reinterpret_cast<const int *>(b.data() + 8 + sizeData + 4);
        const char *pSampleData = reinterpret_cast<const char *>(toc + numSamples);
        for (unsigned int i = 0; i < numSamples && ok; ++i)
        {
            const char *h = pSampleData + toc[i];
            ok = h >= pSampleData && h + 8 <= pEnd && (static_cast<unsigned char>(h[0]) >> 4) == 0 &&
                 (static_cast<unsigned char>(h[0]) & 15) <= 5;
        }
        splices += numSplices;
        samples += numSamples;
        if (!ok)
        {
            printf("%s: loaded bank inconsistent\n", name);
            ++bad;
        }
    }
    printf("%d banks, %d splices, %d sample refs, %d samples, %d bad\n", n, splices, refs, samples, bad);
    return bad ? 3 : 0;
}
