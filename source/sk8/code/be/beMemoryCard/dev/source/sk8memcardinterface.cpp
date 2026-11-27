// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::Sk8IFEMemcard: Skate's memory card front end (save files by type, message popups, flow messages and
/// the callbacks registered with the front-end interface).
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "Localizer/localizer.hpp"
#include "rw/core/stdc/string.h"

#include <string.h>

using namespace Sk8;

namespace EA {
namespace Memcard {

/// Save types GetSaveTypeFromEntryName and InitWSaveTypeNames go through (profile, replay, photo and online photo; as
/// GetNumSaveTypes), the Localizer label hash of the game title and how long the corrupt-save popup stays up (names
/// reconstructed).
enum { kNumSearchedSaveTypes = 4, kLocIdMemcardGameTitle = 0x954F6148, kCorruptPopupTimeout = 2000 };

Sk8IFEMemcard *Sk8IFEMemcard::mInstance;

// 0x838E1C40
Sk8IFEMemcard::Sk8IFEMemcard()
    : mMemcardMessage(NULL), mPopupDisplayed(false), mDataVersionNumber(0), mPopupClosedItself(false)
{
    Sk8IFEMemcard::mInstance = this;
    mPopupID = -1;

    IFEMemcard::RegisterCallback(NULL, NULL);
}

// 0x838E1D18
Sk8IFEMemcard::~Sk8IFEMemcard()
{
    Sk8IFEMemcard::mInstance = NULL;
    if (mMemcardMessage != NULL) delete mMemcardMessage;
}

/**
  \brief The memory card front end: the existing Sk8IFEMemcard, or a new one.
  \return  The instance.
*/
// 0x838E1DE8
IFEMemcard *IFEMemcard::CreateInstance()
{
    if (Sk8IFEMemcard::Get() != NULL)
        return Sk8IFEMemcard::Get();
    else
        return new (kMemCategory_Memcard, "Sk8IFEMemcard", 0) Sk8IFEMemcard();
}

/**
  \brief The save type whose file name prefix ("<type prefix><separator>") the entry name contains.
  \param pEntryName  Entry (file) name.
  \return            The save type, or SAVETYPE_NONE.
*/
// 0x838E1E68
int Sk8IFEMemcard::GetSaveTypeFromEntryName(const char *pEntryName)
{
    char saveTypePrefix[32];

    for (int i = 0; i < kNumSearchedSaveTypes; ++i)
    {
        rw::core::stdc::StringCopy(saveTypePrefix, GetIMemcardFile(i)->GetSaveTypePrefix());
        rw::core::stdc::StringCat(saveTypePrefix, GetIMemcardFile(i)->GetSavePrefixSeperator());

        if (rw::core::stdc::FindSubStringInString(pEntryName, saveTypePrefix) != NULL)
        {
            return i;
        }
    }

    return SAVETYPE_NONE;
}

/**
  \brief The active save file of a save type.
  \param saveType  An eSaveType.
  \return          The file, NULL for an unknown type.
*/
// 0x838E1F60
IMemcardFile *Sk8IFEMemcard::GetIMemcardFile(int saveType)
{
    switch (saveType)
    {
        case SAVETYPE_PROFILE:
            return &mActiveProfile;
        case SAVETYPE_REPLAY:
            return &mActiveReplay;
        case SAVETYPE_PHOTO:
            return &mActivePhoto;
        case SAVETYPE_ONLINE_PHOTO:
            return &mActiveOnlinePhoto;
        case SAVETYPE_ONLINE_FOOTAGE:
            return &mActiveOnlineFootage;
        default:
            return NULL;
    }
}

// 0x838E1FF0
int Sk8IFEMemcard::GetNumSavesPerType(int saveType)
{
    return GetIMemcardFile(saveType)->GetNumSavesForType();
}

/// Builds the wide display name of each searched save type.
// 0x838E2050
void Sk8IFEMemcard::InitWSaveTypeNames()
{
    for (int i = 0; i < kNumSearchedSaveTypes; ++i)
    {
        GetIMemcardFile(i)->InitWSaveTypeName();
    }
}

/// Starts the autosave flow.
// 0x838E20B8
void Sk8IFEMemcard::OnAutosave()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_Memcard, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = MEMCARD_AUTO_SAVE;
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}

/// Boot check finished: tells the flow.
// 0x838E2168
void Sk8IFEMemcard::OnBootupCheckDone(const RealmcIface::BootupCheckResults &results)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_BootFlow_Complete *boot = new (kMemCategory_Memcard, "FlowMessage", 0) Flow::StateMessage_Memcard_BootFlow_Complete();

