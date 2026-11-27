// sk8aems_test: checks the converter's little-endian AEMS module banks (port/converter/src/fmt_aud_aems.cpp) against
// an independent Python image and reads them through rwaudiocore's own structures and functions, with no swap.
//
//   python -I port/audio/tools/aems_expected.py <data root> <dir>        (<n>.abk shipped, <n>.abk.expected)
//   sk8convert fmt-convert <dir>/<n>.abk <dir>/<n>.abk.pc                (for every bank)
//   sk8aems_test <dir>
//
// Per bank: the converter output equals the expected image byte for byte (every multi-byte field of the module
// part, the S10A header and offset table reversed; platform 0x48); then the image is read natively, as
// SNDAEMS_addmodulebank / SNDAEMSI_resolvemodulebank / InterpretModule do: the ModuleBank header (sizes and offsets
// consistent with the file), each Module's bytecode walked to its end instruction with the component sizes adding
// up to the module's data size, the fixup and interface tables in range, and every sample of the S10A bank found
// through GetSampleInfoFromBank (the game's function) at a plausible SndPlayer1 header. Finally a bank as shipped
// (platform 5) must be refused by SNDAEMS_addmodulebank (kSndErrorDataFormat: stale, unconverted data).
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "eabase/eabase.h"
#include "packages/rwaudiocore/3.02.00/source/9/extern/aemsdef.h"

#if !defined(EA_SYSTEM_LITTLE_ENDIAN)
#error "sk8aems_test: checks the PC (little-endian) bank layout"
#endif

namespace Snd9 {
void GetSampleInfoFromBank(void *pSampleBank, int sampleNum, void **ppSampleData);
}
int SNDAEMS_addmodulebank(void *pBank, char *streamFileName, int streamFileNameOffset, void *(*mallocCb)(void *, int, int));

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

static void *NoMalloc(void *, int, int)
{
    return NULL;
}

