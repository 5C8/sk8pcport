// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::OnlineEventLog: the online HUD's event log, a ring buffer of localized messages built from network
/// events (players joining and leaving), game resets and challenge changes.

#include "onlineeventlog.h"

#include "be/be_players.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/apt/aptvariableintegration.h"
#include "fe/fe.h"
#include "net/net.h"
#include "net/NetUtil.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the HUD manager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The network singleton the log listens to.
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > TheNetwork;
/// The simulation singleton (owner of the challenge system).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

// 0x83807F90
/**
  \brief Creates an empty log (not yet listening to the network).
*/
OnlineEventLog::OnlineEventLog()
: mCurFirstEntry(0),
  mNumEntries(0),
  mIsInit(false)
{
    Reset();
}

// 0x83807FF8
/**
  \brief Empties the log: every slot's timer and state cleared, no entries, no joined players.
*/
void OnlineEventLog::Reset()
{
    for (int i = 0; i < NUM_EVENTS; ++i)
    {
        mTimer[i] = 0;
        mState[i] = eEventLogState_None;
    }

    mNumEntries = 0;
    mCurFirstEntry = 0;
    ResetJoinedList();
}

// 0x83808090
/**
  \brief Forgets the players collected since the last game reset.
*/
void OnlineEventLog::ResetJoinedList()
{
    mNumJoined = 0;
    for (int i = 0; i < Net::MAX_GAME_PLAYERS; ++i)
    {
        mJoinedPlayers[i] = -1;
    }
}

// 0x838080E8
/**
  \brief Starts listening to network events and messages.
*/
void OnlineEventLog::Init()
{
    TheNetwork::Get().RegisterListener(this);
    mIsInit = true;
}

// 0x83808130
/**
  \brief Stops listening to the network, if Init was called.
*/
void OnlineEventLog::Shutdown()
{
    if (mIsInit)
    {
        TheNetwork::Get().UnregisterListener(this);
        mIsInit = false;
    }
}

// 0x83808188
/**
  \brief The display state of an entry.
  \param eventIdx  Entry index, 0 being the oldest.
  \return          Its eEventLogState.
*/
eEventLogState OnlineEventLog::GetEventState(int eventIdx) const
{
    return mState[(mCurFirstEntry + eventIdx) % NUM_EVENTS];
}

// 0x838081C8
/**
  \brief The text of an entry.
  \param eventIdx  Entry index, 0 being the oldest.
  \return          Its text.
*/
const char *OnlineEventLog::GetEvent(int eventIdx) const
{
    return mEventEntries[(mCurFirstEntry + eventIdx) % NUM_EVENTS];
}

// 0x83808208
/**
  \brief Appends a message (starting its intro); when the log is full the oldest entry is dropped.
  \param eventMsg  The message text.
*/
void OnlineEventLog::AddEvent(const char *eventMsg)
{
    strncpy(mEventEntries[(mCurFirstEntry + mNumEntries) % NUM_EVENTS], eventMsg, MAX_MESSAGE_LENGTH);
    mTimer[(mCurFirstEntry + mNumEntries) % NUM_EVENTS] = 0;
    mState[(mCurFirstEntry + mNumEntries) % NUM_EVENTS] = eEventLogState_Intro;

    if (mNumEntries < NUM_EVENTS)
    {
        ++mNumEntries;
    }
    else
    {
        ++mCurFirstEntry;
    }

    AptVariableIntegration::UpdateOnlineEventLog();
}

// 0x83808320
/**
  \brief The number of entries in the log.
*/
int OnlineEventLog::GetCount() const
{
    return mNumEntries;
}

// 0x83808330
/**
  \brief Advances every entry's timer: the intro ends after EVENT_INTRO_TIME frames, the outro starts at
         EVENT_OUTRO_TIME and the entry is removed at EVENT_DELAY_TIME. Tells Apt when anything changed.
*/
void OnlineEventLog::Update()
{
    int deleteCount = 0;
    bool requireUpdate = false;

    for (int i = 0; i < mNumEntries; ++i)
    {
        mTimer[(mCurFirstEntry + i) % NUM_EVENTS]++;

        if (mTimer[(mCurFirstEntry + i) % NUM_EVENTS] == EVENT_INTRO_TIME && mState[(mCurFirstEntry + i) % NUM_EVENTS] != eEventLogState_None)
        {
            mState[(mCurFirstEntry + i) % NUM_EVENTS] = eEventLogState_None;
        }
        else if (mTimer[(mCurFirstEntry + i) % NUM_EVENTS] == EVENT_OUTRO_TIME && mState[(mCurFirstEntry + i) % NUM_EVENTS] != eEventLogState_Outro)
        {
            mState[(mCurFirstEntry + i) % NUM_EVENTS] = eEventLogState_Outro;
            requireUpdate = true;
        }
        else if (mTimer[(mCurFirstEntry + i) % NUM_EVENTS] >= EVENT_DELAY_TIME)
        {
            // Binary quirk, kept: this blanks the slot after the last entry, not the expired entry i.
            rw::core::stdc::Snprintf(mEventEntries[(mCurFirstEntry + mNumEntries) % NUM_EVENTS], 2, "#");
            mTimer[(mCurFirstEntry + i) % NUM_EVENTS] = 0;
            mState[(mCurFirstEntry + i) % NUM_EVENTS] = eEventLogState_None;

            ++deleteCount;
            requireUpdate = true;
        }
    }

    if (requireUpdate)
    {
        // Expired entries are always the oldest ones, so dropping them moves the start of the ring.
        mCurFirstEntry += deleteCount;
        mNumEntries -= deleteCount;
        AptVariableIntegration::UpdateOnlineEventLog();
    }
}

