// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Memory card manager: the game's side of the RealMemcard library (profiles, saves, autosave).

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDMANAGER_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDMANAGER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "imemcardfile.hpp"
#include "fememcardinterface.hpp"
#include "rw/core/stdc/string.h"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "fe/localize/languagemanager.h"
#include "realmemcard/game_interface.h"
#include "be/beMemoryCard/dev/include/memorycardhelper.hpp"
namespace EA {
namespace Core {

class Locale;

} // namespace Core

namespace Memcard {

class IFEMemcard;
class MemcardAllocator;
struct MemcardEntry;

} // namespace Memcard
} // namespace EA

namespace Realmc {

struct SystemInterface;

} // namespace Realmc

namespace EA {
namespace Memcard {

/// Singleton between the game and the RealMemcard library: receives the library's callbacks
/// (IGameInterface), keeps the list of saved entries and the profile/autosave state, and passes
/// messages on to the front end (IFEMemcard). The platform subclass creates the game info.
class MemcardManager : public RealmcIface::IGameInterface
{
protected:
    static MemcardManager *spInstance;
    bool mAutosaveRequested;
    eastl::vector<MemcardEntry *,eastl::allocator> mpEntries;
    unsigned int mNumEntries;
    bool mFindEntriesDone;
    bool mAutosaveEnabled;
    bool mProfileLoaded;
    IMemcardFile *mCurFile;
    bool mSavablesSorted;
    wchar_t *mpRealmcMsg;
    bool mProfileSaved;
    bool mRealmemcardInitialized;
    bool mCardRemoved;
    wchar_t *mpGameTitle;
    MemcardAllocator *mpMemcardAllocator;
    Realmc::SystemInterface *mpISystem;
    RealmcIface::TitleInfo *mpTitleInfo;
    RealmcIface::GameInfo *mpGameInfo;
    RealmcIface::BootupCheckParams *mpBootupParams;
    RealmcIface::MemcardInterface *mpIMemcard;
    EA::Core::Locale *mpLocale;
    IFEMemcard *mpFeInterface;
    RealmcIface::CardStatus mCardStatus;
    static bool mMemcardEnabled;
    int mLoadingProfilePopupID;
    bool mCloseLoadingPopup;
    bool mbProcessingBootFlow;
    void *mpRealmcMsgFile;
    static const int MEMCARD_SAVE_VERSION = 1024;

public:
    virtual ~MemcardManager();

    static void Init();

    static void Destroy();

    // 0x82A98A58
    static MemcardManager *Get()
    {
        return MemcardManager::spInstance;
    }

    // 0x82C20588
    static bool IsMemcardEnabled()
    {
        return MemcardManager::mMemcardEnabled;
    }

    // 0x82A98A68
    static void SetMemcardEnabled(bool enable)
    {
        MemcardManager::mMemcardEnabled = enable;
    }

    bool IsResetable();

    // 0x82C20598
    void SetProcessingBootFlow(bool bProcessing)
    {
        mbProcessingBootFlow = bProcessing;
    }

    bool IsBootFlowInProgress();

    // 0x82C205A8
    static const char *GetFilterForAllEntries()
    {
        return RealmcIface::ALL_ENTRIES;
    }

    void SetFeMemcardInterface(IFEMemcard *);

    // 0x82C205B8
    IFEMemcard *GetFeMemcardInterface() const
    {
        return mpFeInterface;
    }

    virtual bool NeedToEnableAutosave() const;

    // 0x82C205C8
    bool IsAutosaveEnabledInLibrary() const
    {
        return mAutosaveEnabled;
    }

    bool IsCardBusy() const;

    // 0x838E6040
    void SetProfileLoaded(int bLoaded)
    {
        mProfileLoaded = bLoaded > 0;
    }

    // 0x838F14D8
    void SetProfileSavedStatus(int bSaved)
    {
        mProfileSaved = bSaved > 0;
    }

    // 0x82C205D8
    bool IsProfileLoaded() const
    {
        // Without a memory card there is no profile to wait for.
        return mProfileLoaded || !MemcardManager::mMemcardEnabled;
    }

    bool IsProfileSaved() const;

    // 0x82C20610
    void RequestAutosave()
    {
        if (mProfileLoaded)
            mAutosaveRequested = true;
    }

    virtual void DeleteCurrentActiveProfile();

    // 0x82C20630
    eastl::vector<MemcardEntry *,eastl::allocator> *GetEntries()
    {
        return &mpEntries;
    }

