// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopLounge: the lounge of the skate shop, where two shop characters take turns talking.

#include "bestate_shoplounge.h"

#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

namespace Sk8 {

#line 7
// 0x838C6CD8
void BackEndState_ShopLounge::OnEnter()
{
    mCharacterIndex = 0;

    mPresenceHandler = Net::PushPresence("bestate_shoplounge");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InSkateShop);
    }

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    switch (feBackEnd->GetSkateShopType())
    {
    case BE::eFESkateShopTypes_Street:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Lounge_Street, NULL);
        break;

    case BE::eFESkateShopTypes_Punk:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Lounge_Punk, NULL);
        break;

    // The Adidas shop has no lounge.
    case BE::eFESkateShopTypes_None:
    case BE::eFESkateShopTypes_Adidas:
    case BE::eFESkateShopTypes_Count:
        XCORE_ASSERT(0);
        break;
    }
}

/// The current lounge character (mCharacterIndex) talks for the player's rank and his animation starts.
// 0x838C6E28
void BackEndState_ShopLounge::PlayAnimation()
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    BE::ProfileBackEnd::eProgressionRank rank = BE::ProfileBackEnd::eProgressionRank_Unknown;

    // Street shop: Eric, then Fabio; punk shop: Sammi, then Freeway.
    if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Street)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetHeroRank();

        if (mCharacterIndex == 0)
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP32_eric, rank);
        else
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP31_Fabio, rank);
    }
    else if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Punk)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetAntiHeroRank();

        if (mCharacterIndex == 0)
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP37_Sammi, rank);
        else
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP36_Freeway, rank);
    }

    // Screen states 0 and 2 play the first and the second character's animation.
    if (mCharacterIndex == 0)
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 0);
    else
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 2);
}

















// 0x838C6FA8
void BackEndState_ShopLounge::OnIntroDone()
{
    PlayAnimation();
}

// 0x838C6FD0
void BackEndState_ShopLounge::StopAnimation(bool bIgnore)
{
    // Screen states 1 and 3 stop the first and the second character's animation.
    if (mCharacterIndex == 0)
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 1);
    else
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 3);

    mCharacterIndex++;

    if (!bIgnore)
    {
        if (mCharacterIndex == 1)
        {
            PlayAnimation();
        }
    }

    if (mCharacterIndex > 1)
        mCharacterIndex = 0;
}







/// Stops the talk, closes the screen and drops the presence.
// 0x838C7098
void BackEndState_ShopLounge::OnLeave()
{
    StopAnimation(true);

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_Main_Cast);

    CloseScreen(false);
    mPresenceHandler = NULL;
}

/// LShift2 goes back to the clerk, Previous asks to leave the shop, Next opens the coffee table.
// 0x838C7110
bool BackEndState_ShopLounge::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptLShift2:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_SkateShopClerk, -1);
        break;

    case FE::eAptInput_AptPrevious:






        FE::GlobalFEPlaySound(FE::FE_SOUND_BACK);
        ExitConfirm();
        break;

    case FE::eAptInput_AptNext:

        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SkateShopCoffeeTable);
        break;
    }

    return false;
}
/// Asks whether to leave the shop (ExitConfirmCallback answers).
// 0x838C71B8
void BackEndState_ShopLounge::ExitConfirm()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_SkateShop_Exit, BackEndState_ShopLounge::ExitConfirmCallback);
}

// 0x838C71F8
void BackEndState_ShopLounge::ExitConfirmCallback(int popupId, int index, void *pObject)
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

} // namespace Sk8
