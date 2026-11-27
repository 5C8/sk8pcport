// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SidekickCmdTranslator: Apt command translator of the sidekick (the in-game phone): messenger and
/// profile switches, online challenge lists, my media and community media browsing, the homepage, progression
/// levels, incoming calls and the sidekick popups.

#include "sidekickcmdtranslator.h"

#include "aptvaluefactory.h"
#include "netattributes.h"
#include "netchallenge.h"
#include "be/be_game.h"
#include "be/be_replay.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "generated/attribsys/classes/challenges.h"
#include "juice/juiceskatefemanager.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"
#include "net/xbox2/netutil.h"
#include "scaffold/attrib/attribsysutils.h"

#include <string.h>

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Juice front-end manager singleton (menu analytics).
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;

#if defined(SK8_PC)
/// PC: a saved media file's display name, the browser file name past its prefix of skip characters, copied
/// to out (at most outSize - 1 characters; empty when the name is not longer than the prefix). The binary
/// adds the prefix length to the name pointer unchecked; ProfileBackEnd clears only the first character of
/// an unused entry's 64-character name, so for an empty slot that pointer ran into stale heap bytes. On the
/// photo save slot screen GetLocalizedNameOfMediaSelected then formatted thousands of them into its 512-byte
/// stack buffer and overwrote main()'s PCExecutionMan (timer thread crash, "pick a photo in a challenge").
static const char *PcMediaNameAfterPrefix(const char *fileName, int skip, char *out, size_t outSize)
{
    const size_t length = strnlen(fileName, 64);
    size_t count = 0;
    if (skip >= 0 && static_cast<size_t>(skip) < length)
    {
        count = length - skip;
        if (count > outSize - 1)
        {
            count = outSize - 1;
        }
        memcpy(out, fileName + skip, count);
    }
    out[count] = '\0';
    return out;
}
#endif

enum
{
    kNumTrickChallenges = 4,    ///< Online trick challenges: own the spot, best trick, jam, S.K.A.T.E.
    kNumRaceChallenges = 2,     ///< Online race challenges: death race, spot race.
};

/// Localization ids of the skaters who can call (indexed by sIncomingCallTemplates::mCaller).
const char *gSkaterNames[42] = {
    "ID_COMMON_NONE",
    "ID_COMMON_PJ_LADD",
    "ID_COMMON_PAUL_RODRIGUEZ",
    "ID_COMMON_PAT_DUFFY",
    "ID_COMMON_CHRIS_COLE",
    "ID_COMMON_JASON_DILL",
    "ID_COMMON_MIKE_CAROLL",
    "ID_COMMON_GONZ",
    "ID_COMMON_DANNY_WAY",
    "ID_COMMON_CHRIS_HASLAM",
    "ID_COMMON_ALEX_CHALMERS",
    "ID_COMMON_RYAN_GALLANT",
    "ID_COMMON_COLIN_MACKAY",
    "ID_COMMON_RYAN_SMITH",
    "ID_COMMON_TERRY_KENNEDY",
    "ID_COMMON_JERRY_HSU",
    "ID_COMMON_ROB_DYRDEK",
    "ID_COMMON_BIG_BLACK",
    "ID_COMMON_JOHN_RATTRAY",
    "ID_COMMON_ALI_BOULALA",
    "ID_COMMON_DENNIS_BUSENITZ",
    "ID_COMMON_JOEL",
    "ID_COMMON_FABIO",
    "ID_MARQUEE_ERIC",
    "ID_MARQUEE_SHINGO",
    "ID_COMMON_SLAPPY",
    "ID_MARQUEE_FREEWAY",
    "ID_MARQUEE_SAMMY",
    "ID_COMMON_MIKE_HAWK",
    "ID_COMMON_PHOTOGRAPHER1_CHAR",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_ESPN_CHAR",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE",
    "ID_COMMON_NONE"
};

AptNativeFunction *SidekickCmdTranslator::psMethod_GetMainOptionState;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsMessengerOn;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsProfileOn;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsProfileOnMessenger;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetMessengerOn;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetMessengerOff;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetMessengerBarText;
AptNativeFunction *SidekickCmdTranslator::psMethod_ExitSidekick;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetIsRoot;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsRoot;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineGameType;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetOnlineGameType;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineChallengeType;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetOnlineChallengeType;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumTrickChallenges;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetTrickChallenge;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumRaceChallenges;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetRaceChallenge;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumOnlineChallenges;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineChallenge;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineFreeskateChallenge;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifyRankedEventSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifyMyProfileSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifyExternalProfileSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenReplayPhoto;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenReplayVideo;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenReplayFMV;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumFriends;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumMessages;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetShowNumMessages;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetQuickMatchText;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifySelection;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifySelectionString;
AptNativeFunction *SidekickCmdTranslator::psMethod_NotifyPopupOpen;
AptNativeFunction *SidekickCmdTranslator::psMethod_ResetSidekickSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumberOfMyReplayVideos;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNameOfMyReplayVideoSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumberOfMyPhotoVideos;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNameOfMyPhotoVideoSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNameOfMediaSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumberOfLocations;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocationString;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetEventName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsConnected;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsHomepageReady;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsHomepageShown;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetIsHomepageShown;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetBestOverallSkaterName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetBestRaceSkaterName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetBestTrickSkaterName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetTVSkaterName;
AptNativeFunction *SidekickCmdTranslator::psMethod_IsHomepageFocusOnMenu;
AptNativeFunction *SidekickCmdTranslator::psMethod_LockInputs;
AptNativeFunction *SidekickCmdTranslator::psMethod_UnlockInputs;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetCurrentTrickLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNextTrickLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetPointsToNextTrickLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetCurrentRaceLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNextRaceLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetPointsToNextRaceLevel;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileUserName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileViews;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileVotes;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileRating;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileLocalizedDateString;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetDialogueReplayType;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedFileUserName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedFileViews;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedFileVotes;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedFileRating;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedDate;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFileLocalizedSlot;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocalizedNameOfMediaSelected;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenSidekickPopupDialogue;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsOnlineGame;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineGameLocation;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineGameDescription;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetOnlineGameEventName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetShowHostOptions;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetShowChallengeSelectScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetShowMyMediaScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_ResetShowMyMediaScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_ResetShowChallengeSelectScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_RefreshIncomingCalls;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetNumberIncomingCalls;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIncomingCall;
AptNativeFunction *SidekickCmdTranslator::psMethod_PlayIncomingCall;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsIncomingCallFromProgression;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLastPlayedCallIndex;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsCallPlaying;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenMediaReplayNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenMediaPhotoNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenDLMediaReplayNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenDLMediaPhotoNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenBCMediaReplayNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenBCMediaPhotoNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenSharedReplayNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenSharedPhotoNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetCurrentBrowsingState;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenMediaFMVNotify;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetFMVName;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetMediaDeletionReload;
AptNativeFunction *SidekickCmdTranslator::psMethod_ResetMediaDeletionReload;
AptNativeFunction *SidekickCmdTranslator::psMethod_PrepareBrowsingForState;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenBrowsebcvideosPopup;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenBrowsebcphotosPopup;
AptNativeFunction *SidekickCmdTranslator::psMethod_RateMedia;
AptNativeFunction *SidekickCmdTranslator::psMethod_PrepareDownloadedMediaFootageScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_PrepareDownloadedMediaPhotoScreen;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenBrowseCommunityMedia;
AptNativeFunction *SidekickCmdTranslator::psMethod_OpenSharedMediaSelection;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetScreenToLoad;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetProfileScreenToLoad;
AptNativeFunction *SidekickCmdTranslator::psMethod_ShouldIgnoreIncomingCalls;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetIsPartyPlay;
AptNativeFunction *SidekickCmdTranslator::psMethod_SetupBCMedia;
AptNativeFunction *SidekickCmdTranslator::psMethod_ShutdownBCMedia;
AptNativeFunction *SidekickCmdTranslator::psMethod_GetLocationImageSwf;

