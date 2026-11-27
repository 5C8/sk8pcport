// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SubtitleManager: loads the subtitle file and looks its subtitles up by name hash.

#include "subtitlemanager.h"

#include "fe/fe_thumbnail.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {
namespace FE {

// 0x83826B80
#line 7
SubtitleManager::SubtitleManager()
{
}

// 0x83826BD8
#line 11
SubtitleManager::~SubtitleManager()
{
    Purge();
}

// 0x83826C20
/**
  \brief The number of subtitles in the loaded file (from its header).
*/
#line 16
unsigned int SubtitleManager::GetSubtitleCount()
{
    SubtitleFileHeader_t *hdr = (SubtitleFileHeader_t *)mBuffer;
    return hdr->numSubtitles;
}

// 0x83826C40
/**
  \brief A subtitle's lookup entry by its index in the file's lookup table.
*/
#line 22
SubtitleLookupInfo_t *SubtitleManager::GetSubtitleInfoFromIndex(unsigned int index)
{
    rwASSERTM(index < GetSubtitleCount(), ("Scene index %d doesn't exist\n", index));

    unsigned int pos = mHeaderSize;
    SubtitleLookupInfo_t *infoArray = (SubtitleLookupInfo_t *)(mBuffer + pos);
    SubtitleLookupInfo_t *infoItem = &infoArray[index];
    return infoItem;
}

// 0x83826D20
/**
  \brief Loads the subtitle file (header, lookup table, subtitle data) and maps each subtitle's name hash to its
         lookup entry.
*/
#line 32
void SubtitleManager::Init()
{
    Purge();

    char filename[256];
    rw::core::stdc::Snprintf(filename, 256, "data\\fe\\subtitles\\subtitle.bin");
    void *data = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(filename, NULL, 0, 16, &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE));
    XCORE_ASSERT_MSG(data != NULL, "[Subtitle] Subtitle Data file not found %s\n", filename);
    mBuffer = (const char *)data;
    mHeaderSize = sizeof(SubtitleFileHeader_t);
    mLookupInfoTableSize = GetSubtitleCount() * sizeof(SubtitleLookupInfo_t);

    SubtitleLookupInfo_t *infoArray = (SubtitleLookupInfo_t *)(mBuffer + mHeaderSize);

    unsigned int subtitleCount = GetSubtitleCount();
    for (unsigned int i = 0; i < subtitleCount; ++i)
    {
        SubtitleLookupInfo_t *infoItem = &infoArray[i];
        unsigned int hash_code = infoItem->mNameHash;
        mSubtitlesMap.insert(SubtitlesMap_t::value_type(hash_code, infoItem));
    }



}

// 0x83826EA8
/**
  \brief Empties the map and frees the file.
*/
#line 58
void SubtitleManager::Purge()
{
    mSubtitlesMap.erase(mSubtitlesMap.begin(), mSubtitlesMap.end());
    if (mBuffer != NULL)
    {
        SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE).Free((void *)mBuffer, 0);
        mBuffer = NULL;
    }
}

// 0x83826F80
/**
  \brief A subtitle's lookup entry by name.
  \return  The entry; NULL (with a message) for an unknown name.
*/
#line 68
SubtitleLookupInfo_t *SubtitleManager::GetSubtitleLookupInfo(const char *subtitleName)
{
    unsigned int hash_code = SubtitleHash(subtitleName);

    SubtitlesMap_t::iterator iter;
    if ((iter = mSubtitlesMap.find(hash_code)) != mSubtitlesMap.end())

        return (*iter).second;

    XCORE_PRINT("Scene", "[Subtitle] Could not find subtitle info for subtitle %s\n", subtitleName);
    return NULL;
}

// 0x83827060
/**
  \brief A subtitle's data (past the header and the lookup table).
  \return  The data; NULL for an unknown name.
*/
#line 81
const SubtitleInfo_t *SubtitleManager::GetSubtitleData(const char *subtitleName)
{
    const char *charData = NULL;
    SubtitleLookupInfo_t *subtitleLookupInfo = GetSubtitleLookupInfo(subtitleName);
    if (subtitleLookupInfo != NULL)
    {
        charData = mBuffer + mHeaderSize + mLookupInfoTableSize + subtitleLookupInfo->mPosition;
    }
    return (const SubtitleInfo_t *)charData;
}

// 0x838270E0
/**
  \brief Debug dump of one entry; empty in this build.
*/
#line 92
void SubtitleManager::DumpSubtitleInfo(SubtitleLookupInfo_t *infoItem)
{























}

// 0x838270F0
/**
  \brief Debug dump of every entry; empty in this build.
*/
#line 119
void SubtitleManager::Dump()
{
















}

} // namespace FE
} // namespace Sk8
