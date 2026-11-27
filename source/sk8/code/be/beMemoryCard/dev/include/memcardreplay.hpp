// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardReplay: the replay save file of the memory card system.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDREPLAY_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDREPLAY_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"

namespace EA {
namespace Memcard {

class IMemcardHeader;

/// The replay save file: saves and loads a recorded replay (header with game data and thumbnail,
/// then the replay data); mLoadData says whether a load reads the replay data or only the header.
class MemcardReplay : public IMemcardFile
{
    bool mLoadData;

public:
    // 0x838F1A38
    MemcardReplay()
    {
    }

    // 0x838F1B10
    virtual ~MemcardReplay()
    {
        DeleteDataBuffers();
    }

    // 0x82C1A948
    void SetLoadData(bool loadData)
    {
        mLoadData = loadData;
    }

    // 0x838F1A78
    virtual bool GetLoadData()
    {
        return mLoadData;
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

    // 0x838F1A88
    virtual int GetNumSavesForType() const
    {
        return 1;
    }

    // 0x838F1A98
    virtual RealmcIface::DataStatus CheckLoadedData(const char *data)
    {
        return RealmcIface::DATA_OK;
    }

    virtual void SortSavables();

    virtual const char *GetSaveTypeName() const;

    // 0x838F1AA8
    virtual void ResetToDefault()
    {
    }

    // 0x838F1AB0
    virtual IMemcardHeader *GetHeader()
    {
        return (IMemcardHeader *)mpHeaderBuffer;
    }

    // 0x838F1AC0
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

namespace {

// Defined in MemcardReplay.cpp. The PDB knows only that definition: in the be_lib bulk build
// MemcardPhoto.cpp, MemcardOnlinePhoto.cpp and MemcardOnlineFootage.cpp come after it in the same
// translation unit and call it directly; this declaration lets them compile on their own.
unsigned int Get169Height(unsigned int width);

}

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDREPLAY_HPP
