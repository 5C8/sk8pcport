// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Career progression manager: open and completed challenges, coverage moments, sponsorships, pro
/// challenges and the actions (unlocks, calls, cameraman moments) that completing a challenge triggers.

#ifndef CHALLENGE_PROGRESSIONMANAGER_H
#define CHALLENGE_PROGRESSIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_profile.h"
#include "EASTL/queue.h"
#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "generated/eventsys/messages/cmsgprogressdoboardsponsor.h"
#include "challenge/progressiondata.h"
namespace Attrib {
namespace Gen {

class challenges;

} // namespace Gen
} // namespace Attrib

struct cImportedChallengeWrapper;
class cMsgProgressActionDone;
class cMsgProgressDoBoardSponsor;

/// The career progression manager: decides which challenges are open, tracks completion per path,
/// coverage moments and sponsor flow, and runs the actions completed challenges trigger.
class cProgressionManager
{
public:
    /// Coverage moments: progression milestones, reached at the point thresholds of mCoverageMomentThresholds.
    enum eCoverageMoment
    {
        eCoverageMoment_1 = 0,
        eCoverageMoment_2 = 1,
        eCoverageMoment_3 = 2,
        eCoverageMoment_4 = 3,
        eCoverageMoment_5 = 4,
        eCoverageMoment_6 = 5,
        eCoverageMoment_7 = 6,
        eCoverageMoment_Total = 7,
    };

    /// Kinds of action a completed challenge triggers (ProcessActions).
    enum eActionType
    {
        eActionType_Unlock = 0,
        eActionType_ROP = 1,
        eActionType_Screen = 2,
        eActionType_Promotion = 3,
        eActionType_HeroLevelUp = 4,
        eActionType_AntiHeroLevelUp = 5,
        eActionType_CellCall = 6,
        eActionType_Sponsorship = 7,
        eActionType_CameramanMoment = 8,
        eActionType_None = 9,
    };

    typedef eastl::vector<cImportedChallengeWrapper *,eastl::allocator> tImportedChallengeVector;
    typedef eastl::vector<cImportedChallengeWrapper *,eastl::allocator> tProgressionChallengeVector;
    /// Capacity of mNewlyOpenedChallenges.
    enum
    {
        MAX_NUM_NEW_CHALLENGES = 180,
    };

    typedef eastl::fixed_vector<int,32,1,eastl::allocator> tTriggeredSingleInstanceCameraManSpeech;
    typedef eastl::fixed_vector<enum Sk8::FE::eIncomingCalls,32,1,eastl::allocator> tTriggeredSingleInstanceCellPhoneCalls;
    /// Progression state: normal career, pro challenges, a sponsor choice pending, game complete.
    enum eState
    {
        eStateNormal = 0,
        eStateProChallenge = 1,
        eStateBoardSponsor = 2,
        eStateShoeSponsor = 3,
        eStateWheelSponsor = 4,
        eStateTruckSponsor = 5,
        eStateGameComplete = 6,
        eNumStates = 7,
    };

    /// Hero / anti-hero point threshold of one coverage moment.
    struct tLimit
    {
        int mHeroPoints;
        int mAntiHeroPoints;
    };

    /// A NIS (cutscene) by name: its movie and whether it is an FMV.
    struct tNIS_Lookup
    {
        const char *mName;
        Sk8::FE::eMovie mMovieEnum;
        bool mIsFMV;
    };

