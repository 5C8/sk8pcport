// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardPhoto: the photo save file of the memory card system.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPHOTO_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPHOTO_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"

namespace EA {
namespace Memcard {

class IMemcardHeader;

/// The photo save file: saves and loads a photo taken in the game (header with game data and
/// thumbnail, then the full image; WriteFullImageToHardDrive copies it to the hard drive);
/// mOnCompleteOpenReplayPopup asks for the replay popup once the operation is done.
class MemcardPhoto : public IMemcardFile
{
protected:
    bool mOnCompleteOpenReplayPopup;

public:
    // 0x838F1B50
    MemcardPhoto()
    : mOnCompleteOpenReplayPopup(false)
    {
    }

    // 0x838F1C20
    virtual ~MemcardPhoto()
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

    // 0x838F1B98
    virtual int GetNumSavesForType() const
    {
        return 1;
    }

    // 0x838F1BA8
    virtual RealmcIface::DataStatus CheckLoadedData(const char *data)
    {
        return RealmcIface::DATA_OK;
    }

    virtual void SortSavables();

    virtual const char *GetSaveTypeName() const;

    // 0x838F1BB8
    virtual void ResetToDefault()
    {
    }

    // 0x838F1BC0
    virtual IMemcardHeader *GetHeader()
    {
        return (IMemcardHeader *)mpHeaderBuffer;
    }

    // 0x838F1BD0
    virtual void ClearHeader()
    {
    }

    // 0x838E76E0
    void SetOnCompleteOpenReplayPopup()
    {
        mOnCompleteOpenReplayPopup = true;
    }

protected:
    void GenerateSaveData();

    void PopulateHeaderGameData();

    void InitSaveData();

    virtual void CreateThumbnailOnLoadHelper();

    virtual void CreateFullImageOnLoadHelper();

    void WriteFullImageToHardDrive();
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPHOTO_HPP