// 0x837E3A00
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SidekickCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetMainOptionState);
    APT_REGISTER_METHOD(GetIsMessengerOn);
    APT_REGISTER_METHOD(SetMessengerOn);
    APT_REGISTER_METHOD(SetMessengerOff);
    APT_REGISTER_METHOD(GetIsProfileOn);
    APT_REGISTER_METHOD(GetIsProfileOnMessenger);

    APT_REGISTER_METHOD(GetMessengerBarText);
    APT_REGISTER_METHOD(ExitSidekick);

    APT_REGISTER_METHOD(GetIsRoot);
    APT_REGISTER_METHOD(SetIsRoot);

    APT_REGISTER_METHOD(GetSelected);
    APT_REGISTER_METHOD(SetSelected);

    APT_REGISTER_METHOD(GetOnlineGameType);
    APT_REGISTER_METHOD(SetOnlineGameType);

    APT_REGISTER_METHOD(GetOnlineChallengeType);
    APT_REGISTER_METHOD(SetOnlineChallengeType);

    APT_REGISTER_METHOD(GetNumTrickChallenges);
    APT_REGISTER_METHOD(GetTrickChallenge);
    APT_REGISTER_METHOD(GetNumRaceChallenges);
    APT_REGISTER_METHOD(GetRaceChallenge);
    APT_REGISTER_METHOD(GetNumOnlineChallenges);
    APT_REGISTER_METHOD(GetOnlineChallenge);
    APT_REGISTER_METHOD(GetOnlineFreeskateChallenge);

    APT_REGISTER_METHOD(NotifyRankedEventSelected);
    APT_REGISTER_METHOD(NotifyMyProfileSelected);
    APT_REGISTER_METHOD(NotifyExternalProfileSelected);

    APT_REGISTER_METHOD(OpenReplayPhoto);
    APT_REGISTER_METHOD(OpenReplayVideo);
    APT_REGISTER_METHOD(OpenReplayFMV);

    APT_REGISTER_METHOD(GetNumFriends);
    APT_REGISTER_METHOD(GetNumMessages);
    APT_REGISTER_METHOD(GetShowNumMessages);

    APT_REGISTER_METHOD(GetQuickMatchText);
    APT_REGISTER_METHOD(NotifySelection);
    APT_REGISTER_METHOD(NotifySelectionString);

    APT_REGISTER_METHOD(NotifyPopupOpen);

    APT_REGISTER_METHOD(ResetSidekickSelected);

    APT_REGISTER_METHOD(GetNumberOfMyReplayVideos);
    APT_REGISTER_METHOD(GetNameOfMyReplayVideoSelected);
    APT_REGISTER_METHOD(GetNumberOfMyPhotoVideos);
    APT_REGISTER_METHOD(GetNameOfMyPhotoVideoSelected);
    APT_REGISTER_METHOD(GetNameOfMediaSelected);

    APT_REGISTER_METHOD(GetNumberOfLocations);
    APT_REGISTER_METHOD(GetLocationString);
    APT_REGISTER_METHOD(GetEventName);

    APT_REGISTER_METHOD(GetIsConnected);
    APT_REGISTER_METHOD(GetIsHomepageReady);
    APT_REGISTER_METHOD(GetIsHomepageShown);
    APT_REGISTER_METHOD(SetIsHomepageShown);
    APT_REGISTER_METHOD(GetBestOverallSkaterName);
    APT_REGISTER_METHOD(GetBestRaceSkaterName);
    APT_REGISTER_METHOD(GetBestTrickSkaterName);
    APT_REGISTER_METHOD(GetTVSkaterName);
    APT_REGISTER_METHOD(IsHomepageFocusOnMenu);

    APT_REGISTER_METHOD(LockInputs);
    APT_REGISTER_METHOD(UnlockInputs);

    APT_REGISTER_METHOD(GetCurrentTrickLevel);
    APT_REGISTER_METHOD(GetNextTrickLevel);
    APT_REGISTER_METHOD(GetPointsToNextTrickLevel);
    APT_REGISTER_METHOD(GetCurrentRaceLevel);
    APT_REGISTER_METHOD(GetNextRaceLevel);
    APT_REGISTER_METHOD(GetPointsToNextRaceLevel);

    APT_REGISTER_METHOD(GetFileUserName);
    APT_REGISTER_METHOD(GetFileViews);
    APT_REGISTER_METHOD(GetFileVotes);
    APT_REGISTER_METHOD(GetFileRating);
    APT_REGISTER_METHOD(GetFileLocalizedDateString);
    APT_REGISTER_METHOD(SetDialogueReplayType);

    APT_REGISTER_METHOD(GetLocalizedFileUserName);
    APT_REGISTER_METHOD(GetLocalizedFileViews);
    APT_REGISTER_METHOD(GetLocalizedFileVotes);
    APT_REGISTER_METHOD(GetLocalizedFileRating);
    APT_REGISTER_METHOD(GetLocalizedDate);
    APT_REGISTER_METHOD(GetFileLocalizedSlot);
    APT_REGISTER_METHOD(GetLocalizedNameOfMediaSelected);

    APT_REGISTER_METHOD(OpenSidekickPopupDialogue);
    APT_REGISTER_METHOD(GetIsOnlineGame);

    APT_REGISTER_METHOD(GetOnlineGameLocation);
    APT_REGISTER_METHOD(GetOnlineGameEventName);
    APT_REGISTER_METHOD(GetOnlineGameDescription);

    APT_REGISTER_METHOD(GetShowHostOptions);
    APT_REGISTER_METHOD(GetShowChallengeSelectScreen);
    APT_REGISTER_METHOD(GetShowMyMediaScreen);
    APT_REGISTER_METHOD(ResetShowMyMediaScreen);
    APT_REGISTER_METHOD(ResetShowChallengeSelectScreen);

    APT_REGISTER_METHOD(RefreshIncomingCalls);
    APT_REGISTER_METHOD(GetNumberIncomingCalls);
    APT_REGISTER_METHOD(GetIncomingCall);
    APT_REGISTER_METHOD(PlayIncomingCall);
    APT_REGISTER_METHOD(GetIsIncomingCallFromProgression);
    APT_REGISTER_METHOD(GetLastPlayedCallIndex);
    APT_REGISTER_METHOD(GetIsCallPlaying);

    APT_REGISTER_METHOD(OpenMediaReplayNotify);
    APT_REGISTER_METHOD(OpenMediaPhotoNotify);
    APT_REGISTER_METHOD(OpenDLMediaReplayNotify);
    APT_REGISTER_METHOD(OpenDLMediaPhotoNotify);
    APT_REGISTER_METHOD(OpenBCMediaReplayNotify);
    APT_REGISTER_METHOD(GetCurrentBrowsingState);
    APT_REGISTER_METHOD(OpenBCMediaPhotoNotify);
    APT_REGISTER_METHOD(OpenSharedReplayNotify);
    APT_REGISTER_METHOD(OpenSharedPhotoNotify);
    APT_REGISTER_METHOD(OpenMediaFMVNotify);
    APT_REGISTER_METHOD(GetFMVName);

    APT_REGISTER_METHOD(GetMediaDeletionReload);
    APT_REGISTER_METHOD(ResetMediaDeletionReload);

    APT_REGISTER_METHOD(PrepareBrowsingForState);
    APT_REGISTER_METHOD(OpenBrowsebcvideosPopup);
    APT_REGISTER_METHOD(OpenBrowsebcphotosPopup);

    APT_REGISTER_METHOD(RateMedia);

    APT_REGISTER_METHOD(PrepareDownloadedMediaFootageScreen);
    APT_REGISTER_METHOD(PrepareDownloadedMediaPhotoScreen);
    APT_REGISTER_METHOD(OpenBrowseCommunityMedia);
    APT_REGISTER_METHOD(OpenSharedMediaSelection);

    APT_REGISTER_METHOD(GetScreenToLoad);
    APT_REGISTER_METHOD(GetProfileScreenToLoad);
    APT_REGISTER_METHOD(ShouldIgnoreIncomingCalls);

    APT_REGISTER_METHOD(GetIsPartyPlay);

    APT_REGISTER_METHOD(SetupBCMedia);
    APT_REGISTER_METHOD(ShutdownBCMedia);

    APT_REGISTER_METHOD(GetLocationImageSwf);
}

// 0x837E5280
/**
  \brief The sidekick main menu state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The state as an integer.
*/
#line 203
AptValue *SidekickCmdTranslator::sMethod_GetMainOptionState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    int state = be_sk->GetSidekickState();

    return AptValueFactory::CreateInteger(state);
}

// 0x837E52F8
/**
  \brief Whether the messenger is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 215
AptValue *SidekickCmdTranslator::sMethod_GetIsMessengerOn(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    return AptValueFactory::CreateBoolean(be_sk->IsMessengerOn());
}

// 0x837E5368
/**
  \brief Whether the online profile is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 224
AptValue *SidekickCmdTranslator::sMethod_GetIsProfileOn(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    return AptValueFactory::CreateBoolean(be_sk->IsProfileOn());
}

// 0x837E53D8
/**
  \brief Whether the profile was opened from the messenger.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 232
AptValue *SidekickCmdTranslator::sMethod_GetIsProfileOnMessenger(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    return AptValueFactory::CreateBoolean(be_sk->IsProfileOnMessenger());
}

// 0x837E5448
/**
  \brief Shows the messenger.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 240
AptValue *SidekickCmdTranslator::sMethod_SetMessengerOn(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    be_sk->SetMessengerOn(true);
    return AptValueFactory::CreateUndefined();
}

// 0x837E54C0
/**
  \brief Hides the messenger.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 251
AptValue *SidekickCmdTranslator::sMethod_SetMessengerOff(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    be_sk->SetMessengerOn(false);

    return AptValueFactory::CreateUndefined();
}

// 0x837E5538
/**
  \brief The messenger bar's text for the online connection state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The localization id as a string; undefined for any other state.
*/
#line 264
AptValue *SidekickCmdTranslator::sMethod_GetMessengerBarText(AptValue *pThis, int nParams)
{

    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    switch (onlineBackEnd->GetOnlineConnectionState())
    {
    case Sk8::BE::eONLINE_DISCONNECTED:
        return AptValueFactory::CreateString("ID_SIDEKICK_SIGN_IN");
    case Sk8::BE::eONLINE_CONNECTING:
        return AptValueFactory::CreateString("ID_SIDEKICK_CONNECTING");
    case Sk8::BE::eONLINE_CONNECTED:
        return AptValueFactory::CreateString("ID_SIDEKICK_MESSENGER");
    }
    return AptValueFactory::CreateUndefined();

}

// 0x837E55D8
/**
  \brief Asks the flow to close the sidekick.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 282
AptValue *SidekickCmdTranslator::sMethod_ExitSidekick(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_CloseSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_CloseSmartPhone;

    manager.SendMessage(phone);

    return AptValueFactory::CreateUndefined();
}

// 0x837E5688
/**
  \brief Records whether the sidekick shows its root menu.
  \param pThis    Unused.
  \param nParams  One: the flag (parameter 0).
  \return         Undefined.
*/
#line 293
AptValue *SidekickCmdTranslator::sMethod_SetIsRoot(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    bool isRoot = GetBoolParam(0);

    be_sk->SetIsRoot(isRoot);
    return AptValueFactory::CreateUndefined();
}

// 0x837E5708
/**
  \brief Whether the sidekick shows its root menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as an integer.
*/
#line 306
AptValue *SidekickCmdTranslator::sMethod_GetIsRoot(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    int state = be_sk->GetIsRoot();
    return AptValueFactory::CreateInteger(state);
}

// 0x837E5788
/**
  \brief Remembers a screen's selected item.
  \param pThis    Unused.
  \param nParams  Two: the screen name and the selected index (parameters 0 and 1).
  \return         Undefined.
*/
#line 317
AptValue *SidekickCmdTranslator::sMethod_SetSelected(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    eastl::basic_string<char,eastl::allocator> screenName = GetStringParam(0);
    be_sk->SetSelectedIndex(screenName, GetIntParam(1));

    return AptValueFactory::CreateUndefined();
}

