// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cInputMap: compiles the expressions of an input map file into one opcode buffer, one program per
/// map id, and runs a map's program against a pad.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

#include "inputmap.h"

#include "inputpad.h"
#include "inputparse.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <stdio.h>

namespace {

// Opcode buffer growth (CompileMap): when fewer than kOpCodeMinFree words are left before a
// statement is compiled, the buffer grows by kOpCodeGrowth words.
enum
{
    kOpCodeMinFree = 256,
    kOpCodeGrowth = 1024
};

} // namespace

/**
  \brief Sets up maxMaps map ids, none compiled yet, and an empty opcode buffer.
  \param maxMaps  Number of map ids.
*/
// 0x837425D0
void cInputMap::Init(int maxMaps)
{
    mMaxMaps = maxMaps;
    mMapOffset = new (kMemCategory_System, "cInputMap mapOffsets", EA::Allocator::MEM_PERM) int[maxMaps];
    rw::core::stdc::MemFill32(mMapOffset, 0xFFFFFFFF, mMaxMaps * sizeof(int));     // -1: not compiled

    mOpCodeBuf = NULL;
    mOpCodeLen = 0;
    mOpCodeTop = 0;
}

/**
  \brief Frees the map offsets and the opcode buffer.
*/
// 0x83738EC8
void cInputMap::Purge()
{
    delete[] mMapOffset;
    delete[] mOpCodeBuf;
}

/**
  \brief Loads the map file data\\fn and creates the parser for it (LoadMapFile(mem, len)); the
         file buffer is freed again.
  \param fn  The map file name, relative to the data folder.
*/
// 0x83748F40
void cInputMap::LoadMapFile(const char *fn)
{
    char path[256];
    int fsize;

    sprintf(path, "%s%s", "data\\", fn);

    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *file = static_cast<char *>(fileLoader.SyncLoad(path, reinterpret_cast<unsigned int *>(&fsize), EA::Allocator::MEM_PERM, 16,
                                                         &allocator.GetCoreAllocator(kMemCategory_System)));
#line 33
    XCORE_ASSERT(file);

    // The parser copies what it needs (the binary frees the buffer with scalar delete).
    LoadMapFile(file, fsize);
    delete file;
}

/**
  \brief Creates the parser for a map file already in memory.
  \param mem  The map file text.
  \param len  Its length.
*/
// 0x83748E60
void cInputMap::LoadMapFile(const char *mem, unsigned __int64 len)
{
    mParser = new (kMemCategory_System, "cInputMapParser", EA::Allocator::MEM_PERM) cInputMapParser(mem, len);
}

/**
  \brief Compiles the statement named ident of the loaded map file as the program of map id,
         appending it to the opcode buffer (which grows as needed).
  \param id     The map id (not compiled yet).
  \param ident  The name of the statement in the map file.
*/
// 0x83742660
void cInputMap::CompileMap(int id, const char *ident)
{
#line 49
    XCORE_ASSERT(mParser);
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] == -1);

    if (mOpCodeLen - mOpCodeTop < kOpCodeMinFree)
    {
        int newLen = mOpCodeLen + kOpCodeGrowth;
        tInputOpCode *newBuf = new (kMemCategory_System, "cInputMap::tInputOpCode", EA::Allocator::MEM_PERM) tInputOpCode[newLen];
        if (mOpCodeBuf != NULL)
        {
            rw::core::stdc::MemCopy(newBuf, mOpCodeBuf, mOpCodeLen * sizeof(tInputOpCode));
            delete mOpCodeBuf;      // scalar delete, as in the binary
        }

        mOpCodeBuf = newBuf;
        mOpCodeLen = newLen;
    }

    mMapOffset[id] = mOpCodeTop;
    int len = mParser->CompileStatement(ident, &mOpCodeBuf[mOpCodeTop], mOpCodeLen - mOpCodeTop, kButtonModifierDefault);
#line 71
    XCORE_ASSERT(len > 0);
    mOpCodeTop += len;
}

/**
  \brief Deletes the parser once every map is compiled, and shrinks the opcode buffer to the
         opcodes in use.
*/
// 0x837427C8
void cInputMap::PurgeMapFile()
{
    delete mParser;
    mParser = NULL;

    tInputOpCode *opCodes = new (kMemCategory_System, "cInputMap::tInputOpCode", EA::Allocator::MEM_PERM) tInputOpCode[mOpCodeTop];
    rw::core::stdc::MemCopy(opCodes, mOpCodeBuf, mOpCodeTop * sizeof(tInputOpCode));
    delete[] mOpCodeBuf;

    mOpCodeBuf = opCodes;
    mOpCodeLen = mOpCodeTop;
}