    typedef eastl::fixed_vector<unsigned int,32,1,eastl::allocator> tUnlockableLocations;
    /// The speech event a pro character plays for a pro challenge.
    struct tProChallengeSpeech
    {
        const char *challengeName;
        Sk8::Audio::eSk8Characters character;
        int eventId;
    };

private:
    int mNewlyOpenedChallenges[180];
    eastl::fixed_vector<int,32,1,eastl::allocator> mTriggeredSingleInstanceCameramanSpeech;
    eastl::fixed_vector<enum Sk8::FE::eIncomingCalls,32,1,eastl::allocator> mTriggeredSingleInstanceCellPhoneCalls;
    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> mAllChallenges;
    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> mOpenChallenges;
    char *mFileHead;
    int mCachedAllChallengeCount;
    int mCachedCompleteChallengeIndex;
    int mChallengeIndex;
    int mActionIndex;
    cProgressionManager::eActionType mActionType;
    Hermes::SmartHandle mMsgActionDoneHandler;
    Hermes::SmartHandle mMsgSponsorFlowHandler;
    eastl::queue<int,eastl::deque<int,eastl::allocator,64> > mSponsorFlowQueue;
    cProgressionManager::eState mState;
    static cProgressionManager::tLimit mCoverageMomentThresholds[];
    static cProgressionManager::tNIS_Lookup mNISLookupTable[];
    eastl::fixed_vector<unsigned int,32,1,eastl::allocator> mUnlockableLocations;
    eastl::vector<unsigned __int64,eastl::allocator> mShopChallenges;
    eastl::vector<unsigned __int64,eastl::allocator> mTeleporterChallenges;
    eastl::vector<unsigned __int64,eastl::allocator> mPlayableChallenges;
    static cProgressionManager::tProChallengeSpeech mProChallenges[];

public:
    cProgressionManager();

    ~cProgressionManager();

    void Update();

    void AdvanceToChallenge(unsigned __int64 key);

    int FindIndex(unsigned __int64 key);

    int FindIndex(const char *challengeName);

private:
    bool ShouldBeOpen(const int challenge_index);

public:
    bool ShouldBeOpen(unsigned __int64 key);

    bool ShouldBeOpen(const char *challengeName);

    void WinChallenge(const char *challengeName);

    void LoseChallenge(const char *challengeName);

    void CloseChallenge();

    void ResetCareerData();

    void LoadBinaryData();

    void UnloadBinaryData();

    void PopulateMetaData();

    void PrintOpenChallenges();

    bool IsBasicTutorialsCompleted();

    /// True while the pro challenge pool is open: in the pro challenge state or waiting for the board sponsor choice.
    bool IsProPoolOpen()
    {
        return mState == eStateProChallenge || mState == eStateBoardSponsor;
    }

    bool IsChallengePinchPoint(unsigned __int64 key);

    bool IsChallengeCoverageMoment(unsigned __int64 key) const;

private:
    bool IsChallengeCompleted(int index);

public:
    bool IsChallengeCompleted(const char *challenge_name);

    bool IsChallengeCompleted(unsigned __int64 key);

    Sk8::BE::eMapProgCategory GetChallengePath(unsigned __int64 key);