// 0x837E5830
/**
  \brief A screen's remembered selected item.
  \param pThis    Unused.
  \param nParams  One: the screen name (parameter 0).
  \return         The index as an integer.
*/
#line 330
AptValue *SidekickCmdTranslator::sMethod_GetSelected(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    eastl::basic_string<char,eastl::allocator> screenName = GetStringParam(0);
    int selected = be_sk->GetSelectedIndex(screenName);

    return AptValueFactory::CreateInteger(selected);
}

// 0x837E58D0
/**
  \brief The online game type picked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BE::eOnlineGameType as an integer.
*/
#line 343
AptValue *SidekickCmdTranslator::sMethod_GetOnlineGameType(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    int gametype = onlineBackEnd->GetOnlineGameType();
    return AptValueFactory::CreateInteger(gametype);
}

// 0x837E5918
/**
  \brief Sets the online game type.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eOnlineGameType (parameter 0).
  \return         Undefined.
*/
#line 351
AptValue *SidekickCmdTranslator::sMethod_SetOnlineGameType(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    int index = GetIntParam(0);
    onlineBackEnd->SetOnlineGameType(static_cast<Sk8::BE::eOnlineGameType>(index));
    return AptValueFactory::CreateUndefined();
}

// 0x837E5968
/**
  \brief The online challenge type picked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BE::eOnlineChallengeType as an integer.
*/
#line 360
AptValue *SidekickCmdTranslator::sMethod_GetOnlineChallengeType(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    int chaltype = onlineBackEnd->GetOnlineChallengeType();
    return AptValueFactory::CreateInteger(chaltype);
}

// 0x837E59B0
/**
  \brief Sets the online challenge type.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eOnlineChallengeType (parameter 0).
  \return         Undefined.
*/
#line 368
AptValue *SidekickCmdTranslator::sMethod_SetOnlineChallengeType(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    onlineBackEnd->SetOnlineChallengeType(static_cast<Sk8::BE::eOnlineChallengeType>(index));
    return AptValueFactory::CreateUndefined();
}

// 0x837E5A00
/**
  \brief The number of online trick challenges.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 377
AptValue *SidekickCmdTranslator::sMethod_GetNumTrickChallenges(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kNumTrickChallenges);
}

// 0x837E5A30
/**
  \brief An online trick challenge: its challenge type, title and description.
  \param pThis    Unused.
  \param nParams  One: the trick challenge (0 own the spot, 1 best trick, 2 jam, 3 S.K.A.T.E.).
  \return         An object with index (the Sk8::Challenge::eChallengeTypes), title and description.
*/
#line 383
AptValue *SidekickCmdTranslator::sMethod_GetTrickChallenge(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);


    Sk8::Net::ChallengeType netChallenge = Sk8::Net::Challenge_Count;
    switch (index)
    {
    case 0:
        {
            netChallenge = Sk8::Net::Challenge_OwnTheSpot;
        }
        break;
    case 1:
        {
            netChallenge = Sk8::Net::Challenge_BestTrick;
        }
        break;
    case 2:
        {
            netChallenge = Sk8::Net::Challenge_Jam;
        }
        break;
    case 3:
        {
            netChallenge = Sk8::Net::Challenge_SKATE;
        }
        break;
    default:
        XCORE_ASSERT_MSG(false, "Invalid trick challenge type");
    }

    Sk8::Challenge::eChallengeTypes sk8Challenge = Sk8::Net::GetSk8ChallengeType(netChallenge);
    AptValue *pReturn = NULL;


    pReturn = AptExtObject::CreateNewAptObject(3);

    AddReturnParam(pReturn, "index", sk8Challenge);
    AddReturnParam(pReturn, "title", Sk8::gOnlineTrickChallengeTemplates[index].mTitle);
    AddReturnParam(pReturn, "description", Sk8::gOnlineTrickChallengeTemplates[index].mDescription);

    XCORE_PRINT("FE", "[ Sidekick:Online ]: Trick Challenge index %d, title %s, description %s\n", sk8Challenge, Sk8::gOnlineTrickChallengeTemplates[index].mTitle, Sk8::gOnlineTrickChallengeTemplates[index].mDescription);
    return pReturn;
}

// 0x837E5BE0
/**
  \brief The number of online race challenges.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 430
AptValue *SidekickCmdTranslator::sMethod_GetNumRaceChallenges(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(kNumRaceChallenges);
}

// 0x837E5C10
/**
  \brief An online race challenge: its challenge type, title and description.
  \param pThis    Unused.
  \param nParams  One: the race challenge (0 death race, 1 spot race).
  \return         An object with index (the Sk8::Challenge::eChallengeTypes), title and description.
*/
#line 436
AptValue *SidekickCmdTranslator::sMethod_GetRaceChallenge(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);

    Sk8::Net::ChallengeType netChallenge = Sk8::Net::Challenge_Count;
    switch (index)
    {
    case 0:
        {
            netChallenge = Sk8::Net::Challenge_DeathRace;
        }
        break;
    case 1:
        {
            netChallenge = Sk8::Net::Challenge_SpotRace;
        }
        break;
    default:
        XCORE_ASSERT_MSG(false, "Invalid race challenge type");
    }


    Sk8::Challenge::eChallengeTypes sk8Challenge = Sk8::Net::GetSk8ChallengeType(netChallenge);
    AptValue *pReturn = NULL;


    pReturn = AptExtObject::CreateNewAptObject(3);

    AddReturnParam(pReturn, "index", sk8Challenge);
    AddReturnParam(pReturn, "title", Sk8::gOnlineRaceChallengeTemplates[index].mTitle);
    AddReturnParam(pReturn, "description", Sk8::gOnlineRaceChallengeTemplates[index].mDescription);

    XCORE_PRINT("FE", "[ Sidekick:Online ]: Race Challenge index %d, title %s, description %s\n", sk8Challenge, Sk8::gOnlineRaceChallengeTemplates[index].mTitle, Sk8::gOnlineRaceChallengeTemplates[index].mDescription);
    return pReturn;
}

// 0x837E5D98
/**
  \brief The number of online challenges (trick then race).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 473
AptValue *SidekickCmdTranslator::sMethod_GetNumOnlineChallenges(AptValue *pThis, int nParams)
{
    int numChallenges = kNumTrickChallenges + kNumRaceChallenges;
    return AptValueFactory::CreateInteger(numChallenges);
}

// 0x837E5DD0
/**
  \brief An online challenge of the combined list (the trick challenges, then the race challenges).
  \param pThis    Unused.
  \param nParams  One: the index in the combined list (parameter 0).
  \return         An object with index (the Sk8::Challenge::eChallengeTypes), title and description.
*/
#line 480
AptValue *SidekickCmdTranslator::sMethod_GetOnlineChallenge(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);

    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(3);
    XCORE_PRINT("FE", "[ Sidekick:Leaderboard ]: Getting Online Challenge %d\n", index);

    Sk8::Net::ChallengeType netChallenge = Sk8::Net::Challenge_Count;
    if (index < kNumTrickChallenges)
    {
        XCORE_PRINT("FE", "[ Sidekick:Leaderboard ]: Getting Trick Challenge %d\n", index);

        switch (index)
        {
        case 0:
            {
                netChallenge = Sk8::Net::Challenge_OwnTheSpot;
            }
            break;
        case 1:
            {
                netChallenge = Sk8::Net::Challenge_BestTrick;
            }
            break;
        case 2:
            {
                netChallenge = Sk8::Net::Challenge_Jam;
            }
            break;
        case 3:
            {
                netChallenge = Sk8::Net::Challenge_SKATE;
            }
            break;
        default:
            XCORE_ASSERT_MSG(false, "Invalid trick challenge type");
        }
        Sk8::Challenge::eChallengeTypes sk8type = Sk8::Net::GetSk8ChallengeType(netChallenge);
        AddReturnParam(pReturn, "index", sk8type);
        AddReturnParam(pReturn, "title", Sk8::gOnlineTrickChallengeTemplates[index].mTitle);
        AddReturnParam(pReturn, "description", Sk8::gOnlineTrickChallengeTemplates[index].mDescription);
        XCORE_PRINT("FE", "[ Sidekick:Online ]: Online Challenge sk8type %d,title %s, description %s\n", sk8type, Sk8::gOnlineTrickChallengeTemplates[index].mTitle, Sk8::gOnlineTrickChallengeTemplates[index].mDescription);
    }
    else
    {
        index -= kNumTrickChallenges;
        XCORE_PRINT("FE", "[ Sidekick:Leaderboard ]: Getting Race Challenge %d\n", index);

        switch (index)
        {
        case 0:
            {
                netChallenge = Sk8::Net::Challenge_DeathRace;
            }
            break;
        case 1:
            {
                netChallenge = Sk8::Net::Challenge_SpotRace;
            }
            break;
        default:
            XCORE_ASSERT_MSG(false, "Invalid race challenge type");
        }
        Sk8::Challenge::eChallengeTypes sk8type = Sk8::Net::GetSk8ChallengeType(netChallenge);
        AddReturnParam(pReturn, "index", sk8type);
        AddReturnParam(pReturn, "title", Sk8::gOnlineRaceChallengeTemplates[index].mTitle);
        AddReturnParam(pReturn, "description", Sk8::gOnlineRaceChallengeTemplates[index].mDescription);
        XCORE_PRINT("FE", "[ Sidekick:Online ]: Online Challenge sk8type %d,title %s, description %s\n", sk8type, Sk8::gOnlineRaceChallengeTemplates[index].mTitle, Sk8::gOnlineRaceChallengeTemplates[index].mDescription);
    }
    return pReturn;
}