    // 0x82C20640
    unsigned int GetNumEntries()
    {
        return mNumEntries;
    }

    unsigned int GetNumProfileEntries();

    virtual void OnStartFlow();

    virtual void OnExitFlow();

    virtual void Update(unsigned int millisecondsElapsed);

    virtual void LoadRealmcMessages(Sk8::FE::LanguageManager::eLanguages language);

    // 0x838F1320
    static const char *StaticGetRealmcMsg(int strID)
    {
        return MemcardManager::Get()->GetRealmcMsg(strID);
    }

    virtual const char *GetRealmcMsg(int strID);

    void Autosave(bool bSilentAutosave);

    virtual void BootupCheck() = 0;

    // 0x838F0E30
    virtual void CheckCard(RealmcIface::CardId id)
    {
        mpIMemcard->CheckCard(id);
    }

    // 0x838F0E78
    virtual void SetActiveCard(RealmcIface::CardId cardId)
    {
        mpIMemcard->SetActiveCard(cardId, false, RealmcIface::DEVICE_SELECTOR_DEFAULT);
    }

    // 0x838F0EC8
    virtual void SetForceShowHUD()
    {
        mpIMemcard->SetActiveCard(RealmcIface::CARD_ANY, true, RealmcIface::DEVICE_SELECTOR_FORCE_SHOW_UI);
    }

    // 0x838F2248
    void MessageDone(RealmcIface::MessageChoices choice)
    {
        mpIMemcard->MessageDone(choice);
    }

    void SetMessage(RealmcIface::MessageState, unsigned int);

    // 0x82C20650
    void ShowMessages(bool bShow)
    {
        // Every message: all RealmcIface::MessageIds bits.
        const unsigned int kAllMessages = 0xFFFFFFFF;

        mpIMemcard->SetMessageState(bShow ? RealmcIface::MESSAGE_SHOW : RealmcIface::MESSAGE_HIDE, kAllMessages);
    }

    void ShowOverwriteMessages(bool);

    // 0x82C20680
    void EnableMonitor()
    {
        mpIMemcard->SetMonitor(RealmcIface::MONITOR_ON);
    }

    virtual void Delete(IMemcardFile *) = 0;

    virtual void FindEntries(IMemcardFile *memFile);

    virtual void FindAllEntries(IMemcardFile *memFile);

    virtual void Load(IMemcardFile *) = 0;

    virtual void Save(IMemcardFile *memFile);

    // 0x838F0F18
    virtual RealmcIface::TaskStatus SaveReady(const char *entryName, int chunkNumber, RealmcIface::DataType dataType, RealmcIface::DataBuffer &data)
    {
        return RealmcIface::TASK_CANCEL;
    }

    // 0x838F0F38
    virtual void SetAutosave(RealmcIface::AutosaveState state)
    {
        // No files to check.
        mpIMemcard->SetAutosave(state, RealmcIface::SaveCheckParams(0, NULL));
    }

    // 0x838F0FA0
    virtual void SetUserIndex(int nIndex)
    {
    }

    void ShowAutosaveErrorMsgsOnly();

    // 0x838F0FB0
    virtual void ShowMessage(const wchar_t *msg, unsigned int nOptions, const wchar_t **options)
    {
        mpFeInterface->OnShowMessage(msg, nOptions, options);
    }

    // 0x838F1008
    virtual void ClearMessage()
    {
        mpFeInterface->OnClearMessage();
    }

    virtual void BootupCheckDone(const RealmcIface::BootupCheckResults &results);

    virtual void SaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const char *entryName);

    virtual RealmcIface::DataStatus CheckLoadedData(const char *entryName, const RealmcIface::DataBuffer &headerData, const RealmcIface::DataBuffer &bodyData);

    virtual void LoadDone(RealmcIface::TaskResult result, RealmcIface::CardStatus loadData, const RealmcIface::LoadEntryInfo &a3);

    virtual void ClearEntries();

    // 0x838F1048
    virtual void FoundEntry(const RealmcIface::EntryInfo &info)
    {
        mpFeInterface->OnFoundEntry(&info);
        AddMemcardEntry(&info);
    }

    virtual void FindEntriesDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err);

    void Retry(RealmcIface::CardStatus);

    virtual void Failed(RealmcIface::TaskResult result, RealmcIface::CardStatus status);

