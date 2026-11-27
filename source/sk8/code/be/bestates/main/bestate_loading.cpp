// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The loading screen back-end states: tips, welcome, controller, quick (teleport) and coming soon.

#include "bestate_loading.h"

#include "bestate_freeskateoption.h"
#include "netattributes.h"
#include "netchallenge.h"
#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/apt/aptintegration.h"
#include "fe/fe_audio.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"
#include "rw/math/random.h"
#include "scaffold/attrib/attribsysutils.h"

namespace Sk8 {

enum
{
    // Loading tips ID_LOADING_TIP_01 to ID_LOADING_TIP_10.
    kNumLoadingTips = 10
};

/// The train stations a career session can start from, with the district image and tip text of each.
BackEndState_LoadingTips::tLoadingDistrict BackEndState_LoadingTips::mTrainStations[9] = {
    { "Financial_subway1001_maploc", 0, "ID_LOADING_TIP_01_DESC", "ID_LOADING_TIP_01_HEADER" },
    { "Financial_subway1002_maploc", 0, "ID_LOADING_TIP_01_DESC", "ID_LOADING_TIP_01_HEADER" },
    { "suburbs_subway1001_maploc", 1, "ID_LOADING_TIP_02_DESC", "ID_LOADING_TIP_02_HEADER" },
    { "suburbs_subway1002_maploc", 1, "ID_LOADING_TIP_02_DESC", "ID_LOADING_TIP_02_HEADER" },
    { "suburbs_subway1003_maploc", 1, "ID_LOADING_TIP_02_DESC", "ID_LOADING_TIP_02_HEADER" },
    { "Urban_Res_ArtGallery_subway_maploc", 2, "ID_LOADING_TIP_04_DESC", "ID_LOADING_TIP_04_HEADER" },
    { "Old_Town_subway1003_maploc", 3, "ID_LOADING_TIP_03_DESC", "ID_LOADING_TIP_03_HEADER" },
    { "Old_Town_subway1002_maploc", 3, "ID_LOADING_TIP_03_DESC", "ID_LOADING_TIP_03_HEADER" },
    { "Old_Town_subway1001_maploc", 3, "ID_LOADING_TIP_03_DESC", "ID_LOADING_TIP_03_HEADER" }
};

// 0x838B3058
/**
  \brief Picks a tip from a generator seeded with the module update tick and opens the loading tips screen.
*/
void BackEndState_LoadingTips::OnEnter()
{
    rw::math::RandomNumberGenerator randomizer;
    randomizer.Seed(SK8App->GetModuleUpdateTick());
    mTipIndex = randomizer.Random() % kNumLoadingTips;
    FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_TIPS);
    OpenScreen(FE::eSk8FEScreenState_Loading_Tips, NULL);
}

// 0x838B30E8
void BackEndState_LoadingTips::OnLeave()
{
    CloseScreen(true);
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_EnableBackground, false, NULL, NULL, 0, "false");
}

// 0x838B3158
/**
  \brief Header text of the loading screen: the online challenge's name, the party play challenge's
         title, the chosen free skate district's tip, or the tip of the starting train station.
*/
const char *BackEndState_LoadingTips::GetTipsHeader() const
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (Net::IsInOnlineGame())
    {
        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        return GetOnlineChallengeName(challengeType);
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        unsigned __int64 key = gameBackEnd->GetChallengeKey();
        Attrib::Gen::challenges activity(key, 0);
        switch (activity.ChallengeType())
        {
        case Challenge::eChallengeTypes_OwnTheSpot:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_MISSION_TEMPLATE_PARTYPLAY_SPOTBATTLE");
            break;
        case Challenge::eChallengeTypes_SKATE:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_MISSION_TEMPLATE_SKATE_TITLE");
            break;
        default:
            rw::core::stdc::StringCopy(mTipsHeader, "Invalid");
            break;
        }
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_ProfileFreeSkate)
    {
        BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
                .GetBackEndState(FE::eSk8HUDState_FreeSkateOption));
        Net::PresenceDistrict district = freeSkateBE->GetFreeskateDistrict();
        switch (district)
        {
        case Net::PD_Financial:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_LOADING_TIP_01_HEADER");
            break;
        case Net::PD_OldTown:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_LOADING_TIP_03_HEADER");
            break;
        case Net::PD_Suburbs:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_LOADING_TIP_02_HEADER");
            break;
        case Net::PD_Urban:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_LOADING_TIP_04_HEADER");
            break;
        default:
            rw::core::stdc::StringCopy(mTipsHeader, "ID_LOADING_TIP_04_HEADER");
            break;
        }
    }
    else
    {
        rw::core::stdc::Sprintf(mTipsHeader, mTrainStations[GetDistrictIndex()].tipHeader);
    }

    return mTipsHeader;
}

