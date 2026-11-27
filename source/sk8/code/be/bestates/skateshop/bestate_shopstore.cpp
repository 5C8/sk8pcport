// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopStore: the store counter of the skate shop (shop talk, opens CAC to buy gear).

#include "bestate_shopstore.h"

#include "audio/audiosystem.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

namespace Sk8 {

#line 8
// 0x838C73F8
void BackEndState_ShopStore::OnEnter()
{

    mPresenceHandler = Net::PushPresence("bestate_shopStore");
    if (mPresenceHandler)
    {
        mPresenceHandler->SetPresence(Net::NP_InSkateShop);
    }

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    switch (feBackEnd->GetSkateShopType())
    {
    case BE::eFESkateShopTypes_Street:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Shopping_Street, NULL);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().ChangeFEMusicState(FE::eFEMusicState_SkateShopHero);
        break;

    case BE::eFESkateShopTypes_Punk:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_Shopping_Punk, NULL);
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().ChangeFEMusicState(FE::eFEMusicState_SkateShopAntiHero);
        break;

    // The Adidas shop has no store counter.
    case BE::eFESkateShopTypes_None:
    case BE::eFESkateShopTypes_Adidas:
    case BE::eFESkateShopTypes_Count:
        XCORE_ASSERT(0);
        break;
    }
}

/// Once the screen is in: the store clerk (Shingo in the street shop, Mike in the punk shop) talks for the
/// player's rank and his animation starts.
// 0x838C7558
void BackEndState_ShopStore::OnIntroDone()
{



    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    BE::ProfileBackEnd::eProgressionRank rank = BE::ProfileBackEnd::eProgressionRank_Unknown;

    if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Street)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetHeroRank();


        SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP33_Shingo, rank);
    }
    else if (feBackEnd->GetSkateShopType() == BE::eFESkateShopTypes_Punk)
    {
        if (profileBackEnd != NULL)
            rank = profileBackEnd->GetAntiHeroRank();


        SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayShopTalkSpeech(kSPCHSK8_Main_Cast_Context_IP38_Mike, rank);
    }

    // Screen state 0 plays the clerk animation, 1 (StopAnimation) stops it.
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 0);
}


// 0x838C7650
void BackEndState_ShopStore::StopAnimation()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, 1);
}
/// Stops the clerk talk, closes the screen and drops the presence.
// 0x838C7690
void BackEndState_ShopStore::OnLeave()
{
    StopAnimation();

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().StopSpeechByChannel(Audio::eSpeechChannel_Main_Cast);

    CloseScreen(false);
    mPresenceHandler = NULL;
}
/// RShift2 goes back to the clerk, Next opens CAC, Previous asks to leave the shop; never consumed.
// 0x838C7700
bool BackEndState_ShopStore::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptRShift2:






        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_SkateShopClerk, -1);
        break;

    case FE::eAptInput_AptNext:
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
/// Asks whether to leave the shop (ExitConfirmCallback answers).
// 0x838C7828
void BackEndState_ShopStore::ExitConfirm()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_SkateShop_Exit, BackEndState_ShopStore::ExitConfirmCallback);
}

// 0x838C7868
void BackEndState_ShopStore::ExitConfirmCallback(int popupId, int index, void *pObject)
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
