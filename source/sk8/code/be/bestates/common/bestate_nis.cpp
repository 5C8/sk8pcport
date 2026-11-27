// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_NIS: the HUD screens shown over NIS sequences (spot found, pro bios, sponsor logos, photos, tutorials).

#include "bestate_nis.h"

#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "sim/nismanager.h"
#include "sim/sim.h"

/// The NIS state table (BackEndState_NIS constructor): per NIS state, whether it shows a sponsor logo, the
/// sponsor's id and the state's screen on Xbox 360 and on PS3. ENTRY(state, isSponsor, sponsorId, screen360,
/// screenPS3) is applied to every row.
#define SK8_NIS_STATE_TABLE(ENTRY) \
    ENTRY(eSk8HUDNISState_Clear,                        false,  -1,  eSk8FEScreenState_Unknown,                      eSk8FEScreenState_Unknown) \
    ENTRY(eSk8HUDNISState_Test1,                        false,  -1,  eSk8FEScreenState_Unknown,                      eSk8FEScreenState_Unknown) \
    ENTRY(eSk8HUDNISState_SpotFound_BottomLeft,         false,  -1,  eSk8FEScreenState_SpotFound,                    eSk8FEScreenState_SpotFound) \
    ENTRY(eSk8HUDNISState_SpotFound_BottomRight,        false,  -1,  eSk8FEScreenState_SpotFound,                    eSk8FEScreenState_SpotFound) \
    ENTRY(eSk8HUDNISState_SpotFound_TopLeft,            false,  -1,  eSk8FEScreenState_SpotFound,                    eSk8FEScreenState_SpotFound) \
    ENTRY(eSk8HUDNISState_SpotFound_TopRight,           false,  -1,  eSk8FEScreenState_SpotFound,                    eSk8FEScreenState_SpotFound) \
    ENTRY(eSk8HUDNISState_SpotOwned_BottomLeft,         false,  -1,  eSk8FEScreenState_SpotOwned,                    eSk8FEScreenState_SpotOwned) \
    ENTRY(eSk8HUDNISState_SpotOwned_BottomRight,        false,  -1,  eSk8FEScreenState_SpotOwned,                    eSk8FEScreenState_SpotOwned) \
    ENTRY(eSk8HUDNISState_SpotOwned_TopLeft,            false,  -1,  eSk8FEScreenState_SpotOwned,                    eSk8FEScreenState_SpotOwned) \
    ENTRY(eSk8HUDNISState_SpotOwned_TopRight,           false,  -1,  eSk8FEScreenState_SpotOwned,                    eSk8FEScreenState_SpotOwned) \
    ENTRY(eSk8HUDNISState_ProBioInfoOverlay_Left,       false,  -1,  eSk8FEScreenState_Pro_Bio_Info,                 eSk8FEScreenState_Pro_Bio_Info) \
    ENTRY(eSk8HUDNISState_ProBioInfoOverlay_Right,      false,  -1,  eSk8FEScreenState_Pro_Bio_Info,                 eSk8FEScreenState_Pro_Bio_Info) \
    ENTRY(eSk8HUDNISState_ProChallengeIntro_Left,       false,  -1,  eSk8FEScreenState_Pro_Challenge,                eSk8FEScreenState_Pro_Challenge) \
    ENTRY(eSk8HUDNISState_ProChallengeIntro_Right,      false,  -1,  eSk8FEScreenState_Pro_Challenge,                eSk8FEScreenState_Pro_Challenge) \
    ENTRY(eSk8HUDNISState_SkateAcceptDeclineOverlay,    false,  -1,  eSk8FEScreenState_Unknown,                      eSk8FEScreenState_Unknown) \
    ENTRY(eSk8HUDNISState_Imagesize_DoublePage_Large,   false,  -1,  eSk8FEScreenState_Imagesize_DoublePage_Large,   eSk8FEScreenState_Imagesize_DoublePage_Large) \
    ENTRY(eSk8HUDNISState_Imagesize_FullPage_Tall,      false,  -1,  eSk8FEScreenState_Imagesize_FullPage_Tall,      eSk8FEScreenState_Imagesize_FullPage_Tall) \
    ENTRY(eSk8HUDNISState_Imagesize_HalfPage_Med,       false,  -1,  eSk8FEScreenState_Imagesize_HalfPage_Med,       eSk8FEScreenState_Imagesize_HalfPage_Med) \
    ENTRY(eSk8HUDNISState_Imagesize_QuarterPage_Small,  false,  -1,  eSk8FEScreenState_Imagesize_QuarterPage_Small,  eSk8FEScreenState_Imagesize_QuarterPage_Small) \
    ENTRY(eSk8HUDNISState_Imagesize_SBMCover,           false,  -1,  eSk8FEScreenState_Imagesize_SBMCover,           eSk8FEScreenState_Imagesize_SBMCover) \
    ENTRY(eSk8HUDNISState_Imagesize_ThrasherCover,      false,  -1,  eSk8FEScreenState_Imagesize_ThrasherCover,      eSk8FEScreenState_Imagesize_ThrasherCover) \
    ENTRY(eSk8HUDNISState_SponsorLogo_adidas,           true,   0,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_alien,            true,   1,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_almost,           true,   2,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_autobahn,         true,   3,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_baker,            true,   4,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_circa,            true,   5,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_dcshoes,          true,   6,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_destrocuto,       true,   7,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_emerica,          true,   8,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_enjoi,            true,   9,   eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_es,               true,   10,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_etnies,           true,   11,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_fallen,           true,   12,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_flip,             true,   13,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_girl,             true,   14,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_globe,            true,   15,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_gold,             true,   16,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_hubba,            true,   17,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_independent,      true,   18,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_ipath,            true,   19,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_lakai,            true,   20,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_momentum,         true,   21,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_mystery,          true,   22,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_nike,             true,   23,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_osiris,           true,   24,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_planb,            true,   25,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_real,             true,   26,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_royal,            true,   27,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_silver,           true,   28,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_spitfire,         true,   29,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_thunder,          true,   30,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_zero,             true,   31,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_XGames_MegaRamp_Intro,        false,  -1,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_XGames_StreetSkating_Intro,   false,  -1,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_Tutorial_Grind,               false,  -1,  eSk8FEScreenState_Tutorial_Grind,               eSk8FEScreenState_Tutorial_Grind_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_AdvancedFlips,       false,  -1,  eSk8FEScreenState_Tutorial_AdvancedFlips,       eSk8FEScreenState_Tutorial_AdvancedFlips_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_Airs,                false,  -1,  eSk8FEScreenState_Tutorial_Airs,                eSk8FEScreenState_Tutorial_Airs_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_Basics,              false,  -1,  eSk8FEScreenState_Tutorial_Basics,              eSk8FEScreenState_Tutorial_Basics_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_Prod,                false,  -1,  eSk8FEScreenState_Tutorial_Prod,                eSk8FEScreenState_Tutorial_Prod_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_Timing,              false,  -1,  eSk8FEScreenState_Tutorial_Timing,              eSk8FEScreenState_Tutorial_Timing_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_JDill,               false,  -1,  eSk8FEScreenState_Tutorial_JDill,               eSk8FEScreenState_Tutorial_JDill_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_DWay,                false,  -1,  eSk8FEScreenState_Tutorial_DWay,                eSk8FEScreenState_Tutorial_DWay_PS3) \
    ENTRY(eSk8HUDNISState_Take_Photo,                   false,  -1,  eSk8FEScreenState_PhotoTreatment,               eSk8FEScreenState_PhotoTreatment) \
    ENTRY(eSk8HUDNISState_SponsorLogo_bakerwheels,      true,   32,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_flipwheels,       true,   33,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_mysterywheels,    true,   34,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_planbwheels,      true,   35,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_zerowheels,       true,   36,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_Tutorial_MCarroll,            false,  -1,  eSk8FEScreenState_Tutorial_MCarroll,            eSk8FEScreenState_Tutorial_MCarroll_PS3) \
    ENTRY(eSk8HUDNISState_Tutorial_CHaslam,             false,  -1,  eSk8FEScreenState_Tutorial_CHaslam,             eSk8FEScreenState_Tutorial_CHaslam_PS3) \
    ENTRY(eSk8HUDNISState_SponsorLogo_venture,          true,   37,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_alienwheels,      true,   38,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_icecream,         true,   39,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_fillmore_wheels,  true,   40,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_blacklabel,       true,   41,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_chocolate,        true,   42,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_krooked,          true,   43,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_SponsorLogo_supra,            true,   44,  eSk8FEScreenState_SponsorLogo_Setup,            eSk8FEScreenState_SponsorLogo_Setup) \
    ENTRY(eSk8HUDNISState_NisOverlay_Left,              false,  -1,  eSk8FEScreenState_NIS_Overlay,                  eSk8FEScreenState_NIS_Overlay) \
    ENTRY(eSk8HUDNISState_NisOverlay_Right,             false,  -1,  eSk8FEScreenState_NIS_Overlay,                  eSk8FEScreenState_NIS_Overlay)