// Native read of a converted bank; "" when consistent. *samples counts the samples found.
static std::string ReadBank(std::vector<char> &image, int *samples)
{
    char *b = image.data();
    const int size = static_cast<int>(image.size());
    AemsDef::ModuleBank *pBank = reinterpret_cast<AemsDef::ModuleBank *>(b);
    if (memcmp(pBank->id, "ABKC", 4) || pBank->platform != 0x48)
        return "header id / platform marker";
    if (pBank->totalsize != size || pBank->moduleoffset != static_cast<int>(sizeof(AemsDef::ModuleBank)) ||
        pBank->funcfixupoffset >= size || pBank->staticdatafixupoffset >= size || pBank->interfaceOffset >= size)
        return "header sizes / offsets";
    char *pModuleBytes = b + pBank->moduleoffset;
    for (int m = 0; m < pBank->nummodules; ++m)
    {
        AemsDef::Module *pModule = reinterpret_cast<AemsDef::Module *>(pModuleBytes);
        const int pcode = static_cast<int>(reinterpret_cast<size_t>(pModule->pcode));
        const int pdata = static_cast<int>(reinterpret_cast<size_t>(pModule->pdata));
        if (pcode <= 0 || pcode >= size || pdata <= 0 || pdata + pModule->datasize > size || pModule->maxinstances < 0)
            return "module " + std::to_string(m) + " code / data offsets";
        // InterpretModule's walk: u8 type, u8 routes, pad, routes, s32 state size; 0xFF ends the module
        const char *pInstruction = b + pcode;
        int stateBytes = static_cast<int>(sizeof(AemsDef::MODULEINSTANCE));
        while (static_cast<unsigned char>(pInstruction[0]) != 0xFF)
        {
            const int numRoutes = static_cast<unsigned char>(pInstruction[1]);
            const int stateSize = *reinterpret_cast<const int *>(pInstruction + 4 + 8 * numRoutes);
            if (stateSize <= 0 || (stateSize & 3) || static_cast<unsigned char>(pInstruction[0]) > 39)
                return "module " + std::to_string(m) + " bytecode";
            stateBytes += stateSize;
            pInstruction += 4 + 8 * numRoutes + 4;
            if (pInstruction >= b + size)
                return "module " + std::to_string(m) + " bytecode runs off the bank";
        }
        if (stateBytes != pModule->datasize)
            return "module " + std::to_string(m) + " state sizes do not add up";
        pModuleBytes += sizeof(AemsDef::Module) + (pModule->numPlayers + pModule->numClassControllers) * sizeof(int);
    }
    const int numFuncFixups = *reinterpret_cast<int *>(b + pBank->funcfixupoffset);
    const int numStaticFixups = *reinterpret_cast<int *>(b + pBank->staticdatafixupoffset);
    const int numInterfaces = *reinterpret_cast<int *>(b + pBank->interfaceOffset);
    if (numFuncFixups != 0 || numStaticFixups < 0 || pBank->staticdatafixupoffset + 4 + 4 * numStaticFixups > size ||
        numInterfaces < 0 || pBank->interfaceOffset + 4 + 12 * numInterfaces > size)
        return "fixup / interface tables";
    for (int k = 0; k < numStaticFixups; ++k)
    {
        const int at = reinterpret_cast<int *>(b + pBank->staticdatafixupoffset + 4)[k];
        const int target = *reinterpret_cast<int *>(b + at);
        if (at <= 0 || at >= size || target <= 0 || target >= size)
            return "static data fixup " + std::to_string(k);
    }
    if (pBank->sfxbankoffset)
    {
        AemsDef::Snd10SampleBankHeader *pSampleBank = reinterpret_cast<AemsDef::Snd10SampleBankHeader *>(b + pBank->sfxbankoffset);
        if (memcmp(pSampleBank->id, "S10A", 4) || pSampleBank->numSamples < 0)
            return "S10A header";
        const int *pOffsets = reinterpret_cast<const int *>(pSampleBank + 1);
        for (int i = 0; i < pSampleBank->numSamples; ++i)
        {
            if (pOffsets[i] == -1)
                continue;
            void *pSample = NULL;
            Snd9::GetSampleInfoFromBank(pSampleBank, i, &pSample);
            const char *p = static_cast<const char *>(pSample);
            // a SndPlayer1 header: version nibble 0, codec nibble below 16, inside the sample bank
            if (p < reinterpret_cast<const char *>(pOffsets + pSampleBank->numSamples) ||
                p >= b + pBank->sfxbankoffset + pBank->sfxbanksizepadded || (static_cast<unsigned char>(p[0]) >> 4) != 0)
                return "sample " + std::to_string(i);
            ++*samples;
        }
    }
    return "";
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;
    const std::string dir = argv[1];
    FILE *l = fopen((dir + "/list.txt").c_str(), "r");
    if (!l)
        return 2;
    char line[1024];
    int n = 0, bad = 0, samples = 0, refused = 0;
    while (fgets(line, sizeof(line), l))
    {
        char name[256];
        if (sscanf(line, "%255s", name) != 1)
            continue;
        std::vector<char> shipped = Read(dir + "/" + name), pc = Read(dir + "/" + name + ".pc"),
                          e = Read(dir + "/" + name + ".expected");
        ++n;
        if (pc.empty() || pc.size() != e.size())
        {
            printf("%s: cannot read the converter output\n", name);
            ++bad;
            continue;
        }
        if (pc != e)
        {
            size_t i = 0;
            while (pc[i] == e[i])
                ++i;
            if (bad++ < 10)
                printf("%s differs at %zu (%s)\n", name, i, line + strlen(name) + 1);
            continue;
        }
        std::string why = ReadBank(pc, &samples);
        if (!why.empty())
        {
            if (bad++ < 10)
                printf("%s: native read: %s\n", name, why.c_str());
            continue;
        }
        if (SNDAEMS_addmodulebank(shipped.data(), NULL, 0, NoMalloc) == -7)   // kSndErrorDataFormat
            ++refused;
    }
    fclose(l);
    printf("%d banks, %d bad, %d samples found through GetSampleInfoFromBank, %d shipped banks refused\n", n, bad, samples, refused);
    return bad || refused != n ? 3 : 0;
}
