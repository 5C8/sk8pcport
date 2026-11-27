// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::Sk8IFEMemcard: Skate's implementation of the memory card front-end interface.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_SK8MEMCARDINTERFACE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_SK8MEMCARDINTERFACE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "fememcardinterface.hpp"
#include "memcardonlinefootage.hpp"
#include "memcardonlinephoto.hpp"
#include "memcardphoto.hpp"
#include "memcardprofile.hpp"
#include "memcardreplay.hpp"

namespace EA {
namespace Memcard {

class IMemcardFile;
class MemcardMessage;

/// Skate's memory card front end: the active profile, replay, photo, online photo and online footage save files
/// (the save types), the memory card message popups and the save data version; a singleton (Get).
class Sk8IFEMemcard : public IFEMemcard
{
    static Sk8IFEMemcard *mInstance;
    MemcardProfile mActiveProfile;
    MemcardReplay mActiveReplay;
    MemcardPhoto mActivePhoto;
    MemcardOnlinePhoto mActiveOnlinePhoto;
    MemcardOnlineFootage mActiveOnlineFootage;
    MemcardMessage *mMemcardMessage;
    bool mPopupDisplayed;
    unsigned int mDataVersionNumber;
    MemcardProfileHeader *mProfilesHeaders[6];
    int mPopupID;
    bool mPopupClosedItself;

public:
    Sk8IFEMemcard();

    virtual ~Sk8IFEMemcard();

    // 0x82C1A958
    static Sk8IFEMemcard *Get()
    {
        return Sk8IFEMemcard::mInstance;
    }

    virtual void OnAutosave();

    virtual const char *GetProfileName();

    virtual const char *MemcardGameTitle();

    // 0x838F1E70
    virtual int GetSizeofGameTitle() const
    {
        return 64;
    }

    // 0x838F1E80
    virtual bool NeedToShowAutosaveOverwriteMsg()
    {
        return true;
    }

    // 0x838F1E90
    virtual bool CanAutoSave()
    {
        return true;
    }

    virtual void OnShowMessage(const wchar_t *msg, unsigned int nOptions, const wchar_t **options);

    // 0x838F1EA0
    virtual void OnClearMessage()
    {
    }

    // 0x838F1EA8
    virtual void OnExitFlow()
    {
    }

    virtual void OnBootupCheckDone(const RealmcIface::BootupCheckResults &results);

    // 0x838F1EB0
    virtual void OnSaveCheckDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
    {
    }

    virtual void OnSaveDone(const char *entryName);

    // 0x838F1EC0
    virtual void OnLoadReady(const char *entryName, unsigned int headerSize, unsigned int bodySize, char *&headerData, char *&bodyData)
    {
    }

    // 0x838F1EE0
    virtual void OnCheckLoadedData(const char *data)
    {
    }

    virtual void OnLoadDone(const char *entryName);

    virtual void OnDeleteDone(const char *entryName);

    // 0x838F1EF0
    virtual void OnFoundEntry(const RealmcIface::EntryInfo *info)
    {
    }

    virtual void OnFindEntriesDone(RealmcIface::CardStatus status);

    // 0x838F1F00
    virtual void OnClearEntries()
    {
    }

    // 0x838F1F08
    virtual void OnRetry(RealmcIface::CardStatus status)
    {
    }

    virtual void OnFailed(RealmcIface::TaskResult result, RealmcIface::CardStatus status);

    virtual void OnSetAutosaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status, RealmcIface::AutosaveState state);

    // 0x838F1F18
    virtual void OnCardRemoved()
    {
    }

    virtual void OnCardChanged(RealmcIface::TaskResult result, RealmcIface::CardStatus status);

    virtual void OnCardChecked(const RealmcIface::CardInfo *info);

    virtual void OnSetActiveCardDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status);

    // 0x838F1F20
    virtual bool IsFindingOldEntries()
    {
        return false;
    }

    virtual void OnSignInComplete();

    void OnContinueLoadingAfterCorruptPopupDone();

    // 0x838F1F30
    virtual const char *GetFirstAutosaveWarning() const
    {
        return "MC_AUTOSAVE_WARNING_XENON";
    }

    // 0x838F1F40
    virtual const char *GetSecondAutosaveWarning() const
    {
        return "MC_AUTOSAVE_WARNING2_XENON";
    }

    // 0x838F1F50
    virtual unsigned int GetConfirmAutosaveOverwriteHash()
    {
        return 0;
    }

    // 0x838F1F60
    virtual unsigned int GetConfirmOverwriteMsgID()
    {
        return 0;
    }

    // 0x838F1F70
    virtual unsigned int autosaveGetConfirmAutosaveOverwriteHash()
    {
        return 0;
    }

    virtual IMemcardFile *GetIMemcardFile(int saveType);

    // 0x838F1F80
    virtual IMemcardFile *GetCurrentlyActiveProfile()
    {
        return &mActiveProfile;
    }

    // 0x838F1F90
    virtual IMemcardFile *GetCurrentlyActiveReplay()
    {
        return &mActiveReplay;
    }

    // 0x838F1FA0
    virtual IMemcardFile *GetCurrentlyActivePhoto()
    {
        return &mActivePhoto;
    }

    // 0x838F1FB0
    virtual IMemcardFile *GetCurrentlyActiveOnlinePhoto()
    {
        return &mActiveOnlinePhoto;
    }

    // 0x838F1FC0
    virtual IMemcardFile *GetCurrentlyActiveOnlineFootage()
    {
        return &mActiveOnlineFootage;
    }

    // 0x838F1FD0
    virtual unsigned int GetNumSaveTypes()
    {
        return 4;
    }

    virtual int GetSaveTypeFromEntryName(const char *pEntryName);

    virtual int GetNumSavesPerType(int saveType);

    virtual void InitWSaveTypeNames();

    // 0x838F1FE0
    virtual unsigned int GetParentalLevel()
    {
        return 5;
    }

    static void MemcardMessageOnShowMessageCallback(int popupid, int index, void *pObject);

    virtual void CloseCurrentMessagePopup();

    // 0x838F1FF0
    virtual bool GetPopupDisplayed()
    {
        return mPopupDisplayed;
    }

    // 0x838F2000
    virtual void SetPopupDisplayed(bool displayed)
    {
        mPopupDisplayed = displayed;
    }

    // 0x838F2018
    virtual void SetDataVersionNumber(unsigned int version)
    {
        mDataVersionNumber = version;
    }

    // 0x838F2030
    virtual unsigned int GetDataVersionNumber()
    {
        return mDataVersionNumber;
    }

    void SetPopupClosedItself(int index);

    void OpenContinueLoadingAfterCorruptPopup();

    static void OnContinueLoadingAfterCorruptPopupTimeout(int popupId, int result, void *pObject);

private:
    static RealmcIface::MessageChoices TranslateButtonHash(int buttonIndex);
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_SK8MEMCARDINTERFACE_HPP
