// sk8csis_test: subscribes every converted Csis interface file (.csi, written little-endian by the converter,
// port/converter/src/fmt_aud_path.cpp) through Csis::System::Subscribe as the PC game does (no swap), then checks
// each descriptor against a big-endian read of the shipped file (name, CRC, global initial value) and resolves it
// by handle; finally resolves every InterfaceId the game code defines (source/sk8/code/audio, listed by the caller
// in ids.txt as "name systemCrc interfaceCrc").
//   sk8csis_test <dir with the shipped .csi files and ids.txt> <dir with the converted .csi files>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <windows.h>

#include "csis/csis.h"
#include "coreallocator/icoreallocator_interface.h"
#include "../extern/csisdef.h"

namespace {

struct MallocAllocator : EA::Allocator::ICoreAllocator
{
    void *Alloc(unsigned int size, const char *, unsigned int) override { return _aligned_malloc(size ? size : 1, 16); }
    void *Alloc(unsigned int size, const char *, unsigned int, unsigned int align, unsigned int) override
    {
        return _aligned_malloc(size ? size : 1, align < 16 ? 16 : align);
    }
    void Free(void *block, unsigned int) override { _aligned_free(block); }
};

std::vector<char> Read(const std::string &p)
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

unsigned BE32(const char *p)
{
    const unsigned char *b = (const unsigned char *)p;
    return (unsigned)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3];
}

short BE16(const char *p)
{
    const unsigned char *b = (const unsigned char *)p;
    return (short)(b[0] << 8 | b[1]);
}

int gBad = 0;

void Fail(const char *what, const char *file, const char *name)
{
    if (gBad++ < 20)
        printf("%s: %s %s\n", file, what, name);
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 3)
        return 1;
    const std::string dir = argv[1], pcdir = argv[2];
    static MallocAllocator alloc;
    Csis::System::SetAllocator(&alloc);
    Csis::System::SetUnmatchedInterfaceBehaviour(Csis::UNMATCHEDINTERFACE_FAIL);
    Csis::System::Init();

    std::vector<std::vector<char>> images;
    int nfiles = 0, ndesc = 0;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*.csi").c_str(), &fd);
    for (BOOL more = h != INVALID_HANDLE_VALUE; more; more = FindNextFileA(h, &fd))
    {
        const std::vector<char> be = Read(dir + "\\" + fd.cFileName), le = Read(pcdir + "\\" + fd.cFileName);
        if (le.size() != be.size())
        {
            Fail("converted file missing or of another size", fd.cFileName, "");
            continue;
        }
        char *image = (char *)_aligned_malloc(le.size() + 16, 16);
        memcpy(image, le.data(), le.size());
        if (Csis::System::Subscribe(image) != Csis::RESULT_OK)
        {
            Fail("subscribe failed", fd.cFileName, "");
            continue;
        }
        ++nfiles;
        CsisDef::SystemDesc *sys = (CsisDef::SystemDesc *)image;
        const char *beSys = be.data();
        const unsigned nf = (unsigned short)BE16(beSys + offsetof(CsisDef::SystemDesc, numFunctions));
        const unsigned nc = (unsigned short)BE16(beSys + offsetof(CsisDef::SystemDesc, numClasses));
        const unsigned ng = (unsigned short)BE16(beSys + offsetof(CsisDef::SystemDesc, numGlobalVariables));
        const short sysCrc = BE16(beSys + offsetof(CsisDef::SystemDesc, crc));
        if (sys->numFunctions != nf || sys->numClasses != nc || sys->numGlobalVariables != ng || sys->crc != sysCrc)
            Fail("header", fd.cFileName, "");

        for (unsigned i = 0; i < nf + nc + ng; ++i)
        {
            const bool global = i >= nf + nc;
            const size_t off = global ? sizeof(CsisDef::SystemDesc) + (nf + nc) * sizeof(CsisDef::FunctionDesc) +
                                            (i - nf - nc) * sizeof(CsisDef::GlobalVariableDesc)
                                      : sizeof(CsisDef::SystemDesc) + i * sizeof(CsisDef::FunctionDesc);
            const char *beDesc = beSys + off;
            const size_t nameOff = global ? offsetof(CsisDef::GlobalVariableDesc, pStringId)
                                          : offsetof(CsisDef::FunctionDesc, pStringId);
            const size_t crcOff = global ? offsetof(CsisDef::GlobalVariableDesc, u) : offsetof(CsisDef::FunctionDesc, u);
            const char *beName = beSys + BE32(beDesc + nameOff);
            const char *name = *(const char **)(image + off + nameOff);
            const short crc = *(const short *)(image + off + crcOff);
            ++ndesc;
            if (strcmp(name, beName) != 0 || crc != BE16(beDesc + crcOff))
                Fail("descriptor", fd.cFileName, beName);
            if (global && ((CsisDef::GlobalVariableDesc *)(image + off))->curVal.intVal !=
                              (int)BE32(beDesc + offsetof(CsisDef::GlobalVariableDesc, curVal)))
                Fail("global value", fd.cFileName, beName);

            Csis::InterfaceId id = {beName, sysCrc, BE16(beDesc + crcOff)};
            Csis::Result r;
            if (i < nf)
                r = Csis::FunctionHandle().Set(&id);
            else if (!global)
                r = Csis::ClassHandle().Set(&id);
            else
                r = Csis::GlobalVariableHandle().Set(&id);
            if (r != Csis::RESULT_OK)
                Fail("not resolved", fd.cFileName, beName);
        }
    }

    // The game's compiled InterfaceIds.
    int nids = 0;
    if (FILE *l = fopen((dir + "\\ids.txt").c_str(), "r"))
    {
        char kind[128], name[256];
        int sc, ic;
        while (fscanf(l, "%127s %255s %d %d", kind, name, &sc, &ic) == 4)
        {
            Csis::InterfaceId id = {name, (short)sc, (short)ic};
            Csis::Result r = Csis::RESULT_ERR_NOTFOUND;
            if (Csis::FunctionHandle().Set(&id) == Csis::RESULT_OK || Csis::ClassHandle().Set(&id) == Csis::RESULT_OK ||
                Csis::GlobalVariableHandle().Set(&id) == Csis::RESULT_OK)
                r = Csis::RESULT_OK;
            ++nids;
            if (r != Csis::RESULT_OK)
                Fail("game id not resolved", kind, name);
        }
        fclose(l);
    }
    printf("%d files, %d descriptors, %d game ids, %d bad\n", nfiles, ndesc, nids, gBad);
    return gBad ? 3 : 0;
}