    virtual void SetAutosaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status, RealmcIface::AutosaveState state);

    virtual void SaveCheckDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, unsigned int freeBytes, unsigned int requiredBytes, const RealmcIface::SaveCheckInfo *const *checkInfos, int numEntries);

    // 0x838F10A0
    virtual RealmcIface::TaskStatus LoadReady(const char *entryName, int chunkNumber, RealmcIface::DataType dataType, unsigned int dataLeftToRead, RealmcIface::DataBuffer &dataBuffer)
    {
        return RealmcIface::TASK_CANCEL;
    }

    virtual void CardChecked(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const RealmcIface::CardInfo &info);

    // 0x838F10C0
    virtual void CardRemoved()
    {
        mpFeInterface->OnCardRemoved();
        mAutosaveEnabled = false;
        mCardRemoved = true;
    }

    // 0x838F1118
    virtual void CardChanged(RealmcIface::CardStatus status)
    {
    }

    virtual void CardChanged(RealmcIface::TaskResult result, RealmcIface::CardStatus status);

    virtual void SetActiveCardDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err);

    void SetCardStatus(RealmcIface::CardStatus);

    // 0x82C206A0
    RealmcIface::CardStatus GetCardStatus()
    {
        return mCardStatus;
    }

    // 0x838F2230
    void SetProfileLoadPopupID(int id)
    {
        mLoadingProfilePopupID = id;
    }

    // 0x838F0D68
    int GetProfileLoadPopupID()
    {
        return mLoadingProfilePopupID;
    }

    // 0x82C206B0
    void SetCloseLoadPopup(bool closable)
    {
        mCloseLoadingPopup = closable;
    }

    // 0x82C206C0
    int GetCloseLoadPopup()
    {
        return mCloseLoadingPopup;
    }

    // 0x838F1128
    virtual bool IsCurrentActiveProfile(const char *entryName) const
    {
        return rw::core::stdc::StringCompare(mpFeInterface->GetProfileName(), entryName) == 0;
    }

    // 0x838F1190
    virtual void DeleteCurrentFileBuffers()
    {
        if (mCurFile != NULL)
        {
            mCurFile->DeleteDataBuffers();
            mCurFile = NULL;
        }
    }

    // 0x838F0D60
    static const int GetMemcardManagerSaveVersion()
    {
        return MEMCARD_SAVE_VERSION;
    }

    // 0x82C206D0
    void SetAutosaveDefault()
    {
        mAutosaveEnabled = false;
    }

    // 0x82C206E0
    bool WasCardRemoved()
    {
        return mCardRemoved;
    }

    // 0x82C206F0
    void ClearCardRemoved()
    {
        mCardRemoved = false;
    }

protected:
    MemcardManager();

    static MemcardManager *CreateInstance();

    virtual void InitRealmemcard();

    virtual RealmcIface::GameInfo *CreateGameInfo() = 0;

    virtual RealmcIface::SaveReq **CreateSaveReqs();

    virtual void DeleteSaveReqs(RealmcIface::SaveReq **pSaveReqs);

    unsigned int GetValidCardIds() const;

    // 0x838F11D8
    virtual bool IsFileCompressionEnabled() const
    {
        return false;
    }

    const char *GetRealmcMsgFilename(Sk8::FE::LanguageManager::eLanguages language);

    virtual int GetRealmcMsgBufferSize() const = 0;

    virtual void CleanUpBootParam();

    void AddMemcardEntry(const RealmcIface::EntryInfo *info);

    // 0x838F11E8
    virtual const char *GetSaveIconFilePath() const
    {
        // No save icon file: the platform's default icon.
        return "";
    }

    void InitEntryList();

    virtual void InitEntryNamePatterns();

    void SortSavables();

    unsigned short *WideStrNCpy(unsigned short *to, const unsigned short *from, int m);
};

int SortMemcardEntries(MemcardEntry *before, MemcardEntry *after);

/// One save file found on the memory card (100 bytes): its file name, save type and creation time;
/// MemcardManager::AddMemcardEntry creates one per RealmcIface::EntryInfo and keeps it in mpEntries.
/// Derives from a vector of entries, as the PDB has it. (Moved from the generator's be_lib.h, game282: its
/// ctor is in memcardmanager.cpp and flow_lib/main_lib code reads its members; of the headers those
/// units list, this one holds the entry list.)
struct MemcardEntry : public eastl::vector<MemcardEntry,eastl::allocator>
{
    char mFilename[64];
    int mSaveType;
    RealmcIface::DateTime mTimeCreated;

    MemcardEntry(const char *pFilename, int saveType, RealmcIface::DateTime timeCreated);
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_MEMCARDMANAGER_HPP