namespace Sk8 {

int BackEndState_NIS::mNumLoaded;
int BackEndState_NIS::mNumScreensToLoad;

// The asserts of PreloadNISStates and PreloadNISState spell eSk8HUDNISState_Max unqualified: in the be_lib
// unity build bestate.cpp's `using namespace FE;` (earlier in the unit) made it visible; this keeps the file
// compiling on its own.
using FE::eSk8HUDNISState_Max;

// 0x838A1120
BackEndState_NIS::BackEndState_NIS()
: BackEndState(),
  mNISState(FE::eSk8HUDNISState_Unknown),
  mReadyToSetScreenState(false),
  mLastScreenId(-1),
  mbSponsorReady(false),
  mNumBiosShown(0)
{
    mScreenMap.clear();
    mLoadedScreenIds.clear();
    mSponsorsToLoad.clear();

    int i = 0;
#define SK8_NIS_STATE_ENTRY(state, isSponsor, sponsorId, screen360, screenPS3) \
    mNISStateTable[i].mNISState = FE::state; \
    mNISStateTable[i].mIsSponsor = isSponsor; \
    mNISStateTable[i].mSponsorId = sponsorId; \
    mNISStateTable[i].m360Screen = FE::screen360; \
    mNISStateTable[i].mPS3Screen = FE::screenPS3; \
    i++;
    SK8_NIS_STATE_TABLE(SK8_NIS_STATE_ENTRY)
#undef SK8_NIS_STATE_ENTRY
}

#line 41
// 0x838A40E8
void BackEndState_NIS::OnEnter()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    // The X Games intros keep the HUD up (without the trick display); other NIS hide it.
    if (BE::MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_MegaRamp && BE::MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_StreetSkating)
    {
        fe.GetHudManager().Show(false);
    }
    else
    {
        fe.GetHudManager().Show(true);
        fe.GetHudManager().ShowTrickDisplay(false);
    }


