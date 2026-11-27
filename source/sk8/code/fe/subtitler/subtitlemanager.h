// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SubtitleManager: lookup of subtitle strings by name hash in the loaded subtitle file.

#ifndef FE_SUBTITLER_SUBTITLEMANAGER_H
#define FE_SUBTITLER_SUBTITLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"

namespace Sk8 {
namespace FE {

struct SubtitleInfo_t;
struct SubtitleLookupInfo_t;

/// Subtitle file reader: maps each subtitle's name hash to its lookup entry in the file buffer.
class SubtitleManager
{
    typedef eastl::hash_map<unsigned int,SubtitleLookupInfo_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> SubtitlesMap_t;
    const char *mBuffer;
    unsigned int mHeaderSize;
    unsigned int mLookupInfoTableSize;
    eastl::hash_map<unsigned int,SubtitleLookupInfo_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mSubtitlesMap;

public:
    SubtitleManager();

    virtual ~SubtitleManager();

    static unsigned int SubtitleHash(const char *text)
    {
        // djb2-style hash (times 33 plus each byte), seeded with all bits set.
        unsigned int hash = 0xFFFFFFFF;

        while (*text != 0)
        {
            hash = (hash << 5) + hash;
            hash += *(const unsigned char *)text;
            ++text;
        }
        return hash;
    }

    const SubtitleInfo_t *GetSubtitleData(const char *subtitleName);

    void Init();

    void Purge();

    void Dump();

private:
    unsigned int GetSubtitleCount();

    SubtitleLookupInfo_t *GetSubtitleInfoFromIndex(unsigned int index);

    SubtitleLookupInfo_t *GetSubtitleLookupInfo(const char *subtitleName);

    void DumpSubtitleInfo(SubtitleLookupInfo_t *infoItem);
};

} // namespace FE
} // namespace Sk8

#endif // FE_SUBTITLER_SUBTITLEMANAGER_H
