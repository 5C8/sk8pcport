// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LogBook: the scrapbook log book (coverage, records, past events, injury log).

#include "bestate_logbook.h"

#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/skateshop/bestate_shopmagazines.h"
#include "be/map/be_logbook.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {

/// Screen states of the log book screen (FrontEndManager::SetScreenState).
enum
{
    kLogBookScreen_TableOfContents = 0,
    kLogBookScreen_CoverageMenu = 1,
    kLogBookScreen_RecordsMenu = 2,
    kLogBookScreen_EventsMenu = 3,
    kLogBookScreen_CoverageSkater = 4,
    kLogBookScreen_CoverageThrasher = 5,
    kLogBookScreen_CoverageMenuSkater = 6,     // coverage menu, Skater magazine highlighted
    kLogBookScreen_CoverageMenuThrasher = 7,   // coverage menu, Thrasher magazine highlighted
    kLogBookScreen_Statistics = 8,
    kLogBookScreen_PersonalBests = 9,
    kLogBookScreen_Milestones = 10,
    kLogBookScreen_Events = 11,
    kLogBookScreen_InjuryLog = 12,
    kLogBookScreen_StartingChallenge = 100     // a past challenge is being started
};

/// Entries of the table of contents and of the records menu (OnMenuSelect index).
enum
{
    kLogBookContents_Coverage = 0,
    kLogBookContents_Records = 1,
    kLogBookContents_Events = 2,
    kLogBookContents_InjuryLog = 3,

    kLogBookRecords_PersonalBests = 0,
    kLogBookRecords_Milestones = 1,
    kLogBookRecords_Statistics = 2
};

/// The "yes" button of the past challenge confirmation popup.
enum { kLogBookPopup_Yes = 1 };

#line 17
// 0x838D1970
void BackEndState_LogBook::OnEnter()
{
    mActionDone = false;
    mLogBookState = eLogBookState_TableOfContents;
    BE::LogBookBackend *pLbbe = static_cast<BE::LogBookBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK));
    mCoverageStatus = pLbbe->GetCoverageStatus();

    OpenScreen(FE::eSk8FEScreenState_Logbook_Front, NULL);
}


// 0x838D19E8
void BackEndState_LogBook::OnLoaded()
{
    mLogBookCoverageState = eLogBookCoverageState_Skater;

    SetLogBookState(eLogBookState_TableOfContents);
}

// 0x838D1A20
void BackEndState_LogBook::OnLeave()
{
    CloseScreen(false);
}

// 0x838D1A60
void BackEndState_LogBook::OnOutroDone()
{
    if (mActionDone)
    {
        cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_Screen);
        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetBroadcaster().SendMsg(msgActionDone);
    }
}
/// Back: goes up one log book page; from the table of contents it leaves the log book.
// 0x838D1AC8
void BackEndState_LogBook::GotoPreviousLogBookState()
{
    StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    switch (mLogBookState)
    {
    case eLogBookState_TableOfContents:
        beState.PopState();
        mActionDone = true;
        break;

    case eLogBookState_CoverageMenu:
    case eLogBookState_RecordsMenu:
    case eLogBookState_EventsMenu:
    case eLogBookState_InjuryLog:
        SetLogBookState(eLogBookState_TableOfContents);
        break;

    case eLogBookState_Coverage:
        // With coverage in one magazine only, the coverage menu was skipped.
        if (mCoverageStatus == BE::eCoverageStatus_OnlySkater || mCoverageStatus == BE::eCoverageStatus_OnlyThrasher)
        {
            SetLogBookState(eLogBookState_TableOfContents);
        }
        else
        {
            SetLogBookState(eLogBookState_CoverageMenu);
        }
        break;

    case eLogBookState_Statistics:
    case eLogBookState_PersonalBests:
    case eLogBookState_Milestones:
        SetLogBookState(eLogBookState_RecordsMenu);
        break;

    case eLogBookState_Events:
        SetLogBookState(eLogBookState_EventsMenu);
        break;
    }
}













/// Shows a log book page.
// 0x838D1BD0
void BackEndState_LogBook::SetLogBookState(BackEndState_LogBook::eLogBookState logbookstate)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    mLogBookState = logbookstate;

    switch (mLogBookState)
    {
    case eLogBookState_TableOfContents:
        fe.SetScreenState(mScreenId, kLogBookScreen_TableOfContents);
        break;

    case eLogBookState_CoverageMenu:
        fe.SetScreenState(mScreenId, kLogBookScreen_CoverageMenu);
        break;

    case eLogBookState_RecordsMenu:
        fe.SetScreenState(mScreenId, kLogBookScreen_RecordsMenu);
        break;

    case eLogBookState_EventsMenu:
        fe.SetScreenState(mScreenId, kLogBookScreen_EventsMenu);
        break;

    case eLogBookState_Coverage:
        if (mLogBookCoverageState == eLogBookCoverageState_Skater)
        {
            fe.SetScreenState(mScreenId, kLogBookScreen_CoverageSkater);
        }
        else
        {
            fe.SetScreenState(mScreenId, kLogBookScreen_CoverageThrasher);
        }
        break;

    case eLogBookState_Statistics:
        fe.SetScreenState(mScreenId, kLogBookScreen_Statistics);
        break;

    case eLogBookState_PersonalBests:
        fe.SetScreenState(mScreenId, kLogBookScreen_PersonalBests);
        break;

    case eLogBookState_Milestones:
        fe.SetScreenState(mScreenId, kLogBookScreen_Milestones);
        break;

    case eLogBookState_Events:
        fe.SetScreenState(mScreenId, kLogBookScreen_Events);
        break;

    case eLogBookState_InjuryLog:
        fe.SetScreenState(mScreenId, kLogBookScreen_InjuryLog);
        break;
    }
}
