    fe.GetSubtitler().EnableAutoTimeOut(false);
    fe.GetSubtitler().SetSubtitleBottom(false);
    OnScreenReady(-1);
}

// 0x838A4188
void BackEndState_NIS::OnLeave()
{
    OnLeaveState(mNISState);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetSubtitler().EnableAutoTimeOut(true);
}

// 0x838A41D0
bool BackEndState_NIS::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext && BE::MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_Photo) // not in a photo challenge
    {
        XCORE_PRINT("Scene", "[Scene] NIS skip request sent from BackEndState_NIS.\n");
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetNISManager().SkipNIS();
    }

    return false;
}
// 0x838A4260
void BackEndState_NIS::SetState(int state)
{
    OnLeaveState(mNISState);

    mNISState = static_cast<FE::eSk8HUDNISState>(state);

    // The photo treatment screen belongs to the HUD manager: record its id, no NIS preload owns it.
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    mScreenMap[FE::eSk8FEScreenState_PhotoTreatment] = fe.GetHudManager().GetPhotoTreatment();

    OnEnterState(mNISState);
}

// 0x838A42F0
void BackEndState_NIS::OnUpdate(unsigned int dT)
{
}


// 0x838A4300
void BackEndState_NIS::DeletePreloadedScreens()
{

    for (eastl::vector<int, eastl::allocator>::iterator iter = mLoadedScreenIds.begin(); iter != mLoadedScreenIds.end(); ++iter)
    {
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().DestroyScreen(*iter);
    }
    mNumLoaded = 0;
    mNumScreensToLoad = 0;
    mNumBiosShown = 0;


    mScreenMap.clear();
    mLoadedScreenIds.clear();
    mSponsorsToLoad.clear();
}


