// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Interface of a memory card save file: file name, data buffers and save info, with the load,
/// save and delete callbacks each save type implements.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDFILE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDFILE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"

namespace xcore { class Allocator; }

namespace EA {
namespace Memcard {

class IMemcardHeader;

/// Base of the game's memory card save files (one subclass per save type): holds the file name
/// (prefix, separator, save type prefix and slot), the header and data buffers and the platform
/// save info; the memory card manager calls the virtual callbacks to save, load and delete it.
class IMemcardFile
{
protected:
    char *mpHeaderBuffer;
    char *mpUnalignedDataBuffer;
    char *mpDataBuffer;
    char mpFilename[64];
    wchar_t mpwFilename[64];
    RealmcIface::SaveInfo *mpSaveInfo;
    bool mSavablesSorted;
    wchar_t mpwSaveTypeName[10];
    int mSaveSlot;
    bool mDontLoad;
    xcore::Allocator *mAllocator;

public:
    IMemcardFile();

    virtual ~IMemcardFile();

    virtual void SaveData() = 0;

    virtual void OnSaveDone(const char *) = 0;

    virtual void LoadData() = 0;

    virtual void OnLoadDone(const char *) = 0;

    virtual void OnDeleteDone(const char *) = 0;

    virtual void OnFailed() = 0;

    virtual void OnBootflowLoadFailed();

    // 0x838F1950
    virtual const char *GetSavePrefix() const
    {
        return "";
    }

    virtual const char *GetSaveTypePrefix() const = 0;

    // 0x838F1960
    virtual const char *GetSavePrefixSeperator() const
    {
        return "_";
    }

    virtual const wchar_t *GetUnicodeSaveTypeName() const;

    virtual int GetSaveType() = 0;

    virtual int GetNumSavesForType() const = 0;

    virtual bool GetDataOk(int headerSize, int bodySize);

    virtual RealmcIface::DataStatus CheckLoadedData(const char *) = 0;

    void InitWSaveTypeName();

    void InitFilename(const char *filename);

    void InitEmptyFilename();

    virtual void ResetToDefault() = 0;

    void CreateDataBuffers();

    void DeleteDataBuffers();

    virtual void SortSavables() = 0;

    virtual const char *GetSaveTypeName() const = 0;

    int GetFilenamePrefixLength();

    // 0x838F1970
    virtual bool GetLoadData()
    {
        return false;
    }

    // 0x838F1440
    char *GetHeaderBuffer()
    {
        return mpHeaderBuffer;
    }

    void SetHeaderBuffer(char *);

    char *GetUnalignedDataBuffer();

    void SetUnalignedDataBuffer(char *);

    // 0x838F1450
    char *GetDataBuffer()
    {
        return mpDataBuffer;
    }

    void SetDataBuffer(char *);

    // 0x82C1A918
    char *GetFilename()
    {
        return mpFilename;
    }

    void SetFilename(const char *filename);

    // 0x82C1A928
    wchar_t *GetwFilename()
    {
        return mpwFilename;
    }

    void SetwFilename(wchar_t *wFilename);

    // 0x838F1460
    RealmcIface::SaveInfo *GetSaveInfo()
    {
        return mpSaveInfo;
    }

    const char *GetFilenameMinusPrefix();

    RealmcIface::SaveInfo *GetCopyOfSaveInfo();

    bool GetSavablesSorted();

    void SetSavablesSorted(bool);

    int GetSaveSlot();

    void SetSaveSlot(int);

    // 0x838F23E0
    bool GetDontLoad()
    {
        return mDontLoad;
    }

    // 0x82C1A938
    void SetDontLoad(bool dontLoad)
    {
        mDontLoad = dontLoad;
    }

    const char *GetIconFolder();

    const char *GetProfileIconFilename();

    const char *GetProfileAnimIconFilename();

    const char *GetBackgroundIconFilename();

    virtual IMemcardHeader *GetHeader() = 0;

    virtual void ClearHeader() = 0;

    virtual unsigned int GetHeaderSize() const = 0;

    virtual unsigned int GetSaveSize() const = 0;

protected:
    void DeleteSaveInfo();

public:
    static void DeleteSaveInfo(RealmcIface::SaveInfo *&info);

protected:
    virtual const char *GetNonPrefixFilename();

    void InitWFilename();

    void InitSaveInfo();

    virtual void InitPS3SaveInfo(RealmcIface::SaveInfo *&info);

    virtual void InitX360SaveInfo(RealmcIface::SaveInfo *&info);

    virtual void CreateThumbnailOnLoadHelper() = 0;
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDFILE_HPP