// 0x838B3380
/**
  \brief Footer text of the loading screen: the party play challenge's title or the starting train
         station's tip header. Online it returns an empty footer.
*/
const char *BackEndState_LoadingTips::GetTipsFooter() const
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (Net::IsInOnlineGame())
    {
        // The original clears mTipsDesc here, not mTipsFooter.
        rw::core::stdc::Sprintf(mTipsDesc, "");
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        unsigned __int64 key = gameBackEnd->GetChallengeKey();
        Attrib::Gen::challenges activity(key, 0);
        switch (activity.ChallengeType())
        {
        case Challenge::eChallengeTypes_OwnTheSpot:
            rw::core::stdc::StringCopy(mTipsFooter, "ID_MISSION_TEMPLATE_PARTYPLAY_SPOTBATTLE");
            break;
        case Challenge::eChallengeTypes_SKATE:
            rw::core::stdc::StringCopy(mTipsFooter, "ID_MISSION_TEMPLATE_SKATE_TITLE");
            break;
        default:
            rw::core::stdc::StringCopy(mTipsFooter, "Invalid");
            break;
        }
    }
    else
    {
        rw::core::stdc::Sprintf(mTipsFooter, mTrainStations[GetDistrictIndex()].tipHeader);
    }

    return mTipsFooter;
}

// 0x838B34B0
/**
  \brief Description text of the loading screen, chosen like GetTipsHeader.
*/
const char *BackEndState_LoadingTips::GetTipsDesc() const
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (Net::IsInOnlineGame())
    {
        Net::ChallengeType challengeType = Net::GetChallengeType(Net::GetAttributeValue(Net::Attribute_ChallengeType));
        return GetOnlineChallengeDesc(challengeType);
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        unsigned __int64 key = gameBackEnd->GetChallengeKey();
        Attrib::Gen::challenges activity(key, 0);
        switch (activity.ChallengeType())
        {
        case Challenge::eChallengeTypes_OwnTheSpot:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_MISSION_TEMPLATE_ONLINE_SPOTBATTLE_DESCRIPTION");
            break;
        case Challenge::eChallengeTypes_SKATE:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_MISSION_TEMPLATE_SKATE_DESCRIPTION");
            break;
        default:
            rw::core::stdc::StringCopy(mTipsDesc, "Invalid");
            break;
        }
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_ProfileFreeSkate)
    {
        BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
                .GetBackEndState(FE::eSk8HUDState_FreeSkateOption));
        Net::PresenceDistrict district = freeSkateBE->GetFreeskateDistrict();
        switch (district)
        {
        case Net::PD_Financial:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_LOADING_TIP_01_DESC");
            break;
        case Net::PD_OldTown:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_LOADING_TIP_03_DESC");
            break;
        case Net::PD_Suburbs:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_LOADING_TIP_02_DESC");
            break;
        case Net::PD_Urban:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_LOADING_TIP_04_DESC");
            break;
        default:
            rw::core::stdc::StringCopy(mTipsDesc, "ID_LOADING_TIP_04_DESC");
            break;
        }
    }
    else
    {
        rw::core::stdc::Sprintf(mTipsDesc, mTrainStations[GetDistrictIndex()].tipDesc);
    }

    return mTipsDesc;
}

// 0x838B36D8
/**
  \brief File name of the loading screen image: the online location image of the online or party
         play challenge, or the district image of the free skate district or starting train station.
*/
const char *BackEndState_LoadingTips::GetImageString() const
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (Net::IsInOnlineGame())
    {
        unsigned __int64 challengeKey;
        AttribSysUtils::StringToKey(Net::GetAttributeValue(Net::Attribute_ChallengeKey), challengeKey);
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        int imageID = challengeInfo.OnlineLocationImageNumber();
        if (imageID == 0)
        {
#line 217
            XCORE_PRINT("FE", "This online challenge has a placeholder image!\n");
        }

        rw::core::stdc::Sprintf(mImageFileName, "source/images/loading/%02d_loadingimage_online.swf", imageID);
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_PartyPlay)
    {
        unsigned __int64 key = gameBackEnd->GetChallengeKey();
        Attrib::Gen::challenges challengeInfo(key, 0);
        int imageID = challengeInfo.OnlineLocationImageNumber();
        if (imageID == 0)
        {
#line 230
            XCORE_PRINT("FE", "This online challenge has a placeholder image!\n");
        }

        rw::core::stdc::Sprintf(mImageFileName, "source/images/loading/%02d_loadingimage_online.swf", imageID);
    }
    else if (gameBackEnd->GetGameMode() == BE::CommonBackEnd::GM_ProfileFreeSkate)
    {
        BackEndState_FreeSkateOption *freeSkateBE = static_cast<BackEndState_FreeSkateOption *>(
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
                .GetBackEndState(FE::eSk8HUDState_FreeSkateOption));
        Net::PresenceDistrict district = freeSkateBE->GetFreeskateDistrict();
        switch (district)
        {
        case Net::PD_Financial:
            rw::core::stdc::StringCopy(mImageFileName, "source/images/loading/00_loadingimage_dist.swf");
            break;
        case Net::PD_OldTown:
            rw::core::stdc::StringCopy(mImageFileName, "source/images/loading/03_loadingimage_dist.swf");
            break;
        case Net::PD_Suburbs:
            rw::core::stdc::StringCopy(mImageFileName, "source/images/loading/01_loadingimage_dist.swf");
            break;
        case Net::PD_Urban:
            rw::core::stdc::StringCopy(mImageFileName, "source/images/loading/02_loadingimage_dist.swf");
            break;
        default:
            rw::core::stdc::StringCopy(mImageFileName, "source/images/loading/02_loadingimage_dist.swf");
            break;
        }
    }
    else
    {
        rw::core::stdc::Sprintf(mImageFileName, "source/images/loading/%02d_loadingimage_dist.swf",
            mTrainStations[GetDistrictIndex()].index);
    }

    return mImageFileName;
}