// 0x838A43C8
void BackEndState_NIS::OnEnterState(FE::eSk8HUDNISState state)
{
    if (state == FE::eSk8HUDNISState_Unknown || state == -1)
        return;

    XCORE_ASSERT(state >= 0 && state < FE::eSk8HUDNISState_Max);

    // Only the Xbox 360 screen is used here (m360Screen).
    FE::eSk8FEScreenState screenState = mNISStateTable[state].m360Screen;





    int screenId = -1;

    ScreenMap::iterator iter2 = mScreenMap.find(screenState);

    if (iter2 != mScreenMap.end())
        screenId = (*iter2).second;


    if (screenId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        switch (mNISState) // each screen's own Apt intro state (corner, side, sponsor logo frame)
        {
            case FE::eSk8HUDNISState_Clear:
            case FE::eSk8HUDNISState_Test1:
                break;

            case FE::eSk8HUDNISState_SpotFound_BottomLeft:
                fe.SetScreenState(screenId, 4);
                break;

            case FE::eSk8HUDNISState_SpotFound_BottomRight:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_SpotFound_TopLeft:
                fe.SetScreenState(screenId, 6);
                break;

            case FE::eSk8HUDNISState_SpotFound_TopRight:
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_SpotOwned_BottomLeft:
                fe.SetScreenState(screenId, 4);
                break;

            case FE::eSk8HUDNISState_SpotOwned_BottomRight:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_SpotOwned_TopLeft:
                fe.SetScreenState(screenId, 6);
                break;

            case FE::eSk8HUDNISState_SpotOwned_TopRight:
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_ProBioInfoOverlay_Left:
                ++mNumBiosShown;
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_ProBioInfoOverlay_Right:
                ++mNumBiosShown;
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_ProChallengeIntro_Left:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_ProChallengeIntro_Right:
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_SkateAcceptDeclineOverlay:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_adidas:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_alien:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_almost:
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_autobahn:
                fe.SetScreenState(screenId, 3);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_baker:
                fe.SetScreenState(screenId, 4);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_circa:
                fe.SetScreenState(screenId, 5);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_dcshoes:
                fe.SetScreenState(screenId, 6);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_destrocuto:
                fe.SetScreenState(screenId, 7);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_emerica:
                fe.SetScreenState(screenId, 8);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_enjoi:
                fe.SetScreenState(screenId, 9);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_es:
                fe.SetScreenState(screenId, 10);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_etnies:
                fe.SetScreenState(screenId, 11);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_fallen:
                fe.SetScreenState(screenId, 12);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_flip:
                fe.SetScreenState(screenId, 13);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_girl:
                fe.SetScreenState(screenId, 14);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_globe:
                fe.SetScreenState(screenId, 15);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_gold:
                fe.SetScreenState(screenId, 16);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_hubba:
                fe.SetScreenState(screenId, 17);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_independent:
                fe.SetScreenState(screenId, 18);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_ipath:
                fe.SetScreenState(screenId, 19);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_lakai:
                fe.SetScreenState(screenId, 20);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_momentum:
                fe.SetScreenState(screenId, 21);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_mystery:
                fe.SetScreenState(screenId, 22);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_nike:
                fe.SetScreenState(screenId, 23);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_osiris:
                fe.SetScreenState(screenId, 24);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_planb:
                fe.SetScreenState(screenId, 25);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_real:
                fe.SetScreenState(screenId, 26);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_royal:
                fe.SetScreenState(screenId, 27);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_silver:
                fe.SetScreenState(screenId, 28);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_spitfire:
                fe.SetScreenState(screenId, 29);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_thunder:
                fe.SetScreenState(screenId, 30);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_zero:
                fe.SetScreenState(screenId, 31);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_bakerwheels:
                fe.SetScreenState(screenId, 32);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_flipwheels:
                fe.SetScreenState(screenId, 33);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_mysterywheels:
                fe.SetScreenState(screenId, 34);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_planbwheels:
                fe.SetScreenState(screenId, 35);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_zerowheels:
                fe.SetScreenState(screenId, 36);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_venture:
                fe.SetScreenState(screenId, 37);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_alienwheels:
                fe.SetScreenState(screenId, 38);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_icecream:
                fe.SetScreenState(screenId, 39);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_fillmore_wheels:
                fe.SetScreenState(screenId, 40);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_blacklabel:
                fe.SetScreenState(screenId, 41);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_chocolate:
                fe.SetScreenState(screenId, 42);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_krooked:
                fe.SetScreenState(screenId, 43);
                break;

            case FE::eSk8HUDNISState_SponsorLogo_supra:
                fe.SetScreenState(screenId, 44);
                break;

            case FE::eSk8HUDNISState_Imagesize_DoublePage_Large:
            case FE::eSk8HUDNISState_Imagesize_FullPage_Tall:
            case FE::eSk8HUDNISState_Imagesize_HalfPage_Med:
            case FE::eSk8HUDNISState_Imagesize_QuarterPage_Small:
            case FE::eSk8HUDNISState_Imagesize_SBMCover:
            case FE::eSk8HUDNISState_Imagesize_ThrasherCover:
            case FE::eSk8HUDNISState_XGames_MegaRamp_Intro:
            case FE::eSk8HUDNISState_XGames_StreetSkating_Intro:
            case FE::eSk8HUDNISState_Take_Photo:
                FE::GlobalFEPlaySound(FE::FE_SOUND_PHOTO_CELEB);
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_Tutorial_Grind:
            case FE::eSk8HUDNISState_Tutorial_AdvancedFlips:
            case FE::eSk8HUDNISState_Tutorial_Airs:
            case FE::eSk8HUDNISState_Tutorial_Basics:
            case FE::eSk8HUDNISState_Tutorial_Prod:
            case FE::eSk8HUDNISState_Tutorial_Timing:
            case FE::eSk8HUDNISState_Tutorial_JDill:
            case FE::eSk8HUDNISState_Tutorial_DWay:
            case FE::eSk8HUDNISState_Tutorial_MCarroll:
            case FE::eSk8HUDNISState_Tutorial_CHaslam:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_NisOverlay_Left:
                fe.SetScreenState(screenId, 0);
                break;

            case FE::eSk8HUDNISState_NisOverlay_Right:
                fe.SetScreenState(screenId, 1);
        }
    }
}





































































































