/**
  \brief Runs the program of a map against a pad.
  \param pad  The pad.
  \param id   The map id.
  \return     The value the program computes.
*/
// 0x8373D780
float cInputMap::GetValue(cInputPad *pad, int id) const
{
#line 90
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]);
}

/**
  \brief Runs the program of a map against a pad, with the configuration values g0..g3 (registers
         5 to 8).
  \param pad  The pad.
  \param id   The map id.
  \param g0   Configuration register 5.
  \param g1   Configuration register 6.
  \param g2   Configuration register 7.
  \param g3   Configuration register 8.
  \return     The value the program computes.
*/
// 0x8373D830
float cInputMap::GetValue(cInputPad *pad, int id, float g0, float g1, float g2, float g3) const
{
#line 99
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    exec.SetConfigValue(5, g0);
    exec.SetConfigValue(6, g1);
    exec.SetConfigValue(7, g2);
    exec.SetConfigValue(8, g3);
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]);
}

/**
  \brief Runs the program of a map against a pad, with a default button modifier and the
         configuration values c0..c3 (registers 1 to 4) and g0..g3 (registers 5 to 8).
  \param pad       The pad.
  \param id        The map id.
  \param modifier  The modifier for buttons the program reads without one (not kButtonModifierDefault).
  \param g0        Configuration register 5.
  \param g1        Configuration register 6.
  \param g2        Configuration register 7.
  \param g3        Configuration register 8.
  \param c0        Configuration register 1.
  \param c1        Configuration register 2.
  \param c2        Configuration register 3.
  \param c3        Configuration register 4.
  \return          The value the program computes.
*/
// 0x8373D910
float cInputMap::GetValue(cInputPad *pad, int id, eButtonModifiers modifier, float g0, float g1, float g2, float g3, float c0, float c1, float c2, float c3) const
{
#line 113
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    exec.SetDefaultButtonModifer(modifier);
    exec.SetConfigValue(1, c0);
    exec.SetConfigValue(2, c1);
    exec.SetConfigValue(3, c2);
    exec.SetConfigValue(4, c3);
    exec.SetConfigValue(5, g0);
    exec.SetConfigValue(6, g1);
    exec.SetConfigValue(7, g2);
    exec.SetConfigValue(8, g3);
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]);
}

/**
  \brief Runs the program of a map against a pad and tells whether its value is not zero.
  \param pad  The pad.
  \param id   The map id.
  \return     true for a value other than zero.
*/
// 0x8373DA40
bool cInputMap::GetState(cInputPad *pad, int id) const
{
#line 132
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]) != 0.0f;
}

/**
  \brief GetValue(pad, id, g0, g1, g2, g3) as a state: whether the value is not zero.
  \param pad  The pad.
  \param id   The map id.
  \param g0   Configuration register 5.
  \param g1   Configuration register 6.
  \param g2   Configuration register 7.
  \param g3   Configuration register 8.
  \return     true for a value other than zero.
*/
// 0x8373DB10
bool cInputMap::GetState(cInputPad *pad, int id, float g0, float g1, float g2, float g3) const
{
#line 141
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    exec.SetConfigValue(5, g0);
    exec.SetConfigValue(6, g1);
    exec.SetConfigValue(7, g2);
    exec.SetConfigValue(8, g3);
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]) != 0.0f;
}

/**
  \brief GetValue(pad, id, modifier, g0..g3, c0..c3) as a state: whether the value is not zero.
  \param pad       The pad.
  \param id        The map id.
  \param modifier  The modifier for buttons the program reads without one (not kButtonModifierDefault).
  \param g0        Configuration register 5.
  \param g1        Configuration register 6.
  \param g2        Configuration register 7.
  \param g3        Configuration register 8.
  \param c0        Configuration register 1.
  \param c1        Configuration register 2.
  \param c2        Configuration register 3.
  \param c3        Configuration register 4.
  \return          true for a value other than zero.
*/
// 0x8373DC10
bool cInputMap::GetState(cInputPad *pad, int id, eButtonModifiers modifier, float g0, float g1, float g2, float g3, float c0, float c1, float c2, float c3) const
{
#line 155
    XCORE_ASSERT(id >= 0 && id < mMaxMaps);
    XCORE_ASSERT(mMapOffset[id] >= 0 && mMapOffset[id] < mOpCodeTop - 1);

    cInputExec exec;
    exec.SetDefaultButtonModifer(modifier);
    exec.SetConfigValue(1, c0);
    exec.SetConfigValue(2, c1);
    exec.SetConfigValue(3, c2);
    exec.SetConfigValue(4, c3);
    exec.SetConfigValue(5, g0);
    exec.SetConfigValue(6, g1);
    exec.SetConfigValue(7, g2);
    exec.SetConfigValue(8, g3);
    return exec.Execute(pad, &mOpCodeBuf[mMapOffset[id]]) != 0.0f;
}