// 0x83808688
/**
  \brief Logs "<player> joined".
  \param playerName  The player's name.
*/
void OnlineEventLog::AddPlayerJoinMessage(const char *playerName)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0xF3D4CE49;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, playerName);
    AddEvent(buf);
}

// 0x838086D8
/**
  \brief Logs "<player> joined as an observer".
  \param playerName  The player's name.
*/
void OnlineEventLog::AddObserverJoinMessage(const char *playerName)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0xFF62B527;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, playerName);
    AddEvent(buf);
}

// 0x83808728
/**
  \brief Logs "<player> left".
  \param playerName  The player's name.
*/
void OnlineEventLog::AddPlayerLeaveMessage(const char *playerName)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0x5CB649FD;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, playerName);
    AddEvent(buf);
}

// 0x83808778
/**
  \brief Logs "<host> is now the host".
  \param hostName  The new host's name.
*/
void OnlineEventLog::AddHostChangeMessage(const char *hostName)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0xD9F9DE33;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, hostName);
    AddEvent(buf);
}

// 0x838087C8
/**
  \brief Logs that the host opened the session to the public.
  \param hostName  The host's name.
*/
void OnlineEventLog::AddOpenSessionToPublicMessage(const char *hostName)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0xBEDBD192;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, hostName);
    AddEvent(buf);
}

// 0x83808818
/**
  \brief Logs a location change, then the new challenge's type and location.
  \param challengeKey  Key of the challenge at the new location.
*/
#line 178
void OnlineEventLog::AddLocationChangeMessage(unsigned __int64 challengeKey)
{
    char buf[128];

    EA::Localizer::LocalizerManager::FormatString(buf, 0xC9CECCAA);
    AddEvent(buf);

    ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(challengeKey);
    XCORE_ASSERT(pActivity);
    Challenge::eChallengeTypes eventType = pActivity->ChallengeType();

    // Localized challenge type and location names; the first character of each (a format code) is skipped
    // when they go into the message.
    char chalTypeName[128];
    char chalName[128];
    EA::Localizer::LocalizerManager::FormatString(chalTypeName, EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(eventType)));
    EA::Localizer::LocalizerManager::FormatString(chalName, EA::Localizer::LocalizerManager::StringHash(pActivity->LocationID()));
    char buf2[128];
    EA::Localizer::LocalizerManager::FormatString(buf2, 0x78181D8E, &chalTypeName[1], &chalName[1]);
    AddEvent(buf2);
}

// 0x83808930
/**
  \brief Logs the start of the active mission's challenge, by challenge type.
*/
#line 199
void OnlineEventLog::AddChallengeStartMessage()
{
    char chalBuf[128];
    unsigned __int64 key = Sk8::BE::MissionBackEndManager::GetActiveMissionKey();
    ChallengeRuntime::cActivity *pActivity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    XCORE_ASSERT(pActivity);
    Challenge::eChallengeTypes eventType = pActivity->ChallengeType();
    unsigned int locId2 = EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(eventType));
    EA::Localizer::LocalizerManager::FormatString(chalBuf, locId2);

    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0xE2E8F5C0;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, &chalBuf[1]);
    AddEvent(buf);
}

// 0x83808A10
/**
  \brief Logs the end of the active mission's challenge, by challenge type.
*/
void OnlineEventLog::AddChallengeFinishMessage()
{
    char chalBuf[128];
    Challenge::eChallengeTypes eventType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();
    unsigned int locId2 = EA::Localizer::LocalizerManager::StringHash(GetOnlineChallengeName(eventType));
    EA::Localizer::LocalizerManager::FormatString(chalBuf, locId2);

    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0x20F48AD3;
    EA::Localizer::LocalizerManager::FormatString(buf, locId, &chalBuf[1]);
    AddEvent(buf);
}