// 0x838A4B48
void BackEndState_NIS::OnLeaveState(FE::eSk8HUDNISState state)
{
    if (state == FE::eSk8HUDNISState_Unknown || state == -1)
        return;

    XCORE_ASSERT(state >= 0 && state < FE::eSk8HUDNISState_Max);


    FE::eSk8FEScreenState screenState = mNISStateTable[state].m360Screen;





    int screenId = -1;

    ScreenMap::iterator iter2 = mScreenMap.find(screenState);

    if (iter2 != mScreenMap.end())
        screenId = (*iter2).second;


    if (screenId != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        switch (mNISState) // each screen's own Apt outro state
        {
            case FE::eSk8HUDNISState_Clear:
            case FE::eSk8HUDNISState_Test1:
                break;

            case FE::eSk8HUDNISState_SpotFound_BottomLeft:
                fe.SetScreenState(screenId, 5);
                break;

            case FE::eSk8HUDNISState_SpotFound_BottomRight:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_SpotFound_TopLeft:
                fe.SetScreenState(screenId, 7);
                break;

            case FE::eSk8HUDNISState_SpotFound_TopRight:
                fe.SetScreenState(screenId, 3);
                break;

            case FE::eSk8HUDNISState_SpotOwned_BottomLeft:
                fe.SetScreenState(screenId, 5);
                break;

            case FE::eSk8HUDNISState_SpotOwned_BottomRight:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_SpotOwned_TopLeft:
                fe.SetScreenState(screenId, 7);
                break;

            case FE::eSk8HUDNISState_SpotOwned_TopRight:
                fe.SetScreenState(screenId, 3);
                break;

            case FE::eSk8HUDNISState_ProBioInfoOverlay_Left:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_ProBioInfoOverlay_Right:
                fe.SetScreenState(screenId, 3);
                break;

            case FE::eSk8HUDNISState_ProChallengeIntro_Left:
                fe.SetScreenState(screenId, 1);
                break;

            case FE::eSk8HUDNISState_ProChallengeIntro_Right:
                fe.SetScreenState(screenId, 3);
                break;

            case FE::eSk8HUDNISState_SkateAcceptDeclineOverlay:
                break;

            case FE::eSk8HUDNISState_SponsorLogo_adidas:
            case FE::eSk8HUDNISState_SponsorLogo_alien:
            case FE::eSk8HUDNISState_SponsorLogo_almost:
            case FE::eSk8HUDNISState_SponsorLogo_autobahn:
            case FE::eSk8HUDNISState_SponsorLogo_baker:
            case FE::eSk8HUDNISState_SponsorLogo_circa:
            case FE::eSk8HUDNISState_SponsorLogo_dcshoes:
            case FE::eSk8HUDNISState_SponsorLogo_destrocuto:
            case FE::eSk8HUDNISState_SponsorLogo_emerica:
            case FE::eSk8HUDNISState_SponsorLogo_enjoi:
            case FE::eSk8HUDNISState_SponsorLogo_es:
            case FE::eSk8HUDNISState_SponsorLogo_etnies:
            case FE::eSk8HUDNISState_SponsorLogo_fallen:
            case FE::eSk8HUDNISState_SponsorLogo_flip:
            case FE::eSk8HUDNISState_SponsorLogo_girl:
            case FE::eSk8HUDNISState_SponsorLogo_globe:
            case FE::eSk8HUDNISState_SponsorLogo_gold:
            case FE::eSk8HUDNISState_SponsorLogo_hubba:
            case FE::eSk8HUDNISState_SponsorLogo_independent:
            case FE::eSk8HUDNISState_SponsorLogo_ipath:
            case FE::eSk8HUDNISState_SponsorLogo_lakai:
            case FE::eSk8HUDNISState_SponsorLogo_momentum:
            case FE::eSk8HUDNISState_SponsorLogo_mystery:
            case FE::eSk8HUDNISState_SponsorLogo_nike:
            case FE::eSk8HUDNISState_SponsorLogo_osiris:
            case FE::eSk8HUDNISState_SponsorLogo_planb:
            case FE::eSk8HUDNISState_SponsorLogo_real:
            case FE::eSk8HUDNISState_SponsorLogo_royal:
            case FE::eSk8HUDNISState_SponsorLogo_silver:
            case FE::eSk8HUDNISState_SponsorLogo_spitfire:
            case FE::eSk8HUDNISState_SponsorLogo_thunder:
            case FE::eSk8HUDNISState_SponsorLogo_zero:
            case FE::eSk8HUDNISState_SponsorLogo_bakerwheels:
            case FE::eSk8HUDNISState_SponsorLogo_flipwheels:
            case FE::eSk8HUDNISState_SponsorLogo_mysterywheels:
            case FE::eSk8HUDNISState_SponsorLogo_planbwheels:
            case FE::eSk8HUDNISState_SponsorLogo_zerowheels:
            case FE::eSk8HUDNISState_SponsorLogo_venture:
            case FE::eSk8HUDNISState_SponsorLogo_alienwheels:
            case FE::eSk8HUDNISState_SponsorLogo_icecream:
            case FE::eSk8HUDNISState_SponsorLogo_fillmore_wheels:
            case FE::eSk8HUDNISState_SponsorLogo_blacklabel:
            case FE::eSk8HUDNISState_SponsorLogo_chocolate:
            case FE::eSk8HUDNISState_SponsorLogo_krooked:
            case FE::eSk8HUDNISState_SponsorLogo_supra:
                fe.SetScreenState(screenId, 50);
                break;

            case FE::eSk8HUDNISState_Imagesize_DoublePage_Large:
            case FE::eSk8HUDNISState_Imagesize_FullPage_Tall:
            case FE::eSk8HUDNISState_Imagesize_HalfPage_Med:
            case FE::eSk8HUDNISState_Imagesize_QuarterPage_Small:
            case FE::eSk8HUDNISState_Imagesize_SBMCover:
            case FE::eSk8HUDNISState_Imagesize_ThrasherCover:
            case FE::eSk8HUDNISState_XGames_MegaRamp_Intro:
            {
                int Hud = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesMegarampChallenge);
                fe.SetScreenState(Hud, 2);
            }
                break;

            case FE::eSk8HUDNISState_XGames_StreetSkating_Intro:
            {
                int Hud = fe.GetHudManager().GetHUD(FE::HudManager::eChallengeHud_XGamesStreetSkatingChallenge);
                fe.SetScreenState(Hud, 2);
            }
                break;

            case FE::eSk8HUDNISState_Tutorial_Grind:
            case FE::eSk8HUDNISState_Tutorial_AdvancedFlips:
            case FE::eSk8HUDNISState_Tutorial_Airs:
            case FE::eSk8HUDNISState_Tutorial_Basics:
            case FE::eSk8HUDNISState_Tutorial_Prod:
            case FE::eSk8HUDNISState_Tutorial_Timing:
            case FE::eSk8HUDNISState_Tutorial_JDill:
            case FE::eSk8HUDNISState_Tutorial_DWay:
            case FE::eSk8HUDNISState_Take_Photo:
            case FE::eSk8HUDNISState_Tutorial_MCarroll:
            case FE::eSk8HUDNISState_Tutorial_CHaslam:
                break;

            case FE::eSk8HUDNISState_NisOverlay_Left:
                fe.SetScreenState(screenId, 2);
                break;

            case FE::eSk8HUDNISState_NisOverlay_Right:
                fe.SetScreenState(screenId, 3);
        }
    }





































    mNISState = FE::eSk8HUDNISState_Unknown;
}

