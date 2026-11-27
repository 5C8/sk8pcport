// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The front end's memory card interface: the callbacks the memory card manager makes into the
/// front end (messages, task results, autosave), the save file headers and the memory card enums.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_FEMEMCARDINTERFACE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_FEMEMCARDINTERFACE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_replay_defines.h"
#include "realmemcard/game_interface.h"   // RealmcIface::EntryInfo
#include "realmemcard/interface.h"
#include "be/beMemoryCard/dev/include/memcarduserinclude.h"
namespace EA {
namespace Memcard {

class IMemcardFile;

/// Events the front end's registered memory card callback receives.
enum eMemcardCallback_Type
{
    eMemcardCallback_Popup_Callback = 0,
    eMemcardCallback_On_Set_Autosave_Done = 1,
    eMemcardCallback_On_Save_Done = 2,
    eMemcardCallback_On_Load_Done = 3,
    eMemcardCallback_On_Delete_Done = 4,
    eMemcardCallback_On_Failed = 5,
    eMemcardCallback_On_ShowMessage = 6,
    eMemcardCallback_On_ShowMessage_Response = 7,
    eMemcardCallback_On_Card_Check_done = 8,
    eMemcardCallback_On_Find_Entries_Done = 9,
    eMemcardCallback_On_Set_Monitor_Done = 10,
    eMemcardCallback_On_Card_Changed = 11,
    eMemcardCallback_On_Set_Active_Card_Done = 12,
    eMemcardCallback_On_Continue_Loading_After_Corrupt_Popup_Done = 13,
    eMemcardCallback_Total = 14,
};

/// The front end side of the memory card flow: the memory card manager reports task results and
/// messages through these handlers, and events through the registered callback.
class IFEMemcard
{
public:
    struct tMemcardCallback
    {
        void (*mCallback)(eMemcardCallback_Type, void *);
        void *mThis;
    };

protected:
    IFEMemcard::tMemcardCallback mMemcardCallback;

public:
    // 0x838F1860
    IFEMemcard()
    {
    }

    // 0x838F18F0
    virtual ~IFEMemcard()
    {
    }

    // 0x838F1880
    virtual void RegisterCallback(void (*callback)(eMemcardCallback_Type, void *), void *object)
    {
        mMemcardCallback.mCallback = callback;
        mMemcardCallback.mThis = object;
    }

    virtual void OnAutosave() = 0;

    virtual const char *GetProfileName() = 0;

    virtual const char *MemcardGameTitle() = 0;

    virtual int GetSizeofGameTitle() const = 0;

    virtual bool NeedToShowAutosaveOverwriteMsg() = 0;

    virtual bool CanAutoSave() = 0;

    virtual void OnShowMessage(const wchar_t *, unsigned int, const wchar_t **) = 0;

    virtual void OnClearMessage() = 0;

    virtual void OnExitFlow() = 0;

    virtual void OnBootupCheckDone(const RealmcIface::BootupCheckResults &) = 0;

    virtual void OnSaveCheckDone(RealmcIface::TaskResult, RealmcIface::CardStatus) = 0;

    virtual void OnSaveDone(const char *) = 0;

    virtual void OnLoadReady(const char *, unsigned int, unsigned int, char *&, char *&) = 0;

    virtual void OnCheckLoadedData(const char *) = 0;

    virtual void OnLoadDone(const char *) = 0;

    virtual void OnDeleteDone(const char *) = 0;

    virtual void OnFoundEntry(const RealmcIface::EntryInfo *) = 0;

    virtual void OnFindEntriesDone(RealmcIface::CardStatus) = 0;

    virtual void OnClearEntries() = 0;

    virtual void OnRetry(RealmcIface::CardStatus) = 0;

    virtual void OnFailed(RealmcIface::TaskResult, RealmcIface::CardStatus) = 0;

    virtual void OnSetAutosaveDone(RealmcIface::TaskResult, RealmcIface::CardStatus, RealmcIface::AutosaveState) = 0;

    virtual void OnCardRemoved() = 0;

    virtual void OnCardChanged(RealmcIface::TaskResult, RealmcIface::CardStatus) = 0;

    virtual void OnCardChecked(const RealmcIface::CardInfo *) = 0;

    virtual void OnSetActiveCardDone(RealmcIface::TaskResult, RealmcIface::CardStatus) = 0;

    virtual void OnSignInComplete() = 0;

    virtual bool IsFindingOldEntries() = 0;

    virtual const char *GetFirstAutosaveWarning() const = 0;

    virtual const char *GetSecondAutosaveWarning() const = 0;

    virtual unsigned int GetConfirmAutosaveOverwriteHash() = 0;

    virtual unsigned int GetConfirmOverwriteMsgID() = 0;

    virtual unsigned int autosaveGetConfirmAutosaveOverwriteHash() = 0;

    virtual IMemcardFile *GetIMemcardFile(int) = 0;

    virtual IMemcardFile *GetCurrentlyActiveProfile() = 0;

    virtual IMemcardFile *GetCurrentlyActiveReplay() = 0;

    virtual IMemcardFile *GetCurrentlyActivePhoto() = 0;

    virtual IMemcardFile *GetCurrentlyActiveOnlinePhoto() = 0;

    virtual IMemcardFile *GetCurrentlyActiveOnlineFootage() = 0;

    virtual unsigned int GetNumSaveTypes() = 0;

