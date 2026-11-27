// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardOnlinePhoto: the save file of a photo downloaded from the online service.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEPHOTO_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEPHOTO_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"

namespace EA {
namespace Memcard {

class IMemcardHeader;

/// The save file of an online photo: saves and loads a photo downloaded from the online service
/// (header with game data and thumbnail, then the full image, which a load writes to the cache
/// drive).
class MemcardOnlinePhoto : public IMemcardFile
{
public:
    // 0x838F1C60
    MemcardOnlinePhoto()
    {
    }

    // 0x838F1D28
    virtual ~MemcardOnlinePhoto()
    {
        DeleteDataBuffers();
    }

    virtual void SaveData();

    virtual void OnSaveDone(const char *entryName);

    virtual void LoadData();

    virtual void OnDeleteDone(const char *entryName);

    virtual void OnLoadDone(const char *entryName);

    virtual void OnFailed();

    virtual unsigned int GetHeaderSize() const;

    virtual unsigned int GetSaveSize() const;

    virtual const char *GetSaveTypePrefix() const;

    virtual int GetSaveType();

    // 0x838F1CA0
    virtual int GetNumSavesForType() const
    {
        return 1;
    }

    // 0x838F1CB0
    virtual RealmcIface::DataStatus CheckLoadedData(const char *data)
    {
        return RealmcIface::DATA_OK;
    }

    virtual void SortSavables();

    virtual const char *GetSaveTypeName() const;

    // 0x838F1CC0
    virtual void ResetToDefault()
    {
    }

    // 0x838F1CC8
    virtual IMemcardHeader *GetHeader()
    {
        return (IMemcardHeader *)mpHeaderBuffer;
    }

    // 0x838F1CD8
    virtual void ClearHeader()
    {
    }

protected:
    void GenerateSaveData();

    void PopulateHeaderGameData();

    void InitSaveData();

    virtual void CreateThumbnailOnLoadHelper();

    virtual void WriteFullImageToCacheDriveOnLoadHelper();
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEPHOTO_HPP