// 0x838A4F50
void BackEndState_NIS::PreloadNISStates(const eastl::vector<enum FE::eSk8HUDNISState, eastl::allocator> &nisStates)
{
    // Preload the coming NIS's screens and sponsor logos; unload the loaded screens it does not use.
    SetupNISOverlayPreload(nisStates.size());

    // Every loaded screen starts out as one to unload.
    ScreenMap unloadVector;
    for (ScreenMap::iterator iter = mScreenMap.begin(); iter != mScreenMap.end(); ++iter)
    {

        unloadVector[iter->first] = 1;
    }


    mSponsorsToLoad.clear();
    mbSponsorReady = true;
    for (eastl::vector<enum FE::eSk8HUDNISState, eastl::allocator>::const_iterator iter = nisStates.begin(); iter != nisStates.end(); ++iter)
    {
        FE::eSk8HUDNISState nisState = *iter;

        if (mNISStateTable[nisState].mIsSponsor)
        {
            mSponsorsToLoad.push_back(mNISStateTable[nisState].mSponsorId);
        }
    }

    if (mSponsorsToLoad.size() != 0)
    {
        mbSponsorReady = false; // the sponsor logo screen reports ready itself (SponsorReady)


        ScreenMap::iterator sponsorIter = mScreenMap.find(FE::eSk8FEScreenState_SponsorLogo_Setup);
        if (sponsorIter != mScreenMap.end())
        {
            int sponsorScreenId = sponsorIter->second;
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(sponsorScreenId, 100);
        }
    }

    mNumBiosShown = 0;


    for (eastl::vector<enum FE::eSk8HUDNISState, eastl::allocator>::const_iterator iter = nisStates.begin(); iter != nisStates.end(); ++iter)
    {
        FE::eSk8HUDNISState nisState = *iter;
        XCORE_ASSERT(nisState >= 0 && nisState < eSk8HUDNISState_Max);

        PreloadNISState(nisState);

        // A screen the new states use stays loaded.

        FE::eSk8FEScreenState screenState = mNISStateTable[nisState].m360Screen;



        ScreenMap::iterator iter2 = unloadVector.find(screenState);
        if (iter2 != unloadVector.end())
        {
            unloadVector.erase(iter2);
        }
    }


    for (ScreenMap::iterator iter = unloadVector.begin(); iter != unloadVector.end(); ++iter)
    {
        UnloadScreen((*iter).first);
    }
}

