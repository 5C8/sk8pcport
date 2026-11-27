// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::MemcardProfile: the player profile save file of the memory card system.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPROFILE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPROFILE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace EA {
namespace Memcard {

class IMemcardHeader;
class IMemcardSavable;

/// The player profile save file: game systems register IMemcardSavable objects with AddSavable
/// (kept in sSavables, sorted by SortSavables), whose data the profile saves and loads.
class MemcardProfile : public IMemcardFile
{
public:
    static eastl::vector<IMemcardSavable *,eastl::allocator> sSavables;

    // 0x838F1908
    MemcardProfile()
    {
        mAllocator = NULL;
    }

    // 0x838F19F8
    virtual ~MemcardProfile()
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

    // 0x838F1980
    virtual int GetNumSavesForType() const
    {
        return 1;
    }

    virtual RealmcIface::DataStatus CheckLoadedData(const char *data);

    virtual void SortSavables();

    virtual const char *GetSaveTypeName() const;

    static void AddSavable(IMemcardSavable *pSavable);

    virtual void ResetToDefault();

    // 0x838F1990
    virtual IMemcardHeader *GetHeader()
    {
        return (IMemcardHeader *)mpHeaderBuffer;
    }

    // 0x838F19A0
    virtual void ClearHeader()
    {
    }

protected:
    void GenerateSaveData();

    void PopulateHeaderGameData();

    void InitSaveData();

    // 0x838F19A8
    virtual void CreateThumbnailOnLoadHelper()
    {
    }
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDPROFILE_HPP
