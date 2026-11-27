// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lion text tokeniser: cLionArgsParser splits a line of an effect text file into arguments, and
/// cLionTokenTable describes the members of a structure (sLionMemberToken: type, offset, name) so that
/// text files can be read into it, written from it, and structures blended member by member.
/// The Lion library shipped without debug information: this header was rebuilt from the binary (the
/// header name, the enumerator names, member names and parameter names are reconstructions; the layouts
/// come from the code).

#ifndef LIONTOKENISER_H
#define LIONTOKENISER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/common/keytable.h"

namespace EA
{
    namespace Allocator
    {
        class ITaggedAllocator;
    }
}

class cLionArgsParser;

/// Member types of an sLionMemberToken (the keys of gLionMemberTypeNameTable and
/// gLionMemberTypeSizeTable; eLMT_NONE ends a token array).
enum eLionMemberType
{
    eLMT_NONE = 0,
    eLMT_U8 = 1,
    eLMT_S8 = 2,
    eLMT_U16 = 3,
    eLMT_S16 = 4,
    eLMT_U32 = 5,
    eLMT_S32 = 6,
    eLMT_FP32 = 7,
    eLMT_CALLBACK = 8,      ///< Read and blended by an iLionMemberCallback.
    eLMT_FLAG = 9,          ///< One bit (the token's mask) of an unsigned int.
    eLMT_HASH = 10,         ///< ELFHASH of the text.
    eLMT_RGBA = 11,         ///< cColour8.
    eLMT_MATRIX = 12,       ///< cMatrix.
    eLMT_QUAT = 13,         ///< cQuat.
    eLMT_STRING = 14,       ///< char * allocated from LionSmallAlloc.
    eLMT_VECTOR = 15,       ///< cVector.
    eLMT_COUNT = 16
};

/// Destination of the text a structure is written out as (effect text files): one call per piece of text.
class iLionTokeniserWriter
{
public:
    virtual void Write(const char *apText) = 0;
};

/// Reads and blends an eLMT_CALLBACK member (no token of the shipped tables uses one).
class iLionMemberCallback
{
public:
    virtual void Build(cLionArgsParser &aArgs, void *apBase, void *apMember) = 0;
    virtual void Lerp(const void *apFrom, const void *apTo, float aWeight, void *apOut) = 0;
};

/// Description of one member of a structure (20 bytes): its type, where it is, and its name in text files.
/// Token arrays end with an eLMT_NONE token.
struct sLionMemberToken
{
    unsigned int mType;                         ///< eLionMemberType.

    union
    {
        void *mpTypeData;
        cKeyStringTable *mpKeyStringTable;      ///< Integer members: names of the values (NULL: numbers).
        unsigned int mFlagMask;                 ///< eLMT_FLAG: the bit.
        iLionMemberCallback *mpCallback;        ///< eLMT_CALLBACK.
    };

    unsigned int mOffset;                       ///< Offset of the member in the structure.
    const char *mpName;                         ///< Name in text files.
    unsigned int mHash;                         ///< ELFHASH of mpName (cLionTokenTable::BuildHashes).

    unsigned int GetSize() const;
    const char *GetTypeName() const;
    void *GetpData(void *apBase);
    bool AreEqual(const void *apBaseA, const void *apBaseB) const;
    void SetData(void *apBase, const void *apValue);
    void Min(const void *apBaseA, const void *apBaseB, void *apOut) const;
    void Max(const void *apBaseA, const void *apBaseB, void *apOut) const;
    void Add(const void *apBaseA, const void *apBaseB, void *apOut) const;
    void Mul(const void *apBase, void *apOut, float aScale) const;
    void Sub(const void *apBaseA, const void *apBaseB, void *apOut) const;
    float GetError(const void *apBaseA, const void *apBaseB, const void *apBaseC, const void *apBaseD) const;
    void ValueToString(void *apBase, char *apString) const;
    void TextOutput(void *apBase, iLionTokeniserWriter *apWriter) const;
    void Lerp(const void *apFrom, const void *apTo, float aWeight, void *apOut) const;
};