    virtual int GetSaveTypeFromEntryName(const char *) = 0;

    virtual int GetNumSavesPerType(int) = 0;

    virtual void InitWSaveTypeNames() = 0;

    static IFEMemcard *CreateInstance();

    virtual unsigned int GetParentalLevel() = 0;

    virtual void CloseCurrentMessagePopup() = 0;

    virtual bool GetPopupDisplayed() = 0;

    virtual void SetPopupDisplayed(bool) = 0;

    virtual void SetDataVersionNumber(unsigned int) = 0;

    virtual unsigned int GetDataVersionNumber() = 0;
};

/// Header of a save file (memory card entry): data size and versions; one subclass per save type.
class IMemcardHeader
{
public:
    int mBinaryDataSize;
    int mVersion;
    unsigned int mDataVersion;

    IMemcardHeader();

    virtual ~IMemcardHeader();
};

/// The memory card manager's current task.
enum MemcardEntryState
{
    MEMCARD_NONE = -1,
    MEMCARD_BOOTFLOW = 0,
    MEMCARD_SAVE = 1,
    MEMCARD_MUSICPLAYER_SAVE = 2,
    MEMCARD_NEWSKATER_SAVE = 3,
    MEMCARD_OPTIONS_SAVE = 4,
    MEMCARD_REPLAY_SAVE = 5,
    MEMCARD_PHOTO_SAVE = 6,
    MEMCARD_ONLINEPHOTO_SAVE = 7,
    MEMCARD_ONLINEFOOTAGE_SAVE = 8,
    MEMCARD_AUTO_SAVE = 9,
    MEMCARD_LOAD = 10,
    MEMCARD_REPLAY_LOAD = 11,
    MEMCARD_PHOTO_LOAD = 12,
    MEMCARD_ONLINEPHOTO_LOAD = 13,
    MEMCARD_ONLINEFOOTAGE_LOAD = 14,
    MEMCARD_LOAD_ALL_HEADERS = 15,
    MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION = 16,
    MEMCARD_LOAD_ALL_REPLAY_HEADERS = 17,
    MEMCARD_AUTO_LOAD = 18,
    MEMCARD_FIND_ENTRY = 19,
    MEMCARD_FIND_ALL_ENTRY = 20,
    MEMCARD_DELETE = 21,
    MEMCARD_DELETE_PROFILE_AND_DATA = 22,
    MEMCARD_CHANGE_SKATER = 23,
    MEMCARD_CHANGE_DEVICE = 24,
    NUM_MEMCARD_ENTRY_STATES = 25,
};

/// Save headers of the online footage, online photo, photo, profile and replay saves (thumbnails,
/// profile name and progression, replay keyframes).
class MemcardOnlineFootageHeader : public IMemcardHeader
{
public:
    char mCompressedThumbnail[15360];
    unsigned int mCompressedThumbnailSize;

    MemcardOnlineFootageHeader();

    virtual ~MemcardOnlineFootageHeader();
};

class MemcardOnlinePhotoHeader : public IMemcardHeader
{
public:
    char mCompressedThumbnail[15360];
    unsigned int mCompressedThumbnailSize;

    MemcardOnlinePhotoHeader();

    virtual ~MemcardOnlinePhotoHeader();
};

class MemcardPhotoHeader : public IMemcardHeader
{
public:
    char mCompressedThumbnail[15360];
    unsigned int mCompressedThumbnailSize;

    MemcardPhotoHeader();

    virtual ~MemcardPhotoHeader();
};

class MemcardProfileHeader : public IMemcardHeader
{
public:
    char mProfileName[10];
    float mHeroPath;
    float mAntiHeroPath;

    MemcardProfileHeader();

    virtual ~MemcardProfileHeader();
};

class MemcardReplayHeader : public IMemcardHeader
{
public:
    char mCompressedThumbnail[15360];
    unsigned int mCompressedThumbnailSize;
    Sk8::BE::tBasicKeyframes mBasicKeyframeUnopt;

    MemcardReplayHeader();

    virtual ~MemcardReplayHeader();
};

/// Result of a memory card task.
enum MemcardTaskResult
{
    MEMCARD_RESULT_NONE = 0,
    MEMCARD_RESULT_IN_PROGRESS = 1,
    MEMCARD_RESULT_SUCCESS = 2,
    MEMCARD_RESULT_FAIL = 3,
    NUM_MEMCARD_RESULTS = 4,
};

/// The kinds of save file.
enum eSaveType
{
    SAVETYPE_NONE = -2,
    SAVETYPE_ALL = -1,
    SAVETYPE_PROFILE = 0,
    SAVETYPE_REPLAY = 1,
    SAVETYPE_PHOTO = 2,
    SAVETYPE_ONLINE_PHOTO = 3,
    SAVETYPE_ONLINE_FOOTAGE = 4,
    NUM_TOTAL_SAVE_TYPES = 5,
};

/// Message text and button texts of a memory card dialog: the constructor converts the UCS-2 strings to packed text
/// (200 characters for the message, 50 for each button) in allocated buffers that the destructor frees.
class MemcardMessage
{
public:
    int mnButtons;
    char *mpMsg;
    char **mpButtonMsgs;

    MemcardMessage(const unsigned short *pMsg, unsigned int nButtons, unsigned short **pButtonMsgs);

    ~MemcardMessage();
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_FEMEMCARDINTERFACE_HPP