/// Opens the page of the selected table of contents or records entry; selecting a past event shows
/// the events page from its first entry. Coverage goes straight to the magazine when only one has any.
// 0x838D1D78
void BackEndState_LogBook::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    switch (mLogBookState)
    {
    case eLogBookState_TableOfContents:
        if (index == kLogBookContents_Coverage)
        {
            if (mCoverageStatus == BE::eCoverageStatus_MoreThanOne)
            {
                SetLogBookState(eLogBookState_CoverageMenu);
            }
            else if (mCoverageStatus == BE::eCoverageStatus_OnlySkater)
            {
                mLogBookCoverageState = eLogBookCoverageState_Skater;
                SetLogBookState(eLogBookState_Coverage);
            }
            else if (mCoverageStatus == BE::eCoverageStatus_OnlyThrasher)
            {
                mLogBookCoverageState = eLogBookCoverageState_Thrasher;
                SetLogBookState(eLogBookState_Coverage);
            }
        }

        if (index == kLogBookContents_Records)
        {
            SetLogBookState(eLogBookState_RecordsMenu);
        }

        if (index == kLogBookContents_Events)
        {
            SetLogBookState(eLogBookState_EventsMenu);
        }

        if (index == kLogBookContents_InjuryLog)
        {
            SetLogBookState(eLogBookState_InjuryLog);
        }
        break;

    case eLogBookState_RecordsMenu:
        if (index == kLogBookRecords_PersonalBests)
        {
            SetLogBookState(eLogBookState_PersonalBests);
        }

        if (index == kLogBookRecords_Milestones)
        {
            SetLogBookState(eLogBookState_Milestones);
        }

        if (index == kLogBookRecords_Statistics)
        {
            BE::StatsBackEnd *statsBackEnd = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
            statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Looking_at_Stats, 1.0f, false);
            SetLogBookState(eLogBookState_Statistics);
        }
        break;

    case eLogBookState_EventsMenu:
        mSelectedEventIndex = 0;
        SetLogBookState(eLogBookState_Events);
        break;
    }
}


















/// Coverage menu: up/down pick the magazine, A opens it. Events page: A on a completed past event asks
/// to play it again (or says it cannot be started now). Back goes up one page; the map button goes to
/// the map screen.
/// \return  false: the input is never consumed.
// 0x838D1F30
bool BackEndState_LogBook::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (!mbAllowInput)
        return false;

    if (mLogBookState == eLogBookState_CoverageMenu)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        if (keycode == FE::eAptInput_AptUp)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LOGBOOK_UPDOWN);
            mLogBookCoverageState = eLogBookCoverageState_Skater;
            fe.SetScreenState(mScreenId, kLogBookScreen_CoverageMenuSkater);
            return false;
        }
        else if (keycode == FE::eAptInput_AptDown)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LOGBOOK_UPDOWN);
            mLogBookCoverageState = eLogBookCoverageState_Thrasher;
            fe.SetScreenState(mScreenId, kLogBookScreen_CoverageMenuThrasher);
            return false;
        }
        else if (keycode == FE::eAptInput_AptNext)
        {
            FE::GlobalFEPlaySound(FE::FE_SOUND_LOGBOOK_SELECT);
            SetLogBookState(eLogBookState_Coverage);
            return false;
        }
    }
    else if (mLogBookState == eLogBookState_Events)
    {
        BE::LogBookBackend *logBookBE = static_cast<BE::LogBookBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK));
        if (keycode == FE::eAptInput_AptNext && logBookBE->GetMissionStatus(logBookBE->GetMissionType(), mSelectedEventIndex))
        {
            if (SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().CanStartMainChallenge())
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                fe.OpenPopup(FE::eSk8FEPopup_ConfirmPastChallengePlay, this, ConfirmChallengeCallback);
            }
            else
            {
                FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
                fe.OpenPopup(FE::eSk8FEPopup_ErrorPastChallengePlay);
            }
            return false;
        }
    }

    switch (keycode)
    {
    case FE::eAptInput_AptPrevious:
        FE::GlobalFEPlaySound(FE::FE_SOUND_LOGBOOK_BACK);
        GotoPreviousLogBookState();
        break;

    case FE::eAptInput_AptRShift2:
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().SetState(FE::eSk8HUDState_MapScreenMain, -1);
        break;
    }

    return false;
}


















