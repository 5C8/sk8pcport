// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopClerk: the skate shop clerk screen (shop music and clerk speech per shop,
/// sponsorship notices, the store/lounge/CAC menus and the exit confirmation that teleports out).

#include "bestate_shopclerk.h"

#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

namespace Sk8 {

/**
  \brief Sets the "in skate shop" presence and opens the clerk screen of the current shop with its music.
         With no shop set, the street shop is used.
*/
// 0x838C63E0
void BackEndState_ShopClerk::OnEnter()
{
    mPresenceHandler = Net::PushPresence("bestate_shopclerk");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InSkateShop);
    }

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    switch (feBackEnd->GetSkateShopType())
    {
    case BE::eFESkateShopTypes_Street:
        be.ChangeFEMusicState(FE::eFEMusicState_SkateShopHero);
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Clerk_Street, NULL);
        break;
    case BE::eFESkateShopTypes_Punk:
        be.ChangeFEMusicState(FE::eFEMusicState_SkateShopAntiHero);
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Clerk_Punk, NULL);
        break;
    case BE::eFESkateShopTypes_Adidas:
        be.ChangeFEMusicState(FE::eFEMusicState_SkateShopAdidas);
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Clerk_Adidas, NULL);
        break;
    case BE::eFESkateShopTypes_None:
    case BE::eFESkateShopTypes_Count:
        feBackEnd->SetSkateShopType(BE::eFESkateShopTypes_Street);
        be.ChangeFEMusicState(FE::eFEMusicState_SkateShopHero);
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Clerk_Street, NULL);
        break;
    }
}

/**
  \brief Once the screen is in: the clerk greets the player for his rank (Joel in the street shop, Slappy in
         the punk shop), pending sponsorships are announced and the clerk animation starts.
*/
// 0x838C6590
void BackEndState_ShopClerk::OnIntroDone()
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    BE::eFESkateShopTypes skateshop = feBackEnd->GetSkateShopType();
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    BE::ProfileBackEnd::eProgressionRank rank = BE::ProfileBackEnd::eProgressionRank_Unknown;

    if (skateshop == BE::eFESkateShopTypes_Street)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetHeroRank();
        SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP30_Joel, rank);
    }
    else if (skateshop == BE::eFESkateShopTypes_Punk)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetAntiHeroRank();
        SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP35_Slappy, rank);
    }

    CheckForSponsorshipPending(skateshop);
    // Screen state 0 plays the clerk animation, 1 (StopAnimation) stops it.
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 0);
}

/**
  \brief Stops the clerk animation on the screen.
*/
// 0x838C6698
void BackEndState_ShopClerk::StopAnimation()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 1);
}

/**
  \brief Stops the clerk speech, closes the screen and drops the presence.
*/
// 0x838C66D8
void BackEndState_ShopClerk::OnLeave()
{
    StopAnimation();
    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_Main_Cast);
    CloseScreen(false);
    mPresenceHandler = NULL;
}

/**
  \brief Shop menu input: Next opens CAC (Adidas shop only), Previous asks to leave the shop, the shoulder
         buttons go to the store (LShift2) or the lounge (RShift2) in the street and punk shops.
  \param ScreenId    Screen the input is for (unused).
  \param keycode     FE::eAptInput button.
  \param controller  Controller index (unused).
  \return            Always false.
*/
// 0x838C6748
bool BackEndState_ShopClerk::ReceiveInput(int ScreenId, int keycode, int controller)
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    switch (keycode)
    {
    case FE::eAptInput_AptLShift2:
        if (feBackEnd->GetSkateShopType() != BE::eFESkateShopTypes_Adidas)
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_SkateShopStore, -1);
        }
        break;
    case FE::eAptInput_AptRShift2:
        if (feBackEnd->GetSkateShopType() != BE::eFESkateShopTypes_Adidas)
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_SkateShopLounge, -1);
        }
        break;
    case FE::eAptInput_AptNext:
        if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Adidas)
        {
            Flow::StateMessage *msg = new (kMemCategory_CAC, "OpenCAC_FlowMessage", 0) Flow::StateMessage_OpenCAC(1);
            SK8App->GetFlowMan().SendMessage(Net::Ptr<Flow::StateMessage>(msg));
        }
        break;
    case FE::eAptInput_AptPrevious:
        FE::GlobalFEPlaySound(FE::FE_SOUND_BACK);
        ExitConfirm();
        break;
    }

    return false;
}

/**
  \brief Asks whether to leave the shop (ExitConfirmCallback answers).
*/
// 0x838C68F0
void BackEndState_ShopClerk::ExitConfirm()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_SkateShop_Exit, this, BackEndState_ShopClerk::ExitConfirmCallback);
}

/**
  \brief Exit popup answer: on yes, teleports the player to the street outside the current shop and leaves
         the state.
  \param popupId  Popup that answered (unused).
  \param index    Button chosen; 1 is yes.
  \param pObject  The state (unused).
*/
// 0x838C6938
void BackEndState_ShopClerk::ExitConfirmCallback(int popupId, int index, void *pObject)
{
    if (index == 1)
    {
        BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
        switch (feBackEnd->GetSkateShopType())
        {
        default:
            SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation("Urban_Res_skateshop1001_maploc"));
            break;
        case BE::eFESkateShopTypes_Punk:
            SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation("old_town_punkshop_challengelocator"));
            break;
        case BE::eFESkateShopTypes_Adidas:
            SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation("Financial_skateshop1001_maploc"));
            break;
        }

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }
}

/**
  \brief Opens the "sponsor pending" notice of the street or punk shop when a sponsor choice is waiting.
  \param skateshop  The current shop.
*/
// 0x838C6B38
void BackEndState_ShopClerk::CheckForSponsorshipPending(BE::eFESkateShopTypes skateshop)
{
    bool waitingOnSponsorship = IsSponsorshipPending(skateshop);
    if (waitingOnSponsorship)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        FE::eSk8FEPopup popup = FE::eSk8FEPopup_Max;
        switch (skateshop)
        {
        case BE::eFESkateShopTypes_Punk:
            popup = FE::eSk8FEPopup_SkateShop_PunkSponsorPending;
            break;
        case BE::eFESkateShopTypes_Street:
            popup = FE::eSk8FEPopup_SkateShop_StreetSponsorPending;
            break;
        }

        if (popup != FE::eSk8FEPopup_Max)
            fe.OpenPopup(popup, this, BackEndState_ShopClerk::ReturnFromUserNotification_SponsorAvailable);
    }
}

/**
  \brief Sponsor notice closed: nothing to do.
*/
// 0x838C6BF0
void BackEndState_ShopClerk::ReturnFromUserNotification_SponsorAvailable(int popupid, int index, void *pObject)
{
}

/**
  \brief Whether a sponsor choice is waiting (only the street and punk shops have sponsors).
  \param skateshop  The current shop.
  \return           True if any sponsor type waits for the player's choice.
*/
// 0x838C6C00
bool BackEndState_ShopClerk::IsSponsorshipPending(BE::eFESkateShopTypes skateshop) const
{
    bool sponsorPending = false;
    cProgressionManager &progman = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get();
    switch (skateshop)
    {
    case BE::eFESkateShopTypes_Street:
    case BE::eFESkateShopTypes_Punk:
        for (int i = BE::ProfileBackEnd::eSponsorType_Board; !sponsorPending && i < BE::ProfileBackEnd::eSponsorType_Total; ++i)
        {
            sponsorPending = sponsorPending || progman.IsWaitingForSponsorChoice((BE::ProfileBackEnd::eSponsorType)i);
        }
        break;
    }

    return sponsorPending;
}

} // namespace Sk8