    manager.SendMessage(Net::Ptr<Flow::StateMessage>(boot));
}

/// Sign-in finished: tells the flow.
// 0x838E2210
void Sk8IFEMemcard::OnSignInComplete()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_BootFlow_SignedIn *msg = new (kMemCategory_Memcard, "FlowMessage", 0) Flow::StateMessage_Memcard_BootFlow_SignedIn();

    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}

// 0x838E22B8
void Sk8IFEMemcard::OnContinueLoadingAfterCorruptPopupDone()
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Continue_Loading_After_Corrupt_Popup_Done, mMemcardCallback.mThis);
    }
}

// 0x838E2308
void Sk8IFEMemcard::OnSetAutosaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status, RealmcIface::AutosaveState state)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Set_Autosave_Done, mMemcardCallback.mThis);
    }
}

// 0x838E2360
void Sk8IFEMemcard::OnSaveDone(const char *entryName)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Save_Done, mMemcardCallback.mThis);
    }
}

// 0x838E23B0
void Sk8IFEMemcard::OnLoadDone(const char *entryName)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Load_Done, mMemcardCallback.mThis);
    }
}

// 0x838E2400
void Sk8IFEMemcard::OnDeleteDone(const char *entryName)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Delete_Done, mMemcardCallback.mThis);
    }
}

// 0x838E2450
void Sk8IFEMemcard::OnFindEntriesDone(RealmcIface::CardStatus status)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Find_Entries_Done, mMemcardCallback.mThis);
    }
}

// 0x838E24A0
void Sk8IFEMemcard::OnFailed(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Failed, mMemcardCallback.mThis);
    }
}

// 0x838E24F8
void Sk8IFEMemcard::OnCardChecked(const RealmcIface::CardInfo *info)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Card_Check_done, mMemcardCallback.mThis);
    }
}

// 0x838E2548
void Sk8IFEMemcard::OnCardChanged(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Card_Changed, mMemcardCallback.mThis);
    }
}

// 0x838E25A0
void Sk8IFEMemcard::OnSetActiveCardDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
{
    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_Set_Active_Card_Done, mMemcardCallback.mThis);
    }
}

/**
  \brief Shows a memory card message as a front-end popup (closing the previous one), with up to four buttons.
  \param msg       Message text (UCS-2).
  \param nOptions  Number of buttons.
  \param options   Button texts (UCS-2).
*/
// 0x838E25F8
void Sk8IFEMemcard::OnShowMessage(const wchar_t *msg, unsigned int nOptions, const wchar_t **options)
{
    CloseCurrentMessagePopup();

    if (mMemcardMessage != NULL) delete mMemcardMessage;
    mMemcardMessage = new (kMemCategory_Memcard, "Sk8IFEMemcard::MemcardMessage", 0) MemcardMessage(reinterpret_cast<const unsigned short *>(msg), nOptions,
                                                                                                     reinterpret_cast<unsigned short **>(const_cast<wchar_t **>(options)));

    // The texts are already converted: a leading '#' makes the popup show them as they are.
    char popupMsg[200] = "#";
    char popupTitle[200] = "ID_COMMON_WARNING_TITLE";
    char buttonMsgs0[48] = "#";
    char buttonMsgs1[48] = "#";
    char buttonMsgs2[48] = "#";
    char buttonMsgs3[48] = "#";

    const char *pButtonMsgs0 = NULL;
    const char *pButtonMsgs1 = NULL;
    const char *pButtonMsgs2 = NULL;
    const char *pButtonMsgs3 = NULL;

    rw::core::stdc::Sprintf(popupMsg, "#%s", mMemcardMessage->mpMsg);

    if (nOptions > 0) { rw::core::stdc::Sprintf(buttonMsgs0, "#%s", mMemcardMessage->mpButtonMsgs[0]); pButtonMsgs0 = buttonMsgs0; }
    if (nOptions > 1) { rw::core::stdc::Sprintf(buttonMsgs1, "#%s", mMemcardMessage->mpButtonMsgs[1]); pButtonMsgs1 = buttonMsgs1; }
    if (nOptions > 2) { rw::core::stdc::Sprintf(buttonMsgs2, "#%s", mMemcardMessage->mpButtonMsgs[2]); pButtonMsgs2 = buttonMsgs2; }
    if (nOptions > 3) { rw::core::stdc::Sprintf(buttonMsgs3, "#%s", mMemcardMessage->mpButtonMsgs[3]); pButtonMsgs3 = buttonMsgs3; }

    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    FE::sPopupInfo popupInfo;
    popupInfo.SetDescription(popupMsg);
    popupInfo.SetSelectCallBack(MemcardMessageOnShowMessageCallback);
    popupInfo.SetNumOptions(mMemcardMessage->mnButtons);
    popupInfo.SetUserData(this);
    if (mMemcardMessage->mnButtons > 0)
        popupInfo.SetOption(0, pButtonMsgs0);
    if (mMemcardMessage->mnButtons > 1)
        popupInfo.SetOption(1, pButtonMsgs1);
    if (mMemcardMessage->mnButtons > 2)
        popupInfo.SetOption(2, pButtonMsgs2);
    if (mMemcardMessage->mnButtons > 3)
        popupInfo.SetOption(3, pButtonMsgs3);

    popupInfo.SetTitle(popupTitle);

    mPopupClosedItself = false;
    mPopupID = fe->OpenPopup(&popupInfo);
    MemcardManager::Get()->SetProfileLoadPopupID(mPopupID);

    mPopupDisplayed = true;

    if (mMemcardCallback.mCallback != NULL)
    {
        mMemcardCallback.mCallback(eMemcardCallback_On_ShowMessage, mMemcardCallback.mThis);
    }
}