/// The coverage entry of the table of contents is disabled while there is no coverage.
// 0x838D2168
bool BackEndState_LogBook::OnMenuGetItemEnabled(int menuId, int index)
{
    switch (mLogBookState)
    {
    case eLogBookState_TableOfContents:
        if (index == kLogBookContents_Coverage && mCoverageStatus == BE::eCoverageStatus_NoCoverage)
        {
            return false;
        }
        return true;
    }

    return true;
}




// 0x838D21C8
void BackEndState_LogBook::SetSelectedPastEventIndex(int index)
{
    mSelectedEventIndex = index;
}


// 0x838D21E0
void BackEndState_LogBook::ConfirmChallengeCallback(int popupid, int index, void *pObject)
{
    BackEndState_LogBook *me = static_cast<BackEndState_LogBook *>(pObject);
    switch (index)
    {
    default:
        break;

    case kLogBookPopup_Yes:
        {
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe.SetScreenState(me->mScreenId, kLogBookScreen_StartingChallenge);

            BE::LogBookBackend *logBookBE = static_cast<BE::LogBookBackend *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK));
            unsigned __int64 key = logBookBE->GetMissionChallengeId(logBookBE->GetMissionType(), me->mSelectedEventIndex);
            ChallengeRuntime::cActivity *activity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
            XCORE_ASSERT(activity);

            if (activity)
            {
                if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted(key))
                {
                    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
                    gameBackEnd->SetLocationName(activity->Location().LocationName);
                    gameBackEnd->SetChallengeKey(key);

                    BE::MissionBackEndManager::SetSignupMissionKey(key);

                    BE::MissionBackEndManager::SetLogbookReplayFlag(true);

                    if (activity->ChallengeType() != Challenge::eChallengeTypes_Film)
                    {
                        const char *logbookLocationName = NULL;
                        Challenge::tLocationID teleportLocationID;
                        bool valid = activity->MapStartLocation(teleportLocationID);
                        if (valid == true && teleportLocationID.LocationName != NULL && rw::core::stdc::StringLength(teleportLocationID.LocationName) != 0)
                        {
                            logbookLocationName = teleportLocationID.LocationName;
                        }
                        else
                        {
                            const Challenge::tLocationID &location = activity->Location();
                            logbookLocationName = location.LocationName;
                        }


                        XCORE_ASSERT(logbookLocationName != 0);

                        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation(logbookLocationName));
                    }
                    else
                    {
                        // Film challenges are started where the player stands.
                        SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().StartMainChallenge(key);
                    }

                    Challenge::cChallengeCharacterManager &characterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetCharacterManager();
                    characterManager.AddActivityToPassedList(activity);

                    FE::GlobalFEPlaySound(FE::FE_SOUND_LOGBOOK_SELECT);

                    StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
                    beState.PopToState(FE::eSk8HUDState_Idle);
                }
            }
        }
        break;
    }
}


// 0x838D24E8
void BackEndState_LogBook::LoadCoveragePhoto(BackEndState_LogBook::eLogBookCoverageState path, int coverageIndex)
{
    // Show an unlocked magazine cover: decode the coverage photo the profile keeps, make it a texture and
    // show it as the front-end picture, cropped to the cover's aspect.
    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));

    // The Skater (SBM) covers follow the Thrasher ones in eUNLOCK_COVERAGETYPES.
    BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES coverageType = static_cast<BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES>(path == eLogBookCoverageState_Skater ? coverageIndex + BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI : coverageIndex);

    if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_COVERAGE, coverageType))
        return;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_BE);
    JPEG::tImageData imgData;
    assman::cAssetID assetID;

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BackEndState_ShopMagazines *be_ssm = static_cast<BackEndState_ShopMagazines *>(be.GetBackEndState(FE::eSk8HUDState_SkateShopMagazines));

    float width = 0.0f;
    float height = 0.0f;

    float pictureWidth = 640.0f;
    float pictureHeight = 360.0f;

    bool bOKAY = JPEG::ReadJPEG(profileBackEnd->GetMagazineCoveragePhotoBuffer(coverageType), profileBackEnd->GetMagazineCoveragePhotoBufferSize(coverageType), imgData, allocator, true);
    XCORE_ASSERT(bOKAY);
    be_ssm->GetMagCoverWidthHeight(coverageType, width, height);

    bool bOk = Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, kMemCategory_FE);

    XCORE_ASSERT(bOk);
    // Width of the cover at the picture's height; the texture is cropped evenly left and right to it.
    float scaledWidth = (height / pictureHeight) * pictureWidth;

    rw::math::vpu::Vector2 uv0((1.0f - width / scaledWidth) * 0.5f, 0.0f);
    rw::math::vpu::Vector2 uv1(1.0f - (1.0f - width / scaledWidth) * 0.5f, 0.0f);
    rw::math::vpu::Vector2 uv2(1.0f - (1.0f - width / scaledWidth) * 0.5f, 1.0f);
    rw::math::vpu::Vector2 uv3((1.0f - width / scaledWidth) * 0.5f, 1.0f);

    fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromAsset(assetID, pictureWidth, pictureHeight, uv0, uv1, uv2, uv3));

    // The texture asset holds its own copy of the pixels.
    delete[] imgData.data;

    fePic->Setup(1);
}

} // namespace Sk8