    int GetChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path);

    int GetChallengeCount(Sk8::Challenge::eChallengeTypes type);

    int GetOpenChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path);

    int GetCompletedChallengeCount(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path);

    void GetAllChallenges(eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetAllChallenges(Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetOpenChallenges(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetOpenChallenges(Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetOpenChallenges(eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetCompletedChallenges(Sk8::Challenge::eChallengeTypes type, Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetCompletedChallenges(Sk8::Challenge::eChallengeTypes type, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetCompletedChallenges(Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    void GetAllNewUnlockedChallenges(Sk8::BE::eMapProgCategory path, eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list, bool includeGenericPaths);

    unsigned __int64 GetLastCompletedChallenge() const;

    cProgressionManager::eCoverageMoment GetCoverageMomentIndex(Sk8::BE::eMapProgCategory path);

    float GetProgressionTowardsNextCoverage(Sk8::BE::eMapProgCategory path, int points);

    float GetProgressionTowardsNextCoverage(Sk8::BE::eMapProgCategory path);

    void UpdateMiniMapIcons();

    void SpotFound(const char *challenge_name);

    void GetOwnedSpots(eastl::vector<cImportedChallengeWrapper *,eastl::allocator> *ret_list);

    Sk8::BE::eSpotStatus GetSpotStatus(unsigned __int64 key);

    int GetSpotABD(unsigned __int64 key);

    void SetSpotABD(unsigned __int64 key, float fltNewABD);

    int GetRewardCash(unsigned __int64 key);

    void GetBestScore(unsigned __int64 key, float &place_1st, float &place_2nd, float &place_3rd);

    int GetEventCash(unsigned __int64 key);

    int GetSponsorCash(unsigned __int64 key, Sk8::BE::ProfileBackEnd::eSponsorType sponsorType);

    void ReceiveSponsorFlowMessage(const cMsgProgressDoBoardSponsor &msg);

    void ReceiveActionDoneMessage(const cMsgProgressActionDone &msg);

    bool IsWaitingForSponsorChoice(Sk8::BE::ProfileBackEnd::eSponsorType sponsor) const;

    int GetPlayableChallengeCount() const
    {
        return mPlayableChallenges.size();
    }

    bool IsPlayableChallenge(unsigned __int64 challengeKey) const;

    bool IsProgressionCompleted();

    void UpdateClosestTrainStation();

    bool IsShopAvailable(const Attrib::Gen::challenges *activity);

    bool IsThrasherPathOpen();

    bool IsPathCompleted(Sk8::BE::eMapProgCategory path);

    void ProfileChanged();

private:
    void PlaySponsorSpeech();

    int HowManyChallenges();

    bool Completion1_AdidasPromo();

    bool Completion2_AdidasPromo();

    void EvaluateProChallengeState();

    void UpdateOpenChallenges();

    void DoCompletionAction();

    void UpdateOpenChallenges_normal();

    void UpdateOpenChallenges_prochallenge();

    void UpdateOpenChallenges_SponsorPinchPoint();

    void UpdateOpenChallenges_proskatechallenge();

    int GetNumberOfAvailableProSkateChallenges();

    void UpdateOpenChallenges_GameComplete();

    bool ArePrereqsPassed(int index);

    void FilterOpenChallengesBy_ExclusionPool();

    void FilterOpenChallengesBy_Rank();

    bool DoProChallengeState(const char *pool);

    float GetProgressionTowardsCoverage(Sk8::BE::eMapProgCategory path, cProgressionManager::eCoverageMoment moment);

    bool ShouldBeOpenFreeskate(unsigned __int64 challengeKey);

    bool ShouldLocationBeOpen(const char *name);

    bool IsMegaCompoundAvailable();

    bool IsXGamesComplete();

    bool IsProSkateChallenge(cImportedChallengeWrapper *challenge);

    bool IsProSkateChallenge(int index);

    bool IsProSkateChallenge(const char *challengeName);

    void WinChallenge_UpdateProgressionPoints();

    bool IsChallengePool(const char *s1, int challenge_index);

    const char *GetLastBasicTutorialFlowChallenge();

    void DoROP(int index);

    void DoSponsorship(const char *sponsor);

    bool ValidCameramanSpeech(const char *audioTag, bool addToList);

    bool DoCameramanMoment(const char *audioTag);

    bool ValidCellPhoneMoment(const char *cellid, bool addToList);

    bool DoCellPhoneMoment(const char *cellid);

    void DoUnlocks(const char *unlockString);

    bool Do101(const char *screenString);

    void DoSkateShop(const char *skateShopString);

    void ProcessActions();

    void UpdateOwnTheSpotRewardActions(const char *challengeName);

    void UpdateProBoardRewardActions(const char *challengeName);

    void UpdateOnOpenAction();

    static void OnTutorialCompletedSelect(int popupId, int result, void *pObject);
};

void AdvanceNextChallenge(void *ptr);

void AdvanceSkaterboardProPool(void *ptr);

void AdvanceThrasherProPool(void *ptr);

extern const Sk8::Audio::eSk8Characters CAMERAMANCHARACTER;
extern const Sk8::Audio::eSk8Characters PHOTOGRAPHERCHARACTER;
extern const Sk8::Audio::eSk8Characters ANNOUNCERCHARACTER;
extern const int RACEPASSING_SPEECH_EVENTID;
extern const int RACEPASSED_SPEECH_EVENTID;

/// game types. (The menu item enums tMIGainFocus, tMIR, tMenuItemFlags and tMenuKeys are in
/// util/menu/menuitem/menuitem.h.)
struct tProSkateInfo
{
    const char *ProCharacterName;
    const char *ChallengeName;
    unsigned __int64 ChallengeKey;
    bool IncludeInCount;
};

extern tProSkateInfo kProSkateMatchs[15];

#endif // CHALLENGE_PROGRESSIONMANAGER_H
