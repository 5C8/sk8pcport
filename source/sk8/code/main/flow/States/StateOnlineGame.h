// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineGame: the online game flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINEGAME_H
#define MAIN_FLOW_STATES_STATEONLINEGAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "fe/hud/hudmanager.h"
#include "util/debugstringref.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net
} // namespace Sk8

namespace rw {
namespace core {
namespace filesys {

class DirectoryEntry;

} // namespace filesys
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Flow {

/// The online game state (STATE_OnlineGame): joins an online game (DoJoinOnlineGame): checks and uploads the player's
/// character recipe, joins the game and keeps the online game timer updated while the game runs.
class StateOnlineGame : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 3,
    };

    enum RECIPE_STATUS
    {
        RS_UKNOWN = 0,
        RS_UPLOADED = 1,
        RS_NOT_UPLOADED = 2,
    };

    typedef eastl::fixed_vector<__int64,6,1,eastl::allocator> PeerLoadingCont;
    enum LoadingState
    {
        LS_Unloaded = 0,
        LS_FrontEnd = 1,
        LS_Streamer = 2,
        LS_ChallengeHull = 3,
        LS_Boundary = 4,
        LS_Loaded = 5,
    };

private:
    bool mConnected;
    bool mLobbySkate;
    bool mFreeSkate;
    bool mChallengeSkate;
    bool mChallengeComplete;
    bool mChallengeCleanupDone;
    bool mNeedsNewGameReset;
    bool mShutdownStreamer;
    bool mInReplay;
    bool mGameLeaderChanged;
    Sk8::Net::Ptr<Sk8::Net::Message_GameReset> mReset;
    Sk8::Net::Ptr<Sk8::Net::Message_GameAttributes> mGameAttribs;
    Sk8::Net::Ptr<Sk8::Net::Message_GameAllPlayersComplete> mComplete;
    Sk8::Net::Ptr<Sk8::Net::Message_GameFinalResults> mFinalResultsMsg;
    Sk8::Net::Ptr<Sk8::Net::Message_GameExitPostChallenge> mExitResultsDisplayMsg;
    Sk8::Net::Ptr<Sk8::Net::Message_GameChange> mChangeMsg;
    Sk8::Net::ChallengeType mChallengeType;
    eastl::fixed_string<char,128,1,eastl::allocator> mWorldFile;
    unsigned __int64 mChallengeKey;
    Sk8::DebugStringRef mStateRef;
    unsigned __int64 mLockRoomTime;
    unsigned __int64 mStartGameTime;
    char mPlayerToWatch[32];
    Sk8::Net::SpectatorModeFilter mFilter;
    Sk8::FE::eSk8HUDState mLoadingScreen;
    StateOnlineGame::LoadingState mLoadingState;
    unsigned int mRoomOpenTime;
    unsigned int mLockedRoomTime;
    unsigned int mMaxGameTime;
    unsigned int mHurryTime;
    unsigned int mPostEventDisplayTime;
    unsigned int mStreamWaitTimeHack;
    eastl::fixed_vector<__int64,6,1,eastl::allocator> mRecipesToLoad;
    unsigned int mOldLoadSequenceNumber;
    unsigned int mCurrentLoadSequenceNumber;
    Sk8::Net::Ptr<StateMessage> mStateMessage;
    StateOnlineGame::RECIPE_STATUS mIsRecipeUploaded;
    __int64 mCurrentGameRoomLeaderPeerID;
    Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> mPresenceHandler;
    eastl::vector<unsigned __int64,eastl::allocator> mChallengeKeys;
    bool mLoadingNIS;
    bool mBlackScreenEnabled;
    int mBlackScreenRefCount;

public:
    // 0x82C6ADA8, 0x82C6ADB8 (on one line of the original header)
#line 23
    virtual StateType GetType() const { return STATE_OnlineGame; } virtual const char *GetName() const { return "StateOnlineGame"; }

    StateOnlineGame(Manager *manager);

    void DoJoinOnlineGame(const Sk8::Net::Ptr<StateMessage> &msg);

    unsigned __int64 GetRoomLockTime() const;

    unsigned __int64 GetGameStartTime() const;

private:
    void JoinGame();

    void Reset();

    void CheckRecipeState(EventType event);

    void UploadRecipeState(EventType event);

    void JoinGameState(EventType event);

    void SetupGame(EventType event);

    void LoadGame(EventType event);

    void LoadLocalRecipe(EventType event);

    void WaitForStreamer(EventType event);

    void PreloadRecipes(EventType event);

    void LoadBoundary(EventType);

    void LoadFrontEnd(EventType);

    void LobbySkate(EventType event);

    void LobbySkateLoading(EventType event);

    void LobbySkateReplay(EventType event);

    void ChallengeSkate(EventType event);

    void WaitingForGameToFinish(EventType event);

    void SendPlayerResults(EventType event);

    void DisplayFinalResults(EventType event);

    void WaitForDisplayExitAndCheckAchievements(EventType event);

    void RecycleGame(EventType event);

    void LeaveGame(EventType event);

    void UnloadGame(EventType event);

    void HandleLobbySkateReset();

    bool SetupInitalGameInfo();

    void UpdateGameAttributes();

    void UpdateGameInfo();

    void HandlePlayerLeave(__int64);

    void ReportLocalPlayerResults();

    void UpdatePresence();

    void SelectNextChallenge();

    void UpdateOnlineTimerState();

    void CheckOnConnectAchievements();

    void DetermineGameLeader();

    void EnterLobbySkate();

    bool UpdateLoad();

    void SetupFrontEnd();

    void SetupBoundary();

    void SetupStreamer();

    void SetupChallengeHull();

    bool IsFrontEndReady();

    bool IsBoundaryReady();

    bool IsStreamerReady();

    bool IsChallengeHullReady();

    bool UpdateUnload();

    void ShutdownFrontEnd();

    void ShutdownBoundary();

    void ShutdownStreamer();

    void ShutdownChallengeHull();

    bool IsFrontEndShutdown();

    bool IsBoundaryShutdown();

    bool IsStreamerShutdown();

    bool IsChallengeHullShutdown();

    void SendLoadRequest();

    void SetupChallengeKeys();

    void PauseSim();

    void UnpauseSim();

    void EnableBlackBackground();

    void DisableBlackBackground(bool ensureItsGone);

    bool HasBlackBackgroundBeenRendered();

    void CloseFEScreens();

    bool IsFEScreenLoading();

#line 120
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

#line 122
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEnterState();

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId);
};

} // namespace Flow

FE::HudManager::eChallengeHud GetChallengeHud(Net::ChallengeType type);

BE::CommonBackEnd::GameQuality GetGameQuality(unsigned int numPlayers);

namespace Flow {

bool IsTextureEntry(rw::core::filesys::DirectoryEntry &entry);

void GetWorldFile(const char *world, char *worldFile, unsigned int maxSize);

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEGAME_H