// 0x83808A80
/**
  \brief Logs "<player> won".
  \param playerId  Index of the winning player in the players back end.
*/
void OnlineEventLog::AddChallengeWinnerMessage(int playerId)
{
    char buf[MAX_MESSAGE_LENGTH];
    unsigned int locId = 0x489C5105;

    Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));

    EA::Localizer::LocalizerManager::FormatString(buf, locId, playerBackEnd->GetPlayerName(playerId));
    AddEvent(buf);
}

// 0x83808AE8
/**
  \brief Network event handler: collects joining players (their join messages are logged at the next game
         reset, see OnMessage), logs observers joining and players leaving, and clears the log on
         disconnect or leaving the game.
  \param event  The network event.
*/
#line 242
void OnlineEventLog::OnEvent(const Sk8::Net::OutputEvent &event)
{
    // Join messages wait for the next game reset (OnMessage); leaving players are logged at once.
    switch (event.mType)
    {
    case Net::OE_PlayerJoin:
        {
            const Net::OutputEvent_PlayerJoin &playerJoin = static_cast<const Net::OutputEvent_PlayerJoin &>(event);
            if (playerJoin.mPlayer.userId == Net::GetLocalPeerID())
            {
                break;
            }

            if (playerJoin.mIsObserver)
            {
                AddObserverJoinMessage(playerJoin.mPlayer.name);
            }
            else
            {
                XCORE_ASSERT(mNumJoined >= 0 && mNumJoined < Net::MAX_GAME_PLAYERS);
                mJoinedPlayers[mNumJoined] = playerJoin.mPlayer.userId;
                ++mNumJoined;
            }
        }
        break;

    case Net::OE_PlayerLeave:
        {
            const Net::OutputEvent_PlayerLeave &playerLeave = static_cast<const Net::OutputEvent_PlayerLeave &>(event);

            // A player who leaves before the game reset is dropped from the joined list.
            for (int i = 0; i < mNumJoined; ++i)
            {
                if (playerLeave.mPlayer.userId == mJoinedPlayers[i])
                {
                    for (int j = i; j < mNumJoined - 1; ++j)
                    {
                        mJoinedPlayers[j] = mJoinedPlayers[j + 1];
                    }
                    --mNumJoined;
                    XCORE_ASSERT(mNumJoined >= 0);
                    break;
                }
            }

            AddPlayerLeaveMessage(playerLeave.mPlayer.name);
        }
        break;

    case Net::OE_GameJoined:
        {
            ResetJoinedList();
            const Net::OutputEvent_GameJoined &joined = static_cast<const Net::OutputEvent_GameJoined &>(event);
            if (joined.mGame != NULL)
            {
                if (Net::IsLocalPlayerParticipant())
                {
                    mNumJoined = 1;
                    mJoinedPlayers[0] = Net::GetLocalPeerID();
                }
                else
                {
                    mNumJoined = 0;
                }
            }
        }
        break;

    case Net::OE_Disconnected:
    case Net::OE_GameLeft:
        // Disconnected or left the game: the log (when it is shown) and the joined list are stale.
        // (Clear also empties the joined list, through Reset.)
        if (TheFrontEndManager::Instance().GetHudManager().IsOnlineHudEnabled())
        {
            Clear();
        }

        // Also when the online HUD is off.
        ResetJoinedList();
        break;

    default:
        break;
    }

}

// 0x83808DD8
/**
  \brief Network message handler: on a game reset, logs a join message for every player collected since
         the last one, then forgets them.
  \param message  The message.
  \param srcId    Unused.
*/
void OnlineEventLog::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId)
{
    switch (message->GetType())
    {
    case Net::MT_GameReset:
        for (int i = 0; i < mNumJoined; ++i)
        {
            if (Net::IsPlayerObserver(mJoinedPlayers[i]))
            {
                AddObserverJoinMessage(Net::GetPeerName(mJoinedPlayers[i]));
            }
            else
            {
                AddPlayerJoinMessage(Net::GetPeerName(mJoinedPlayers[i]));
            }
        }

        ResetJoinedList();
        break;
    }
}

// 0x83808EE8
/**
  \brief Empties the log and blanks every entry's text, then tells Apt.
*/
void OnlineEventLog::Clear()
{
    Reset();
    for (int i = 0; i < NUM_EVENTS; ++i)
    {
        rw::core::stdc::Snprintf(mEventEntries[i], 2, "#");
    }

    AptVariableIntegration::UpdateOnlineEventLog();
}

} // namespace FE
} // namespace Sk8