// 0x837E6178
/**
  \brief The online free skate entry: its challenge type, title and description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with index (the Sk8::Challenge::eChallengeTypes), title and description.
*/
#line 554
AptValue *SidekickCmdTranslator::sMethod_GetOnlineFreeskateChallenge(AptValue *pThis, int nParams)
{
    XCORE_PRINT("FE", "[ Sidekick:Leaderboard ]: Getting Online Freeskate Details\n");


    Sk8::Challenge::eChallengeTypes sk8type = Sk8::Challenge::eChallengeTypes_OnlineFreeSkate;

    AptValue *pReturn = NULL;

    pReturn = AptExtObject::CreateNewAptObject(3);
    AddReturnParam(pReturn, "index", sk8type);
    AddReturnParam(pReturn, "title", Sk8::GetOnlineChallengeName(sk8type));
    AddReturnParam(pReturn, "description", Sk8::GetOnlineChallengeDesc(sk8type));

    XCORE_PRINT("FE", "[ Sidekick:Online ]: Online Challenge sk8type %d,title %s, description %s\n", sk8type, Sk8::Challenge::gChallengeTemplate[sk8type].mTitle, Sk8::Challenge::gChallengeTemplate[sk8type].mDescription);
    return pReturn;
}

// 0x837E6298
/**
  \brief Records the ranked event picked.
  \param pThis    Unused.
  \param nParams  One: the Sk8::Challenge::eChallengeTypes (parameter 0).
  \return         Undefined.
*/
#line 573
AptValue *SidekickCmdTranslator::sMethod_NotifyRankedEventSelected(AptValue *pThis, int nParams)
{

    int index = GetIntParam(0);
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    onlineBackEnd->SetEventType(static_cast<Sk8::Challenge::eChallengeTypes>(index));

    return AptValueFactory::CreateUndefined();
}

// 0x837E62E8
/**
  \brief The player's own online profile is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 584
AptValue *SidekickCmdTranslator::sMethod_NotifyMyProfileSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd::SetProfileType(Sk8::BE::eONLINE_PROFILE_PERSONAL);








    return AptValueFactory::CreateUndefined();
}

// 0x837E6318
/**
  \brief Another player's online profile is shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 599
AptValue *SidekickCmdTranslator::sMethod_NotifyExternalProfileSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd::SetProfileType(Sk8::BE::eONLINE_PROFILE_EXTERNAL);








    return AptValueFactory::CreateUndefined();
}

// 0x837E6348
/**
  \brief Opens the replay viewer over the sidekick on an online photo.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 614
AptValue *SidekickCmdTranslator::sMethod_OpenReplayPhoto(AptValue *pThis, int nParams)
{

    Sk8::sBEStateInfo beInfo;
    beInfo.mbKeepPrevious = true;
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_Replay, beInfo);

    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetReplayBar(Sk8::BackEndState_Replay::eReplayType_SAVED_ONLINE_PHOTO);

    return AptValueFactory::CreateUndefined();
}

// 0x837E63D0
/**
  \brief Starts the memory card flow that loads one of my saved replays.
  \param pThis    Unused.
  \param nParams  One: the replay's scroller index (parameter 0).
  \return         Undefined.
*/
#line 628
AptValue *SidekickCmdTranslator::sMethod_OpenReplayVideo(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_Memcard_Start_Flow;
    msg->mEntryState = EA::Memcard::MEMCARD_REPLAY_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();


    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    char replayname[512];
    rw::core::stdc::StringnCopy(replayname, profileBackEnd->GetBrowserFileName(Sk8::BE::ProfileBackEnd::eBrowserMode_Replays, profileBackEnd->MapScrollerIndexToSlot(Sk8::BE::ProfileBackEnd::eBrowserMode_Replays, index)), 512);

    msg->mMemcardFile->InitFilename(replayname);
    msg->mMemcardFile->SetDontLoad(false);
    manager.SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));

    return AptValueFactory::CreateUndefined();
}

// 0x837E6520
/**
  \brief Opens the replay viewer over the sidekick on an FMV.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 649
AptValue *SidekickCmdTranslator::sMethod_OpenReplayFMV(AptValue *pThis, int nParams)
{

    Sk8::sBEStateInfo beInfo;
    beInfo.mbKeepPrevious = true;
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_Replay, beInfo);


    Sk8::BackEndState_Replay *replay = static_cast<Sk8::BackEndState_Replay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Replay));
    replay->SetReplayBar(Sk8::BackEndState_Replay::eReplayType_FMV);

    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_Replay, beInfo); // (the binary pushes the state twice)

    return AptValueFactory::CreateUndefined();
}

// 0x837E65D8
/**
  \brief The number of online friends as localized text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 666
AptValue *SidekickCmdTranslator::sMethod_GetNumFriends(AptValue *pThis, int nParams)
{



    FrontEndManager &fe = TheFrontEndManager::Instance();
    MessengerManager &mm = fe.GetMessengerManager();

    int numOnlineFriends = mm.GetNumOnlineFriends();

    char valTxt[32];
    valTxt[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, numOnlineFriends);
    }

    return AptValueFactory::CreateString(valTxt);
}

// 0x837E6660
/**
  \brief The number of messenger messages as localized text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 690
AptValue *SidekickCmdTranslator::sMethod_GetNumMessages(AptValue *pThis, int nParams)
{


    FrontEndManager &fe = TheFrontEndManager::Instance();
    MessengerManager &mm = fe.GetMessengerManager();

    int numMessages = mm.GetNumMessages();
    char valTxt[32];
    valTxt[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0x1B0EF388; // localized "(%d)" count text, string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, numMessages);
    }

    return AptValueFactory::CreateString(valTxt);

}

// 0x837E66F8
/**
  \brief Whether the message count is shown; never in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean (false).
*/
#line 712
AptValue *SidekickCmdTranslator::sMethod_GetShowNumMessages(AptValue *pThis, int nParams)
{



    return AptValueFactory::CreateBoolean(false);

}

// 0x837E6728
/**
  \brief The quick match menu item's text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The localization id as a string.
*/
#line 722
AptValue *SidekickCmdTranslator::sMethod_GetQuickMatchText(AptValue *pThis, int nParams)
{

    return AptValueFactory::CreateString("ID_SIDEKICK_MENU_QUICK_MATCH");





}

// 0x837E6758
/**
  \brief Records the selected menu index (Juice analytics, and the current screen's or the online profile's remembered item).
  \param pThis    Unused.
  \param nParams  One: the index (parameter 0).
  \return         Undefined.
*/
#line 733
AptValue *SidekickCmdTranslator::sMethod_NotifySelection(AptValue *pThis, int nParams)
{

    int index = GetIntParam(0);
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);


    TheJuiceSkateFEManager::Get().SetMenuIndex(index);


    if (be_sk->IsProfileOn())
    {
        be_sk->SetSelectedIndex("onlineprofile", index);
    }
    else
    {
        be_sk->SetSelectedIndex("current", index);
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837E6878
/**
  \brief Records the selected menu name (Juice analytics).
  \param pThis    Unused.
  \param nParams  One: the name (parameter 0).
  \return         Undefined.
*/
#line 757
AptValue *SidekickCmdTranslator::sMethod_NotifySelectionString(AptValue *pThis, int nParams)
{

    eastl::basic_string<char,eastl::allocator> selectedString = GetStringParam(0);
    TheJuiceSkateFEManager::Get().SetMenuName(selectedString.c_str());



    return AptValueFactory::CreateUndefined();
}

// 0x837E68E8
/**
  \brief Does nothing in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 768
AptValue *SidekickCmdTranslator::sMethod_NotifyPopupOpen(AptValue *pThis, int nParams)
{






    return AptValueFactory::CreateUndefined();
}

// 0x837E6910
/**
  \brief Forgets the remembered selected items.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 779
AptValue *SidekickCmdTranslator::sMethod_ResetSidekickSelected(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    be_sk->ResetSelectedIndex();

    return AptValueFactory::CreateUndefined();
}

// 0x837E6980
/**
  \brief The number of my saved replays.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 790
AptValue *SidekickCmdTranslator::sMethod_GetNumberOfMyReplayVideos(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    return AptValueFactory::CreateInteger(profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Replays));
}

// 0x837E69C0
/**
  \brief The file name of one of my saved replays.
  \param pThis    Unused.
  \param nParams  One: the replay's scroller index (parameter 0).
  \return         The name as a string.
*/
#line 797
AptValue *SidekickCmdTranslator::sMethod_GetNameOfMyReplayVideoSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    return AptValueFactory::CreateString(profileBackEnd->GetBrowserFileName(Sk8::BE::ProfileBackEnd::eBrowserMode_Replays, profileBackEnd->MapScrollerIndexToSlot(Sk8::BE::ProfileBackEnd::eBrowserMode_Replays, index)));
}

// 0x837E6A20
/**
  \brief The number of my saved photos.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 804
AptValue *SidekickCmdTranslator::sMethod_GetNumberOfMyPhotoVideos(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    return AptValueFactory::CreateInteger(profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Photos));
}

// 0x837E6A60
/**
  \brief The display name of one of my saved photos: the file name past its prefix (6 characters, the profile name and 5 more).
  \param pThis    Unused.
  \param nParams  One: the photo's scroller index (parameter 0).
  \return         The name as a string.
*/
#line 811
AptValue *SidekickCmdTranslator::sMethod_GetNameOfMyPhotoVideoSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    char *name = profileBackEnd->GetBrowserFileName(Sk8::BE::ProfileBackEnd::eBrowserMode_Photos, profileBackEnd->MapScrollerIndexToSlot(Sk8::BE::ProfileBackEnd::eBrowserMode_Photos, index));
    eastl::basic_string<char,eastl::allocator> profileName(profileBackEnd->GetProfileName());
    int aliasLength = 6;
    int profileNameLength = profileName.length();
    int photoNameLength = 5;
#if defined(SK8_PC)
    char shortName[64];
    return AptValueFactory::CreateString(PcMediaNameAfterPrefix(name, aliasLength + profileNameLength + photoNameLength, shortName, sizeof(shortName)));
#else
    name += aliasLength + profileNameLength + photoNameLength;

    return AptValueFactory::CreateString(name);
#endif
}

// 0x837E6B48
/**
  \brief The display name of one of my saved media files: the file name past its prefix (6 characters, the profile name and 5 more for photos).
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The name as a string.
*/
#line 825
AptValue *SidekickCmdTranslator::sMethod_GetNameOfMediaSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    char *name = profileBackEnd->GetBrowserFileName(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), profileBackEnd->MapScrollerIndexToSlot(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index));
    eastl::basic_string<char,eastl::allocator> profileName(profileBackEnd->GetProfileName());
    int aliasLength = 6;
    int profileNameLength = profileName.length();

    int NameLength = 0;
    if (mode == Sk8::BE::ProfileBackEnd::eBrowserMode_Photos)
    {
        NameLength = 5;
    }
    else
    {
        NameLength = 0;
    }