// 0x838A5280
void BackEndState_NIS::UnloadScreen(FE::eSk8FEScreenState screenState)
{
    // Not the photo treatment screen: the HUD owns it.
    if (screenState == FE::eSk8FEScreenState_PhotoTreatment)
        return;




    ScreenMap::iterator iter2 = mScreenMap.find(screenState);
    if (iter2 == mScreenMap.end())
        return;





    int screenID = iter2->second;
    mScreenMap.erase(iter2);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().DestroyScreen(screenID);


    for (eastl::vector<int, eastl::allocator>::iterator iter3 = mLoadedScreenIds.begin(); iter3 != mLoadedScreenIds.end(); ++iter3)
    {
        if (*iter3 == screenID)
        {
            mLoadedScreenIds.erase(iter3);
            break;
        }
    }
}

// 0x838A53A8
void BackEndState_NIS::PreloadNISState(FE::eSk8HUDNISState nisState)
{
    XCORE_ASSERT(nisState >= 0 && nisState < eSk8HUDNISState_Max);


    FE::eSk8FEScreenState screenState = mNISStateTable[nisState].m360Screen;

    // A state without a screen, or with the HUD's photo treatment screen, counts as loaded at once.


    if (screenState == FE::eSk8FEScreenState_Unknown || screenState == FE::eSk8FEScreenState_PhotoTreatment)
    {
        mNumLoaded++;
        CheckLoadComplete();
    }
    else
    {
        OpenScreen(nisState, screenState);
    }
}
// 0x838A5470
void BackEndState_NIS::CheckLoadComplete()
{

    if (mNumLoaded == mNumScreensToLoad && mbSponsorReady)
    {

        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetNISManager().FEPreloaded();

        mNumScreensToLoad = 0;
    }
}
// 0x838A54E0
void BackEndState_NIS::OpenScreen(FE::eSk8HUDNISState nisState, FE::eSk8FEScreenState screen)
{



    ScreenMap::iterator iter = mScreenMap.find(screen);

    if (iter != mScreenMap.end())
    {

        mNumLoaded++;
        CheckLoadComplete();

        return;
    }

    // -1 until OnLoaded has the screen's id.
    mScreenMap[screen] = -1;

    FE::sScreenCallBack screencallback;
    screencallback.SetIdReference(&mLastScreenId);


    screencallback.SetLoadedCallBack(OnLoaded);

    tScreenObj *screenPtr = new (kMemCategory_BE, "NIS_screen_wrapper", 1) tScreenObj;
    screenPtr->state = screen;

    screencallback.SetCallBackObject(screenPtr);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().OpenScreen(screen, &screencallback, FE::DEFAULT_SCREEN_LAYER);
}
// 0x838A5610
void BackEndState_NIS::OnLoaded(int screenId, void *pObject)
{

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BackEndState_NIS *beNIS = static_cast<BackEndState_NIS *>(be.GetBackEndState(FE::eSk8HUDState_NIS));

    tScreenObj *screenPtr = static_cast<tScreenObj *>(pObject);

    beNIS->MarkAsLoaded(screenPtr->state, screenId);

    delete screenPtr;
}
// 0x838A5678
void BackEndState_NIS::SetupNISOverlayPreload(int numOverlays)
{

    mNumLoaded = 0;
    mNumScreensToLoad = numOverlays;
}
// 0x838A56A8
void BackEndState_NIS::MarkAsLoaded(FE::eSk8FEScreenState screen, int screenId)
{
    mScreenMap[screen] = screenId;

    mLoadedScreenIds.push_back(screenId);
    mNumLoaded++;

    CheckLoadComplete();
}

} // namespace Sk8