// 0x838B3978
void BackEndState_LoadingTips::ShowWaitingForSkaters() const
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, eLTS_WAITING);
}

// 0x838B39B8
/**
  \brief Index in mTrainStations of the profile's starting location.
  \return  The matching station, or station 2 (suburbs_subway1001_maploc) when none matches.
*/
int BackEndState_LoadingTips::GetDistrictIndex() const
{
    const BE::ProfileBackEnd *profileBackEnd = static_cast<const BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    const char *location = profileBackEnd->GetStartingLocation();
    int index = 2;
    int total = sizeof(mTrainStations) / sizeof(mTrainStations[0]);
    for (int i = 0; i < total; ++i)
    {
        if (rw::core::stdc::StringCompare(location, mTrainStations[i].locationName) == 0)
        {
            index = i;
            break;
        }
    }

    return index;
}

// 0x838B3A60
void BackEndState_LoadingWelcome::OnEnter()
{
    mTipIndex = rw::math::Random() % kNumLoadingTips;
    FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_WELCOME);
    OpenScreen(FE::eSk8FEScreenState_Loading_Welcome, NULL);
}

// 0x838B3AC8
void BackEndState_LoadingWelcome::OnLeave()
{
    CloseScreen(false);
}

// 0x838B3B08
const char *BackEndState_LoadingWelcome::GetTipsHeader() const
{
    rw::core::stdc::Sprintf(mTipsHeader, "ID_LOADING_TIP_%02d_HEADER", mTipIndex + 1);
    return mTipsHeader;
}

// 0x838B3B50
const char *BackEndState_LoadingWelcome::GetTipsFooter() const
{
    rw::core::stdc::Sprintf(mTipsFooter, "ID_LOADING_TIP_%02d_FOOTER", mTipIndex + 1);
    return mTipsFooter;
}

// 0x838B3B98
const char *BackEndState_LoadingWelcome::GetTipsDesc() const
{
    rw::core::stdc::Sprintf(mTipsDesc, "ID_LOADING_TIP_%02d_DESC", mTipIndex + 1);
    return mTipsDesc;
}

// 0x838B3BE0
void BackEndState_LoadingController::OnEnter()
{
    FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_CONTROLLER);
    OpenScreen(FE::eSk8FEScreenState_Loading_Controller, NULL);
}

// 0x838B3C28
BackEndState_LoadingQuick::BackEndState_LoadingQuick()
{
}

// 0x838B3C68
void BackEndState_LoadingQuick::OnIntroDone()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.ResetTransitionFlags();
}

// 0x838B3C98
void BackEndState_LoadingQuick::OnLeave()
{
    mTeleportAudioType = eTeleportAudio_Default;
    CloseScreen(true);
}

// 0x838B3CE0
void BackEndState_LoadingQuick::OnEnter()
{
    switch (mTeleportAudioType)
    {
    case eTeleportAudio_Train:
        FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_TRAIN);
        break;
    default:
        FE::GlobalFEPlaySound(FE::FE_SOUND_LOADING_QUICK);
        break;
    }
    OpenScreen(FE::eSk8FEScreenState_Loading_Quick, NULL);
}

// 0x838B3D50
void BackEndState_LoadingQuick::SetTeleportAudioType(BackEndState_LoadingQuick::eTeleportAudioType type)
{
    mTeleportAudioType = type;
}

// 0x838B3D68
void BackEndState_LoadingController::OnLeave()
{
    CloseScreen(true);
    FE::AptIntegration &aptInt = SingletonHolder<FE::AptIntegration, DynamicMemorySingletonTypeTraits<FE::AptIntegration> >::Get();
    aptInt.CallFunction(FE::eASCall_EnableBackground, false, NULL, NULL, 0, "false");
}

// 0x838B3DD8
void BackEndState_ComingSoon::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_ComingSoon, NULL);
}

// 0x838B3E18
void BackEndState_ComingSoon::OnOutroDone()
{
}

// 0x838B3E20
void BackEndState_ComingSoon::OnLeave()
{
    CloseScreen(true);
}

} // namespace Sk8