#if defined(SK8_PC)
    char shortName[64];
    return AptValueFactory::CreateString(PcMediaNameAfterPrefix(name, aliasLength + profileNameLength + NameLength, shortName, sizeof(shortName)));
#else
    name += aliasLength + profileNameLength + NameLength;

    return AptValueFactory::CreateString(name);
#endif
}

// 0x837E6C60
/**
  \brief The number of online challenge locations.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 850
AptValue *SidekickCmdTranslator::sMethod_GetNumberOfLocations(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    return AptValueFactory::CreateInteger(onlineBackEnd->GetNumChallengeKeys());
}

// 0x837E6CA0
/**
  \brief An online challenge's location name (its debug name or name when it has none).
  \param pThis    Unused.
  \param nParams  One: the challenge index (parameter 0).
  \return         The text as a string; a placeholder for an index out of range.
*/
#line 855
AptValue *SidekickCmdTranslator::sMethod_GetLocationString(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);

    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));

    eastl::basic_string<char,eastl::allocator> locationString("#Challenge missing location info!");
    if (index < onlineBackEnd->GetNumChallengeKeys())
    {
        unsigned __int64 challengeKey = onlineBackEnd->GetChallengeKey(index);
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        if (challengeInfo.LocationID() != NULL)
        {
            locationString = challengeInfo.LocationID();
        }
        else
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.DebugName());
            locationString.sprintf("#DebugName:%s", temp.c_str());
        }

        if (strcmp(locationString.c_str(), "") == 0)
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.DebugName());
            locationString.sprintf("#DebugName:%s", temp.c_str());
        }
        if (strcmp(locationString.c_str(), "#DebugName:") == 0)
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.Name());
            locationString.sprintf("#Name:%s", temp.c_str());
        }
    }
    return AptValueFactory::CreateString(locationString.c_str());
}

// 0x837E6EC0
/**
  \brief The name of the ranked event picked.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 890
AptValue *SidekickCmdTranslator::sMethod_GetEventName(AptValue *pThis, int nParams)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    Sk8::Challenge::eChallengeTypes sk8Challenge = onlineBackEnd->GetEventType();
    if (sk8Challenge < Sk8::Challenge::eChallengeTypes_Count)

        return AptValueFactory::CreateString(Sk8::GetOnlineChallengeName(sk8Challenge));

    else
        return AptValueFactory::CreateString("#Invalid challenge type!");

}

// 0x837E6F28
/**
  \brief Whether we are connected to the online service.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 903
AptValue *SidekickCmdTranslator::sMethod_GetIsConnected(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(Sk8::Net::IsConnected());
}

// 0x837E6F58
/**
  \brief Whether the homepage has its data.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 907
AptValue *SidekickCmdTranslator::sMethod_GetIsHomepageReady(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);

    return AptValueFactory::CreateBoolean(homepageman->GetIsReady());
}

// 0x837E7000
/**
  \brief Whether the homepage was shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 918
AptValue *SidekickCmdTranslator::sMethod_GetIsHomepageShown(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);

    return AptValueFactory::CreateBoolean(homepageman->GetIsShown());
}

// 0x837E70A8
/**
  \brief Records that the homepage was shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 929
AptValue *SidekickCmdTranslator::sMethod_SetIsHomepageShown(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    homepageman->SetIsShown(true);

    return AptValueFactory::CreateUndefined();
}

// 0x837E7150
/**
  \brief The homepage's best overall skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 940
AptValue *SidekickCmdTranslator::sMethod_GetBestOverallSkaterName(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    return AptValueFactory::CreateString(homepageman->GetBestOverallSkater().mSkaterName.c_str());
}

// 0x837E7210
/**
  \brief The homepage's best race skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 949
AptValue *SidekickCmdTranslator::sMethod_GetBestRaceSkaterName(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    return AptValueFactory::CreateString(homepageman->GetBestRaceSkater().mSkaterName.c_str());
}

// 0x837E72D0
/**
  \brief The homepage's best trick skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 958
AptValue *SidekickCmdTranslator::sMethod_GetBestTrickSkaterName(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    return AptValueFactory::CreateString(homepageman->GetBestTrickSkater().mSkaterName.c_str());
}

// 0x837E7390
/**
  \brief The homepage's TV featured skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 968
AptValue *SidekickCmdTranslator::sMethod_GetTVSkaterName(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    return AptValueFactory::CreateString(homepageman->GetTVFeaturedSkater().mSkaterName.c_str());
}

// 0x837E7450
/**
  \brief Whether the homepage focus is on its menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 978
AptValue *SidekickCmdTranslator::sMethod_IsHomepageFocusOnMenu(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    HomepageManager *homepageman = be_sk->GetHomepageManager();
    XCORE_ASSERT(homepageman);
    return AptValueFactory::CreateBoolean(homepageman->IsFocusOnMenu());
}

// 0x837E74F8
/**
  \brief Locks the back-end input.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 988
AptValue *SidekickCmdTranslator::sMethod_LockInputs(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    be.LockInput();
    return AptValueFactory::CreateUndefined();
}

// 0x837E7530
/**
  \brief Unlocks the back-end input.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 995
AptValue *SidekickCmdTranslator::sMethod_UnlockInputs(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    be.UnlockInput();
    return AptValueFactory::CreateUndefined();
}

// 0x837E7568
/**
  \brief The online trick progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::Net::ProgressionLevel as an integer.
*/
#line 1002
AptValue *SidekickCmdTranslator::sMethod_GetCurrentTrickLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);

    return AptValueFactory::CreateInteger(progman->GetCurrentTrickLevel());
}

// 0x837E7610
/**
  \brief The next online trick progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::Net::ProgressionLevel as an integer.
*/
#line 1013
AptValue *SidekickCmdTranslator::sMethod_GetNextTrickLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);

    return AptValueFactory::CreateInteger(progman->GetNextTrickLevel());
}

// 0x837E76B8
/**
  \brief The points to the next online trick level as localized text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 1024
AptValue *SidekickCmdTranslator::sMethod_GetPointsToNextTrickLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);


    char valTxt[256];
    valTxt[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF9DF2B8; // string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, static_cast<int>(progman->GetPointsToNextTrickLevel()));
    }
    return AptValueFactory::CreateString(valTxt);
}

// 0x837E77A8
/**
  \brief The online race progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::Net::ProgressionLevel as an integer.
*/
#line 1044
AptValue *SidekickCmdTranslator::sMethod_GetCurrentRaceLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);

    return AptValueFactory::CreateInteger(progman->GetCurrentRaceLevel());
}

// 0x837E7850
/**
  \brief The next online race progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::Net::ProgressionLevel as an integer.
*/
#line 1055
AptValue *SidekickCmdTranslator::sMethod_GetNextRaceLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);

    return AptValueFactory::CreateInteger(progman->GetNextRaceLevel());
}

// 0x837E78F8
/**
  \brief The points to the next online race level as localized text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 1066
AptValue *SidekickCmdTranslator::sMethod_GetPointsToNextRaceLevel(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    ProgressionManager *progman = be_sk->GetProgressionManager();
    XCORE_ASSERT(progman);


    char valTxt[256];
    valTxt[0] = '\0';
    unsigned int loc_id = 0;

    loc_id = 0xDF9DF2B8; // string id hash
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, static_cast<int>(progman->GetPointsToNextRaceLevel()));
    }
    return AptValueFactory::CreateString(valTxt);
}

// 0x837E79E8
/**
  \brief A media file's creator.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The name as a string.
*/
#line 1086
AptValue *SidekickCmdTranslator::sMethod_GetFileUserName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);

    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            return AptValueFactory::CreateString(be_sk->GetServerMediaCreator(index));
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            return AptValueFactory::CreateString(profileBackEnd->GetBrowserFileUserName(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), profileBackEnd->MapScrollerIndexToSlot(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index)));
        }
    }
}

// 0x837E7AA8
/**
  \brief A media file's view count.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The count as an integer.
*/
#line 1109
AptValue *SidekickCmdTranslator::sMethod_GetFileViews(AptValue *pThis, int nParams)
{

    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            return AptValueFactory::CreateInteger(be_sk->GetServerMediaViews(index));
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            return AptValueFactory::CreateInteger(profileBackEnd->GetBrowserFileViews(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), profileBackEnd->MapScrollerIndexToSlot(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index)));
        }
    }
}

// 0x837E7B68
/**
  \brief A media file's vote count.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The count as an integer.
*/
#line 1132
AptValue *SidekickCmdTranslator::sMethod_GetFileVotes(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            return AptValueFactory::CreateInteger(be_sk->GetServerMediaVotes(index));
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            return AptValueFactory::CreateInteger(profileBackEnd->GetBrowserFileVotes(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index));
        }
    }
}

// 0x837E7C18
/**
  \brief A media file's rating.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The rating: a float for downloaded media, else an integer.
*/
#line 1154
AptValue *SidekickCmdTranslator::sMethod_GetFileRating(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            return AptValueFactory::CreateFloat(be_sk->GetServerMediaRating(index));
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            return AptValueFactory::CreateInteger(profileBackEnd->GetBrowserFileRating(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index));
        }
    }
}

// 0x837E7CC8
/**
  \brief A media file's date as localized text.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The text as a string.
*/
#line 1176
AptValue *SidekickCmdTranslator::sMethod_GetFileLocalizedDateString(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    int mode = GetIntParam(1);

    char dateStrToLocalize[128];
    char *dateStrPtr = dateStrToLocalize;




    EA::Localizer::LocalizerManager::FormatDate(dateStrPtr, profileBackEnd->GetBrowserFileDateDay(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index), profileBackEnd->GetBrowserFileDateMonth(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index), profileBackEnd->GetBrowserFileDateYear(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index), true);
    return AptValueFactory::CreateString(dateStrToLocalize);
}

