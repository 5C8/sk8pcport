// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardChunk: the chunk header of the memory card save data format.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDCHUNK_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDCHUNK_HPP

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Memcard {

/// Header of one chunk of a memory card save: an ID (a StringHash of its name), the size of its
/// data, which follows the header padded to 4 bytes, and whether that data is itself a list of
/// chunks. Chunks are laid out one after another; GetNext steps over one.
struct MemcardChunk
{
    unsigned int ID;
    int Size;
    bool isNestedChunk;

    MemcardChunk(const char *, int, bool);

    MemcardChunk();

    // 0x838F0D08
    void SetID(const int chunk_name)
    {
        ID = chunk_name;
    }

    // 0x838F1540
    void SetID(const char *chunk_name)
    {
        ID = MemcardChunk::StringHash(chunk_name);
    }

    // 0x838F0CE0
    bool ChunkMatchID(unsigned int id1)
    {
        return id1 == ID;
    }

    // 0x838F0DD8
    unsigned int GetID()
    {
        return ID;
    }

    // 0x838F0D78
    int GetSize()
    {
        return Size;
    }

    // 0x838F0D20
    void SetSize(int setSize)
    {
        Size = setSize;
    }

    // 0x838F0E18
    int IsNestedChunk()
    {
        return isNestedChunk;
    }

    // 0x838F0D38
    void SetIsNestedChunk(bool nested)
    {
        isNestedChunk = nested;
    }

    // 0x838F0DE8
    int IsDataChunk()
    {
        return IsNestedChunk() == 0;
    }

    int CountChildren();

    // 0x838F0D50
    char *GetData()
    {
        return (char *)(this + 1);
    }

    char *GetAlignedData(int);

    int GetAlignedSize(int);

    void VerifyAlignment(int);

    MemcardChunk *GetFirstChunk();

    // 0x838F0DB0
    MemcardChunk *GetLastChunk()
    {
        // The data follows the header and is padded to a multiple of 4 bytes.
        return (MemcardChunk *)((char *)this + ((Size + 4 - 1) & ~(4 - 1)) + sizeof(MemcardChunk));
    }

    // 0x838F0D88
    MemcardChunk *GetNext()
    {
        return GetLastChunk();
    }

    void EndianSwap();

    // 0x838E7A50
    static unsigned int StringHash(const char *text)
    {
        // djb2 (hash * 33 + c), seeded with 0xFFFFFFFF instead of 5381.
        unsigned int hash = 0xFFFFFFFF;

        while (*text)
        {
            hash = (hash << 5) + hash;
            hash += (unsigned char)*text;
            text++;
        }
        return hash;
    }
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDCHUNK_HPP