/**
  \brief Popup button callback of OnShowMessage: hands the chosen button to the memory card manager.
  \param popupid  Popup id.
  \param index    Button index.
  \param pObject  The Sk8IFEMemcard.
*/
// 0x838E2AE8
void Sk8IFEMemcard::MemcardMessageOnShowMessageCallback(int popupid, int index, void *pObject)
{
    Sk8IFEMemcard *me = static_cast<Sk8IFEMemcard *>(pObject);

    MemcardManager::Get()->GetFeMemcardInterface()->SetPopupDisplayed(false);

    MemcardManager::Get()->MessageDone(TranslateButtonHash(index));

    if (me->mMemcardCallback.mCallback != NULL)
    {
        me->mMemcardCallback.mCallback(eMemcardCallback_On_ShowMessage_Response, me->mMemcardCallback.mThis);
    }
}

/// The memory card message choice of popup button buttonIndex (CHOICE_NONE past the fourth).
// 0x838E2B90
RealmcIface::MessageChoices Sk8IFEMemcard::TranslateButtonHash(int buttonIndex)
{
    if (buttonIndex == 0)
    {
        return RealmcIface::CHOICE_OPTION1;
    }
    else if (buttonIndex == 1)
    {
        return RealmcIface::CHOICE_OPTION2;
    }
    else if (buttonIndex == 2)
    {
        return RealmcIface::CHOICE_OPTION3;
    }
    else if (buttonIndex == 3)
    {
        return RealmcIface::CHOICE_OPTION4;
    }
    return RealmcIface::CHOICE_NONE;
}

/// Closes the message popup unless it already closed itself; forgets its id.
// 0x838E2BF8
void Sk8IFEMemcard::CloseCurrentMessagePopup()
{
    if (mPopupID != -1 && !mPopupClosedItself)
    {
        FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe->ClosePopup(mPopupID);
    }

    mPopupID = -1;
}

// 0x838E2C60
const char *Sk8IFEMemcard::MemcardGameTitle()
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdMemcardGameTitle, true);
}

// 0x838E2C90
const char *Sk8IFEMemcard::GetProfileName()
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    return profileBackEnd->GetProfileName();
}

/// Notes that the popup closed itself when popup index is the message popup.
// 0x838E2CC8
void Sk8IFEMemcard::SetPopupClosedItself(int index)
{
    mPopupClosedItself = mPopupClosedItself || index == mPopupID;
}

/// Timeout callback of the corrupt-save popup.
// 0x838E2D20
void Sk8IFEMemcard::OnContinueLoadingAfterCorruptPopupTimeout(int popupId, int result, void *pObject)
{
    Sk8IFEMemcard *me = static_cast<Sk8IFEMemcard *>(pObject);
    me->OnContinueLoadingAfterCorruptPopupDone();
}

/// Shows the "corrupt save, continue loading" popup, which closes itself after kCorruptPopupTimeout.
// 0x838E2D58
void Sk8IFEMemcard::OpenContinueLoadingAfterCorruptPopup()
{
    FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mPopupClosedItself = false;

    unsigned int timeout = kCorruptPopupTimeout;
    mPopupID = fe->OpenPopup(FE::eSk8FEPopup_MemoryCard_CorruptContinueLoading, this, OnContinueLoadingAfterCorruptPopupTimeout, timeout);
    MemcardManager::Get()->SetProfileLoadPopupID(mPopupID);
}

} // namespace Memcard
} // namespace EA