// 0x837E7D80
/**
  \brief Records what the replay dialogue opens.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BackEndState_Replay::eReplayType (parameter 0).
  \return         Undefined.
*/
#line 1192
AptValue *SidekickCmdTranslator::sMethod_SetDialogueReplayType(AptValue *pThis, int nParams)
{
    int state = GetIntParam(0);
    Sk8::BE::ReplayBackEnd::StaticSetDialogueReplayOpenType(static_cast<Sk8::BackEndState_Replay::eReplayType>(state));
    return AptValueFactory::CreateUndefined();
}

// 0x837E7DC0
/**
  \brief A placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The string "#".
*/
#line 1201
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedFileUserName(AptValue *pThis, int nParams)
{

    return AptValueFactory::CreateString("#");
































}

// 0x837E7DF0
/**
  \brief A media file's view count as localized text.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The text as a string.
*/
#line 1238
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedFileViews(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);

    int views = 0;
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            views = be_sk->GetServerMediaViews(index);
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            views = profileBackEnd->GetBrowserFileViews(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), profileBackEnd->MapScrollerIndexToSlot(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index));
        }
    }

    char formattedNumber[512];
    char formattedName[512];

    unsigned int loc_id = 0x6AC07B04; // string id hash
    unsigned int length = EA::Localizer::LocalizerManager::FormatNumber(formattedNumber, views, false);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, formattedNumber);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E7F00
/**
  \brief A media file's vote count as localized text.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The text as a string.
*/
#line 1271
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedFileVotes(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    int votes = 0;
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            votes = be_sk->GetServerMediaVotes(index);
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            votes = profileBackEnd->GetBrowserFileVotes(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index);
        }
    }

    char formattedNumber[512];
    char formattedName[512];
    unsigned int loc_id = 0x6AC402C7; // string id hash
    unsigned int length = EA::Localizer::LocalizerManager::FormatNumber(formattedNumber, votes, false);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, formattedNumber);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E8000
/**
  \brief A media file's rating as localized text (one decimal).
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The text as a string.
*/
#line 1302
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedFileRating(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    float rating = 0.0f;
    switch (mode)
    {
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos:
    case Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays:
        {
            Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
            Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
            rating = be_sk->GetServerMediaRating(index);
        }
        break;
    default:
        {
            Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
            rating = profileBackEnd->GetBrowserFileRating(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index);
        }
    }

    char formattedNumber[512];
    char formattedName[512];

    unsigned int loc_id = 0xB8F272BB; // string id hash
    unsigned int length = EA::Localizer::LocalizerManager::FormatNumber(formattedNumber, rating, false, 1);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, formattedNumber);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E8120
/**
  \brief A date as localized text.
  \param pThis    Unused.
  \param nParams  One: the date text (parameter 0).
  \return         The text as a string.
*/
#line 1334
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedDate(AptValue *pThis, int nParams)
{
    eastl::basic_string<char,eastl::allocator> date = GetStringParam(0);
    char formattedName[512];

    unsigned int loc_id = 0x60496994; // string id hash
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, date.c_str());
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E81A8
/**
  \brief A media slot number as localized text.
  \param pThis    Unused.
  \param nParams  One: the slot (parameter 0).
  \return         The text as a string.
*/
#line 1345
AptValue *SidekickCmdTranslator::sMethod_GetFileLocalizedSlot(AptValue *pThis, int nParams)
{
    int slot = GetIntParam(0);
    char formattedName[512];

    unsigned int loc_id = 0x6051D178; // string id hash
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, slot);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E8210
/**
  \brief The display name of one of my saved media files (as GetNameOfMediaSelected) as localized text.
  \param pThis    Unused.
  \param nParams  Two: the scroller index and the Sk8::BE::ProfileBackEnd::eBrowserMode (parameters 0 and 1).
  \return         The text as a string.
*/
#line 1356
AptValue *SidekickCmdTranslator::sMethod_GetLocalizedNameOfMediaSelected(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    int index = GetIntParam(0);
    int mode = GetIntParam(1);
    char *name = profileBackEnd->GetBrowserFileName(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), profileBackEnd->MapScrollerIndexToSlot(static_cast<Sk8::BE::ProfileBackEnd::eBrowserMode>(mode), index));
    eastl::basic_string<char,eastl::allocator> profileName(profileBackEnd->GetProfileName());
    int aliasLength = 6;
    int profileNameLength = profileName.length();

    int NameLength = 0;
    if (mode == Sk8::BE::ProfileBackEnd::eBrowserMode_Photos)
    {
        NameLength = 5;
    }
    else
    {
        NameLength = 0;
    }

#if defined(SK8_PC)
    char shortName[64];
    PcMediaNameAfterPrefix(name, aliasLength + profileNameLength + NameLength, shortName, sizeof(shortName));
    name = shortName;
#else
    name += aliasLength + profileNameLength + NameLength;
#endif
    char formattedName[512];

    unsigned int loc_id = 0x604AA356; // string id hash

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, name);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    return AptValueFactory::CreateString(formattedName);
}

// 0x837E8358
/**
  \brief Opens a sidekick popup built by the front end: mode, title and message ids, the option ids, the selected media and (photo slot replace) the slot.
  \param pThis    Unused.
  \param nParams  mode, title id, message id, option count, the option ids, the selected media index, and for mode 100 the slot.
  \return         Undefined.
*/
#line 1390
AptValue *SidekickCmdTranslator::sMethod_OpenSidekickPopupDialogue(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    int arg = 0;

    char mScratchBuffer[512] = "";
    unsigned int textHash = 0;

    sPopupInfo customDialogTest;

    int mode = GetIntParam(arg++);

    eastl::basic_string<char,eastl::allocator> title = GetStringParam(arg++);
    textHash = EA::Localizer::LocalizerManager::StringHash(title.c_str());
    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, textHash);
    customDialogTest.SetTitle(mScratchBuffer);

    eastl::basic_string<char,eastl::allocator> message = GetStringParam(arg++);
    textHash = EA::Localizer::LocalizerManager::StringHash(message.c_str());
    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, textHash);
    customDialogTest.SetDescription(mScratchBuffer);

    int buttonOptions = GetIntParam(arg++);
    customDialogTest.SetNumOptions(buttonOptions);

    for (int i = 0; i < buttonOptions; ++i)
    {
        eastl::basic_string<char,eastl::allocator> optionName = GetStringParam(arg++);
        textHash = EA::Localizer::LocalizerManager::StringHash(optionName.c_str());
        EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, textHash);
        customDialogTest.SetOption(i, mScratchBuffer);
    }

    int selectedIndex = GetIntParam(arg++);

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->SetMediaSelectedIndex(selectedIndex);

    const int kPhotoSlotReplaceConfirmation = 100;

    if (mode == 1)
        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupReplayCallback);
    else if (mode == 0)
        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupPhotoCallback);
    else if (mode == 2)
        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupDLPhotoCallback);
    else if (mode == 3)
        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupDLReplayCallback);
    else if (mode == 4)

        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupFMVCallback);

    else if (mode == kPhotoSlotReplaceConfirmation)
    {

        int SLOT = selectedIndex; // (PDB names: the media index is SLOT, the slot SelectedImageIndex)
        int SelectedImageIndex = GetIntParam(arg++);
        be_sk->SetupSlotReplace(SLOT, SelectedImageIndex);
        customDialogTest.SetSelectCallBack(Sk8::BackEndState_Sidekick::SidekickPopupPhotoSlotCallback);
    }

    customDialogTest.SetStyle(eSk8FEPopupStyle_Sidekick);
    fe.OpenPopup(&customDialogTest);

    return AptValueFactory::CreateUndefined();
}

// 0x837E86C0
/**
  \brief Whether this is a network game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1457
AptValue *SidekickCmdTranslator::sMethod_GetIsOnlineGame(AptValue *pThis, int nParams)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    return AptValueFactory::CreateBoolean(gameBackEnd->GetIsNetworkGame());
}

// 0x837E8700
/**
  \brief The location name of the network game's challenge (its debug name or name when it has none).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string; a placeholder outside a network game.
*/
#line 1463
AptValue *SidekickCmdTranslator::sMethod_GetOnlineGameLocation(AptValue *pThis, int nParams)
{
    eastl::basic_string<char,eastl::allocator> locationString("#Challenge missing location info!");
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    if (gameBackEnd->GetIsNetworkGame())
    {
        unsigned __int64 challengeKey;
        AttribSysUtils::StringToKey(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeKey), challengeKey);
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        if (challengeInfo.LocationID() != NULL)
        {
            locationString = challengeInfo.LocationID();
        }
        else
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.DebugName());
            locationString.sprintf("#DebugName:%s", temp.c_str());
        }

        if (strcmp(locationString.c_str(), "") == 0)
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.DebugName());
            locationString.sprintf("#DebugName:%s", temp.c_str());
        }
        if (strcmp(locationString.c_str(), "#DebugName:") == 0)
        {
            eastl::basic_string<char,eastl::allocator> temp(challengeInfo.Name());
            locationString.sprintf("#Name:%s", temp.c_str());
        }
    }

    return AptValueFactory::CreateString(locationString.c_str());
}

