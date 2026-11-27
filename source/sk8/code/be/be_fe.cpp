// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::FEBackEnd: front-end settings and state shared with the game (platform icons,
/// language, HUD, current screen, skate shop, FE state) and the profile sign-in/out popups.

#include "be_fe.h"

#include "be_game.h"
#include "be_stats.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "main/modules/gamemodule.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"

#include <string.h>

namespace Sk8 {
namespace BE {

bool FEBackEnd::mSessionMarkerActive;
eFESkateShopTypes FEBackEnd::mSkateShopType;
volatile FEBackEnd::tFeData FEBackEnd::Data;
char FEBackEnd::mCurrentScreen[FE_SCREEN_NAME_SIZE];
bool FEBackEnd::mNoProfilePopupOpen;







// 0x8385EB00
/// Resets the front-end state: this platform's icons, language 0, no HUD, no session marker, no
/// current screen or Apt screen, FE state none, no skate shop.
void FEBackEnd::Init()
{
    eFEIconType type = eFEIconType_Count;

    // Each platform build picks its own button icons.
    type = eFEIconType_XBOX2;

    SetFEIconOverride(type);
    SetLanguage(0);
    SetHUDActive(false);
    SetSessionMarkerActive(false);
    SetCurrentScreenName("");
    SetAptScreenStatus(eFEAptScreenState_None);
    SetFEState(eFE_STATE_NONE);
    SetSkateShopType(eFESkateShopTypes_None);
}

// 0x8385EB98
void FEBackEnd::Purge()
{
}

// 0x8385EBA0
char *FEBackEnd::GetCurrentScreenName()
{
    return mCurrentScreen;
}

// 0x8385EBB0
/**
  \brief Records the name of the screen the front end shows.
  \param newCurrentScreen  Screen name, shorter than FE_SCREEN_NAME_SIZE (the copy is truncated
                           to fit).
*/
void FEBackEnd::SetCurrentScreenName(const char *newCurrentScreen)
{
    XCORE_ASSERT(static_cast<int>(strlen(newCurrentScreen)) < FE_SCREEN_NAME_SIZE);
    rw::core::stdc::StringnCopy(mCurrentScreen, newCurrentScreen, FE_SCREEN_NAME_SIZE);
    mCurrentScreen[FE_SCREEN_NAME_SIZE - 1] = 0;
}

// 0x8385EC28
bool FEBackEnd::IsSessionMarkerActive()
{
    return mSessionMarkerActive;
}

// 0x8385EC40
void FEBackEnd::SetSessionMarkerActive(bool flag)
{
    mSessionMarkerActive = flag;
}

// 0x8385EC60
void FEBackEnd::SetAptScreenStatus(eFEAptScreenState status)
{
    Data.mScreenStatus = status;
}

// 0x8385EC80
eFEAptScreenState FEBackEnd::GetAptScreenStatus()
{
    return Data.mScreenStatus;
}

// 0x8385EC98
void FEBackEnd::SetSkateShopType(eFESkateShopTypes type)
{
    mSkateShopType = type;
}

// 0x8385ECB8
eFESkateShopTypes FEBackEnd::GetSkateShopType()
{
    return mSkateShopType;
}

// 0x8385ECD0
/**
  \brief The main profile signed out: cancels any upload, disconnects from the network, opens the
         "signed out" popup (which reboots the title) and resets the stats to their defaults.
*/
void FEBackEnd::OpenMainProfileSignedOutPopup()
{
    Flow::StateMessage *cancel = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CancelUpload();
    SK8App->GetFlowMan().SendMessage(cancel);

    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_Profile_LoggedOut, MainProfileSignedOutCallback, NULL);
    mNoProfilePopupOpen = true;

    StatsBackEnd *statsBackEnd = (StatsBackEnd *)BackEndManager::GetInterface(BE_MODULE_STATS);
    statsBackEnd->DefaultData();
}

// 0x8385EDF0
/**
  \brief A different profile signed in: cancels any upload, disconnects from the network and
         opens the "signed in" popup (which reboots the title).
*/
void FEBackEnd::OpenMainProfileSignedInPopup()
{
    Flow::StateMessage *cancel = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CancelUpload();
    SK8App->GetFlowMan().SendMessage(cancel);

    SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().PostEvent(Net::InputEvent_Disconnect());

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_Profile_LoggedIn, MainProfileSignedOutCallback, NULL);
    mNoProfilePopupOpen = true;
}

// 0x8385EEE8
/**
  \brief Back to the start of the boot flow: leaves the game, forgets the controllers and the
         loaded profile, and returns to free skate with a profile.
*/
void FEBackEnd::Reset()
{
    SetFEState(eFE_STATE_EXIT_GAME);
    SetBootFlowExecuted(false);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().Reset();

    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    gameBackEnd->SetGameMode(CommonBackEnd::GM_ProfileFreeSkate);

    Net::SetBootFlowCompleted(false);
    EA::Memcard::MemcardManager::Get()->SetProfileLoaded(0);
    XenonSystemHudMonitor::Reset();
    mNoProfilePopupOpen = false;
}

// 0x8385EF78
/**
  \brief Popup callback of the profile sign-in/out popups: reboots the title.
  \param popupId      Popup (unused).
  \param buttonindex  Button chosen (unused).
  \param pObject      Callback data (unused).
*/
void FEBackEnd::MainProfileSignedOutCallback(int popupId, int buttonindex, void *pObject)
{
    Net::RebootTitle();
}

} // namespace BE
} // namespace Sk8