/// Splits text into arguments (392 bytes): words, quoted strings and the symbols < > = { } are
/// arguments, commas and white space separate them, and a line end ends the parse. The arguments are
/// copied, upper-cased, into one buffer.
class cLionArgsParser
{
public:
    enum
    {
        kMAX_ARGS = 32,
        kBUFFER_SIZE = 256
    };

    // 0x831CD5E8
    unsigned int GetArgCount() const
    {
        return mArgCount;
    }

    // 0x831CD5F0
    char *GetpArg(unsigned int aIndex) const
    {
        return mpArgs[aIndex];
    }

    void ArrayValueWrite(void *apArray, unsigned int aIndex, const sLionMemberToken *apToken);
    unsigned int IsChunkHeader() const;
    unsigned int BuildArgs(const char *apText, unsigned int aStart, unsigned int aEnd);
    unsigned int GetChunkCount(const char *apText, unsigned int aStart, unsigned int aEnd, const char *apChunkName);
    unsigned int ChunkSkip(const char *apText, unsigned int aStart, unsigned int aEnd);
    void BuildArgs(const char *apText);

private:
    void ArgCreate();

    unsigned int mArgCount;
    unsigned int mBufferSize;               ///< Bytes of mBuffer in use.
    char mBuffer[kBUFFER_SIZE];
    char *mpArgs[kMAX_ARGS];
};

/// The token array of a structure (4 bytes): reads members from parsed text, writes them out, and applies
/// the sLionMemberToken operations to every member.
class cLionTokenTable
{
public:
    // 0x831CFD20
    cLionTokenTable(sLionMemberToken *apTokens)
    {
        mpTokens = apTokens;
        BuildHashes();
    }

    // 0x831CFD58
    ~cLionTokenTable()
    {
    }

    // 0x831CA4B8
    sLionMemberToken *GetpTokens() const
    {
        return mpTokens;
    }

    sLionMemberToken *GetpToken(const char *apName) const;
    void BuildHashes();
    void Validate();
    unsigned int GetTokenCount() const;
    unsigned int GetStructSize() const;
    void MemberBuild(cLionArgsParser &aArgs, void *apBase, EA::Allocator::ITaggedAllocator *apAllocator) const;
    void MemberFree(void *apBase, EA::Allocator::ITaggedAllocator *apAllocator) const;
    sLionMemberToken *GetDiffFirst(const void *apBaseA, const void *apBaseB) const;
    sLionMemberToken *GetDiffNext(const void *apBaseA, const void *apBaseB, sLionMemberToken *apToken) const;
    void StructWrite(void *apBase, iLionTokeniserWriter *apWriter);
    void Add(const void *apBaseA, const void *apBaseB, void *apOut) const;
    void Mul(const void *apBase, void *apOut, float aScale) const;
    void Min(const void *apBaseA, const void *apBaseB, void *apOut) const;
    void Max(const void *apBaseA, const void *apBaseB, void *apOut) const;
    float GetError(const void *apBaseA, const void *apBaseB, const void *apBaseC, const void *apBaseD) const;
    void Lerp(const void *apFrom, const void *apTo, float aWeight, void *apOut) const;

private:
    sLionMemberToken *mpTokens;
};

/// Names of the member types (eLionMemberType keys).
extern sKeyString gLionMemberTypeNameStrings[eLMT_COUNT];
/// Sizes in bytes of the member types (eLionMemberType keys).
extern sKeyValue gLionMemberTypeSizes[eLMT_COUNT];
extern cKeyValueTable gLionMemberTypeSizeTable;
extern cKeyStringTable gLionMemberTypeNameTable;

/// Upper-case copy of each character (LionTokeniser_BuildCharTypeTable).
extern unsigned char gLionTokeniserCharMap[256];
/// The cLionArgsParser class of each character (LionTokeniser_BuildCharTypeTable).
extern unsigned char gLionTokeniserCharTypeTable[256];
extern unsigned short gLionTokeniserCharTypeTableBuiltFlag;

void LionTokeniser_BuildCharTypeTable();

#endif // LIONTOKENISER_H