// 0x837E8918
/**
  \brief The description of the network game's challenge.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 1497
AptValue *SidekickCmdTranslator::sMethod_GetOnlineGameDescription(AptValue *pThis, int nParams)
{
    Sk8::Net::ChallengeType challengeType = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType));
    return AptValueFactory::CreateString(Sk8::GetOnlineChallengeDesc(challengeType));
}

// 0x837E8958
/**
  \brief The name of the network game's challenge: ranked as is, else inside the private or public game text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
#line 1503
AptValue *SidekickCmdTranslator::sMethod_GetOnlineGameEventName(AptValue *pThis, int nParams)
{



    Sk8::Net::ChallengeType challengeType = Sk8::Net::GetChallengeType(Sk8::Net::GetAttributeValue(Sk8::Net::Attribute_ChallengeType));
    char valTxt[256];
    valTxt[0] = '\0';

    if (Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsRanked))
    {

        return AptValueFactory::CreateString(Sk8::GetOnlineChallengeName(challengeType));
    }
    else
    {
        unsigned int loc_id = 0;


        if (Sk8::Net::IsLocalPlayerInPrivateGame())
        {
            loc_id = 0x275B8C91; // string id hash
        }
        else
        {
            loc_id = 0x10E77C15; // string id hash
        }

        if (loc_id != 0)
        {
            EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, EA::Localizer::LocalizerManager::GetPackedString(const_cast<char *>(Sk8::GetOnlineChallengeName(challengeType)), true));
        }
    }
    return AptValueFactory::CreateString(valTxt);
}

// 0x837E8A28
/**
  \brief Whether the host options are shown: host of a private lobby skate.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1539
AptValue *SidekickCmdTranslator::sMethod_GetShowHostOptions(AptValue *pThis, int nParams)
{
    bool isHost = Sk8::Net::IsHost();
    bool isPrivate = Sk8::Net::IsLocalPlayerInPrivateGame();
    bool isLobbySkate = Sk8::BE::OnlineBackEnd::GetIsLobbySkate();
    return AptValueFactory::CreateBoolean(isHost && isPrivate && isLobbySkate);
}

// 0x837E8AA8
/**
  \brief Whether to go to the challenge select screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1547
AptValue *SidekickCmdTranslator::sMethod_GetShowChallengeSelectScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    return AptValueFactory::CreateBoolean(be_sk->GetGoToChallengeSelectScreen());
}

// 0x837E8AF0
/**
  \brief Whether to go to the my media screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1554
AptValue *SidekickCmdTranslator::sMethod_GetShowMyMediaScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    bool transitionToMyMedia = be_sk->GetGoToMyMediaScreen();
    return AptValueFactory::CreateBoolean(transitionToMyMedia);
}

// 0x837E8B40
/**
  \brief Clears the go to my media screen request.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1562
AptValue *SidekickCmdTranslator::sMethod_ResetShowMyMediaScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->SetGoToMyMediaScreen(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837E8B90
/**
  \brief Clears the go to challenge select screen request.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1570
AptValue *SidekickCmdTranslator::sMethod_ResetShowChallengeSelectScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->SetGoToChallengeSelectScreen(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837E8BE0
/**
  \brief Rebuilds the list of incoming calls shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1578
AptValue *SidekickCmdTranslator::sMethod_RefreshIncomingCalls(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();

    callMan->GenerateVisibleList();
    return AptValueFactory::CreateUndefined();
}

// 0x837E8C28
/**
  \brief The number of incoming calls shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 1586
AptValue *SidekickCmdTranslator::sMethod_GetNumberIncomingCalls(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();

    return AptValueFactory::CreateInteger(callMan->GetNumberOfCalls());
}

// 0x837E8C70
/**
  \brief An incoming call of the list shown: caller, texts (the adidas calls carry the promotion code), bold state and unlock texts.
  \param pThis    Unused.
  \param nParams  One: the index in the list (parameter 0).
  \return         An object with callername, shorttext, longtext, isBolded, unlockcategory and unlockitem.
*/
#line 1594
AptValue *SidekickCmdTranslator::sMethod_GetIncomingCall(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();

    eIncomingCalls myCall = callMan->GetCall(index);

    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(6);
    AddReturnParam(pReturn, "callername", gSkaterNames[gIncomingCallTemplates[myCall].mCaller]);
    AddReturnParam(pReturn, "shorttext", gIncomingCallTemplates[myCall].mShortText);

    if (myCall == eIncomingCalls_adidascode_gonz)
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

        const char *code = profileBackEnd->GetGonzAdidasCode();
        char textBuffer[256];




        unsigned int locStringLen = EA::Localizer::LocalizerManager::FormatString(textBuffer, 0xB5F5E65B, code); // string id hash
        XCORE_ASSERT(locStringLen < 256);

        AddReturnParam(pReturn, "longtext", textBuffer);
    }
    else if (myCall == eIncomingCalls_adidascode_pro)
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

        const char *code = profileBackEnd->GetProAdidasCode();
        char textBuffer[256];




        unsigned int locStringLen = EA::Localizer::LocalizerManager::FormatString(textBuffer, 0x262650EE, code); // string id hash
        XCORE_ASSERT(locStringLen < 256);

        AddReturnParam(pReturn, "longtext", textBuffer);
    }
    else
    {

        AddReturnParam(pReturn, "longtext", gIncomingCallTemplates[myCall].mLongText);
    }


    if (gIncomingCallTemplates[myCall].mStatus == eIncomingCallStatus_ReceivedBold)
    {
        AddReturnParam(pReturn, "isBolded", true);
    }
    else
    {
        AddReturnParam(pReturn, "isBolded", false);
    }
    AddReturnParam(pReturn, "unlockcategory", gIncomingCallTemplates[myCall].mUnlockCategoryText);
    AddReturnParam(pReturn, "unlockitem", gIncomingCallTemplates[myCall].mUnlockText);

    return pReturn;
}

// 0x837E8EF8
/**
  \brief Plays an incoming call of the list shown.
  \param pThis    Unused.
  \param nParams  One: the index in the list (parameter 0).
  \return         Undefined.
*/
#line 1658
AptValue *SidekickCmdTranslator::sMethod_PlayIncomingCall(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();

    int index = GetIntParam(0);
    eIncomingCalls myCall = callMan->GetCall(index);
    callMan->PlayCall(myCall);

    return AptValueFactory::CreateUndefined();
}

// 0x837E8F60
/**
  \brief Whether the sidekick opened for a progression call.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1670
AptValue *SidekickCmdTranslator::sMethod_GetIsIncomingCallFromProgression(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);
    return AptValueFactory::CreateBoolean(be_sk->GetIsIncomingCallFromProgression());
}

// 0x837E8FD0
/**
  \brief The index of the call played last.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
#line 1678
AptValue *SidekickCmdTranslator::sMethod_GetLastPlayedCallIndex(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();

    return AptValueFactory::CreateInteger(callMan->GetLastPlayedCallIndex());
}

// 0x837E9018
/**
  \brief Whether a call is playing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1686
AptValue *SidekickCmdTranslator::sMethod_GetIsCallPlaying(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    IncomingCallManager *callMan = fe.GetIncomingCallManager();
    bool isPlaying = callMan->GetIsCallPlaying();
    return AptValueFactory::CreateBoolean(isPlaying);
}

// 0x837E9068
/**
  \brief The my media replays screen opened.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1694
AptValue *SidekickCmdTranslator::sMethod_OpenMediaReplayNotify(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->OpenMediaReplayNotify();

    return AptValueFactory::CreateUndefined();
}

// 0x837E90B0
/**
  \brief The my media photos screen opened.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1703
AptValue *SidekickCmdTranslator::sMethod_OpenMediaPhotoNotify(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->OpenMediaPhotoNotify();
    return AptValueFactory::CreateUndefined();

}

// 0x837E90F8
/**
  \brief The downloaded replays screen opened: loads the thumbnails of the replays in the hard drive cache.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1712
AptValue *SidekickCmdTranslator::sMethod_OpenDLMediaReplayNotify(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    eastl::basic_string<char,eastl::allocator> jpgPathName;

    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        int numFiles = profileBackEnd->GetMaxBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays);
        for (int i = 0; i < numFiles; ++i)
        {
            if (profileBackEnd->IsSlotFull(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays, i))
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserDLReplaysJPEGTexture", 0) FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
        }


        fePic->Setup(profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Replays));
    }


    return AptValueFactory::CreateUndefined();
}

// 0x837E92E0
/**
  \brief The downloaded photos screen opened: loads the thumbnails of the photos in the hard drive cache.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1744
AptValue *SidekickCmdTranslator::sMethod_OpenDLMediaPhotoNotify(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    eastl::basic_string<char,eastl::allocator> jpgPathName;

    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        int numFiles = profileBackEnd->GetMaxBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos);
        for (int i = 0; i < numFiles; ++i)
        {
            if (profileBackEnd->IsSlotFull(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos, i))
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());


                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
        }


        fePic->Setup(profileBackEnd->GetBrowserFileCount(Sk8::BE::ProfileBackEnd::eBrowserMode_Download_Photos));
    }


    return AptValueFactory::CreateUndefined();
}

// 0x837E94C8
/**
  \brief The community videos screen opened: browses the videos of the photo order shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1777
AptValue *SidekickCmdTranslator::sMethod_OpenBCMediaReplayNotify(AptValue *pThis, int nParams)
{
    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));


    if (be_sk->GetCurrentBrowsingState() == Sk8::BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS)
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS);
    else if (be_sk->GetCurrentBrowsingState() == Sk8::BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS)
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS);
    else
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_MOST_RECENT_VIDEOS);

    return AptValueFactory::CreateUndefined();
}

// 0x837E9570
/**
  \brief The community photos screen opened: browses the photos of the video order shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1796
AptValue *SidekickCmdTranslator::sMethod_OpenBCMediaPhotoNotify(AptValue *pThis, int nParams)
{
    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));


    if (be_sk->GetCurrentBrowsingState() == Sk8::BackEndState_Sidekick::eBrowse_HIGHEST_RATED_VIDEOS)
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_HIGHEST_RATED_PHOTOS);
    else if (be_sk->GetCurrentBrowsingState() == Sk8::BackEndState_Sidekick::eBrowse_MOST_POPULAR_VIDEOS)
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_MOST_POPULAR_PHOTOS);
    else
        be_sk->PrepareBrowsingForState(Sk8::BackEndState_Sidekick::eBrowse_MOST_RECENT_PHOTOS);

    return AptValueFactory::CreateUndefined();
}

// 0x837E9618
/**
  \brief Asks the flow to open my uploaded footage.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1815
AptValue *SidekickCmdTranslator::sMethod_OpenSharedReplayNotify(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenMyMediaUploadedFootage *phone = new (kMemCategory_FE, "FlowMessage", 0) Sk8::Flow::StateMessage_OpenMyMediaUploadedFootage;
    manager.SendMessage(phone);
    return AptValueFactory::CreateUndefined();
}

// 0x837E96C8
/**
  \brief Asks the flow to open my uploaded photos.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1823
AptValue *SidekickCmdTranslator::sMethod_OpenSharedPhotoNotify(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenMyMediaUploadedPhotos *phone = new (kMemCategory_FE, "FlowMessage", 0) Sk8::Flow::StateMessage_OpenMyMediaUploadedPhotos;
    manager.SendMessage(phone);
    return AptValueFactory::CreateUndefined();
}

// 0x837E9778
/**
  \brief The community media browsing state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BackEndState_Sidekick::eBrowseCommunityState as an integer.
*/
#line 1831
AptValue *SidekickCmdTranslator::sMethod_GetCurrentBrowsingState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));

    return AptValueFactory::CreateInteger(be_sk->GetCurrentBrowsingState());
}

