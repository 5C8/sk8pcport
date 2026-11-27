// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardOnlineFootage: the save file of video footage downloaded from the online service.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEFOOTAGE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEFOOTAGE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"

namespace EA {
namespace Memcard {

class IMemcardHeader;

/// The save file of online footage: saves and loads a video downloaded from the online service
/// (header with game data and thumbnail, then the media data).
class MemcardOnlineFootage : public IMemcardFile
{
public:
    // 0x838F1D68
    MemcardOnlineFootage()
    {
    }

    // 0x838F1E30
    virtual ~MemcardOnlineFootage()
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

    // 0x838F1DA8
    virtual int GetNumSavesForType() const
    {
        return 1;
    }

    // 0x838F1DB8
    virtual RealmcIface::DataStatus CheckLoadedData(const char *data)
    {
        return RealmcIface::DATA_OK;
    }

    virtual void SortSavables();

    virtual const char *GetSaveTypeName() const;

    // 0x838F1DC8
    virtual void ResetToDefault()
    {
    }

    // 0x838F1DD0
    virtual IMemcardHeader *GetHeader()
    {
        return (IMemcardHeader *)mpHeaderBuffer;
    }

    // 0x838F1DE0
    virtual void ClearHeader()
    {
    }

protected:
    void GenerateSaveData();

    void PopulateHeaderGameData();

    void InitSaveData();

    virtual void CreateThumbnailOnLoadHelper();

    virtual void LoadMediaDataOnLoadHelper();
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDONLINEFOOTAGE_HPP