// 0x837E97C0
/**
  \brief The FMV screen opened: loads the thumbnails of the unlocked movies.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1839
AptValue *SidekickCmdTranslator::sMethod_OpenMediaFMVNotify(AptValue *pThis, int nParams)
{
    eastl::basic_string<char,eastl::allocator> jpgToLoad;

    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    int unlockedCount = 0;

    eMovie movieList[17] =
    {
        eMovie_God_Intro1,
        eMovie_God_Intro3,
        eMovie_Sponsor_Board_PlanB,
        eMovie_Sponsor_Board_Mystery,
        eMovie_Sponsor_Board_Zero,
        eMovie_Sponsor_Board_Baker,
        eMovie_Sponsor_Board_Flip,
        eMovie_Sponsor_Board_Alien,
        eMovie_Sponsor_Board_Almost,
        eMovie_Sponsor_Board_Girl,
        eMovie_Viral_Cole,
        eMovie_Viral_Hsu,
        eMovie_Viral_PJ,
        eMovie_Viral_Dill,
        eMovie_Viral_Busenitz,
        eMovie_Viral_Gonz,
        eMovie_Viral_Carroll
    };
    int total = 17;

    Sk8::BE::UnlockablesBackEnd *unlockBackEnd = static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));
    for (int i = 0; i < total; ++i)
    {
        jpgToLoad = "data\\movies\\";
        bool unlocked = unlockBackEnd->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_FMV, Sk8::BE::UnlockablesBackEnd::GetStringHash(FEMoviePlayer::GetMovieName(movieList[i])));
        if (unlocked)
        {
            jpgToLoad.append(FEMoviePlayer::GetMovieName(movieList[i]));
            jpgToLoad.append("THUMB.JPG");
            char mCacheFilePath[256];
            rw::core::stdc::Sprintf(mCacheFilePath, "%s", jpgToLoad.c_str());

            fePic->AddPicture(new (kMemCategory_FE, "FE_FMVs", 0) FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            unlockedCount++;
        }
    }

    fePic->Setup(unlockedCount);

    return AptValueFactory::CreateUndefined();

}

// 0x837E9A18
/**
  \brief A movie's name.
  \param pThis    Unused.
  \param nParams  One: the eMovie (parameter 0).
  \return         The name as a string.
*/
#line 1893
AptValue *SidekickCmdTranslator::sMethod_GetFMVName(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString(FEMoviePlayer::GetMovieName(static_cast<eMovie>(GetIntParam(0))));
}

// 0x837E9A50
/**
  \brief Whether the media list must reload after a deletion.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 1898
AptValue *SidekickCmdTranslator::sMethod_GetMediaDeletionReload(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    return AptValueFactory::CreateBoolean(be_sk->GetMediaDeletionReload());
}

// 0x837E9A98
/**
  \brief Clears the media reload request.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1905
AptValue *SidekickCmdTranslator::sMethod_ResetMediaDeletionReload(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->ResetMediaDeletionReload();
    return AptValueFactory::CreateUndefined();
}

// 0x837E9AE0
/**
  \brief Starts browsing community media in an order.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BackEndState_Sidekick::eBrowseCommunityState (parameter 0).
  \return         Undefined.
*/
#line 1913
AptValue *SidekickCmdTranslator::sMethod_PrepareBrowsingForState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    int browseState = GetIntParam(0);

    be_sk->PrepareBrowsingForState(static_cast<Sk8::BackEndState_Sidekick::eBrowseCommunityState>(browseState));

    return AptValueFactory::CreateUndefined();
}

// 0x837E9B38
/**
  \brief Opens the popup of a community video.
  \param pThis    Unused.
  \param nParams  One: the video's index (parameter 0).
  \return         Undefined.
*/
#line 1924
AptValue *SidekickCmdTranslator::sMethod_OpenBrowsebcvideosPopup(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));

    int selectedIndex = GetIntParam(0);
    be_sk->SetMediaSelectedIndex(selectedIndex);
    be_sk->OpenBrowseCommunityVideosPopup();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9B98
/**
  \brief Opens the popup of a community photo.
  \param pThis    Unused.
  \param nParams  One: the photo's index (parameter 0).
  \return         Undefined.
*/
#line 1936
AptValue *SidekickCmdTranslator::sMethod_OpenBrowsebcphotosPopup(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));

    int selectedIndex = GetIntParam(0);
    be_sk->SetMediaSelectedIndex(selectedIndex);
    be_sk->OpenBrowseCommunityPhotosPopup();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9BF8
/**
  \brief Rates the selected community media.
  \param pThis    Unused.
  \param nParams  One: the rating (parameter 0).
  \return         Undefined.
*/
#line 1948
AptValue *SidekickCmdTranslator::sMethod_RateMedia(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));

    be_sk->SetMediaSelectedRating(GetIntParam(0));

    be_sk->RateMedia();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9C58
/**
  \brief Prepares the downloaded footage screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1960
AptValue *SidekickCmdTranslator::sMethod_PrepareDownloadedMediaFootageScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->PrepareDownloadedMediaFootageScreen();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9CA0
/**
  \brief Prepares the downloaded photos screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1969
AptValue *SidekickCmdTranslator::sMethod_PrepareDownloadedMediaPhotoScreen(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->PrepareDownloadedMediaPhotoScreen();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9CE8
/**
  \brief Opens community media browsing: needs the privilege to view player-created content and a connection.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 1978
AptValue *SidekickCmdTranslator::sMethod_OpenBrowseCommunityMedia(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));


    if (!Sk8::Net::CanUserViewPlayerCreatedContent(Sk8::Net::Xbox2_GetUserIndex(), false))



    {
        be_sk->OpenCannotViewContentPopup();
    }
    else
    {
        if (!Sk8::Net::IsConnected())
            be_sk->OpenSignInPromptPopup();
        else
            be_sk->OpenBrowseCommunityMedia();
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837E9D70
/**
  \brief Opens the shared media selection (asks to sign in when offline).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 2002
AptValue *SidekickCmdTranslator::sMethod_OpenSharedMediaSelection(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));

    if (!Sk8::Net::IsConnected())
        be_sk->OpenSignInPromptPopup();
    else
        be_sk->OpenSharedMediaSelection();

    return AptValueFactory::CreateUndefined();
}

// 0x837E9DD8
/**
  \brief The sidekick screen to load.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The screen name as a string.
*/
#line 2015
AptValue *SidekickCmdTranslator::sMethod_GetScreenToLoad(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    return AptValueFactory::CreateString(be_sk->GetScreenToLoad());
}

// 0x837E9E48
/**
  \brief The profile screen to load.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The screen name as a string.
*/
#line 2024
AptValue *SidekickCmdTranslator::sMethod_GetProfileScreenToLoad(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    return AptValueFactory::CreateString(be_sk->GetProfileScreenToLoad());
}

// 0x837E9EB8
/**
  \brief Whether incoming calls are ignored.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 2033
AptValue *SidekickCmdTranslator::sMethod_ShouldIgnoreIncomingCalls(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    return AptValueFactory::CreateBoolean(be_sk->ShouldIgnoreIncomingCalls());
}

// 0x837E9F28
/**
  \brief Whether this is a party play game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
#line 2042
AptValue *SidekickCmdTranslator::sMethod_GetIsPartyPlay(AptValue *pThis, int nParams)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));

    bool isPartyPlay = gameBackEnd->GetGameMode() == Sk8::BE::CommonBackEnd::GM_PartyPlay;
    return AptValueFactory::CreateBoolean(isPartyPlay);
}

// 0x837E9F80
/**
  \brief Sets community media browsing up.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 2050
AptValue *SidekickCmdTranslator::sMethod_SetupBCMedia(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->SetupBCMedia();
    return AptValueFactory::CreateUndefined();
}

// 0x837E9FC8
/**
  \brief Ends community media browsing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 2058
AptValue *SidekickCmdTranslator::sMethod_ShutdownBCMedia(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    SkateReelManager *skatereelman = be_sk->GetSkateReelManager();
    skatereelman->SetBCMediaOpen(false);

    return AptValueFactory::CreateUndefined();
}

// 0x837EA020
/**
  \brief The Apt file of an online challenge location's image.
  \param pThis    Unused.
  \param nParams  One: the challenge index (parameter 0).
  \return         The path as a string.
*/
#line 2068
AptValue *SidekickCmdTranslator::sMethod_GetLocationImageSwf(AptValue *pThis, int nParams)
{


    int index = GetIntParam(0);
    int imageID = 0;

    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));
    if (index < onlineBackEnd->GetNumChallengeKeys())
    {
        unsigned __int64 challengeKey = onlineBackEnd->GetChallengeKey(index);
        Attrib::Gen::challenges challengeInfo(challengeKey, 0);
        imageID = challengeInfo.OnlineLocationImageNumber();
        if (imageID == 0)
        {

            XCORE_PRINT("FE", "This online challenge has a placeholder image!\n");
        }
    }
    const int kImagePathLength = 256;
    char imageFileName[kImagePathLength];
    rw::core::stdc::Snprintf(imageFileName, kImagePathLength, "source/images/locations/sidekick/%02d_locationimage_sm.swf", imageID);
    return AptValueFactory::CreateString(imageFileName);
}

} // namespace FE
} // namespace Sk8
