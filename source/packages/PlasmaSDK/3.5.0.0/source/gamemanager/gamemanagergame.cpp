// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerGameImpl and GameManagerHostedGameImpl: joining, playing in and hosting a game manager game
/// (theater transactions, system packets between host and players, Xbox 360 session, VoIP, host migration).

#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/clubmanager/clubmanager.h"
#include "fesl/internal/clubmanager/clubmemberimpl.h"
#include "fesl/telemetrymanager.h"
#include "fesl/threads.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagerqueuedplayerlistimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"

#include <string.h>
#include <winsockx.h>
#include <xonline.h>
#include <xtl.h>

namespace Fesl {

/// Largest packet of game data or system data the game manager sends (IncomingSystemPacket::mData holds one).
#define GAMEMANAGER_DATA_PACKET_SIZE_MAX 1200

/// Version of the game manager's system packet protocol, sent in HELLO and checked in HOST_HELLO.
#define GAMEMANAGER_PROTOCOL_VERSION 20















GameManagerGame::~GameManagerGame() {}  // 0x8330C3C0
GameManagerQueuedGame::~GameManagerQueuedGame() {}  // 0x8330C3F0
// 0x8330C420
GameManagerGameImpl::GameManagerGameImpl() : mXb360Session()
{
    Clear();

    // Room for two received system packets; Alloc grows the queue when more arrive.
    mIncomingSystemQueue.Alloc(2, 2, false, false);
    memset(mPacketCallbacks, 0, sizeof(mPacketCallbacks));

    // The communicator (friends, invites, blocked users) is only there once the connection is ready.
    mCommunicatorAvailable = HubSingle::ConnInstance()->GetStatus() == CONNECTION_READY && ServiceHubImpl::Instance()->GetCommunicatorBase() != NULL;

    // Listen to the communicator for blocked users (they are muted and kept out of hosted games).
    if (mCommunicatorAvailable)
    {
        HubSingle::Instance()->GetCommunicator()->AddListener(this);
    }

    // The Xbox 360 session of the game, and the system notifications (mute list changes) Idle polls.

    mXb360Session.Initialize();

    mXb360NotificationListener = XNotifyCreateListener(XNOTIFY_SYSTEM);

    // The system packets a player of the game handles; the hosted game adds the host's own
    // (hello, roster ack, join query result, goodbye, connection change, relay request, start game ready).
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_HELLO,
                     this, &GameManagerGameImpl::OnHostHelloReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_ROSTER_ELEM,
                     this, &GameManagerGameImpl::OnHostRosterElemReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN,
                     this, &GameManagerGameImpl::OnPlayerJoinReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY,
                     this, &GameManagerGameImpl::OnPlayerJoinQueryReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_MESH_ESTABLISHED,
                     this, &GameManagerGameImpl::OnPlayerJoinFullMeshReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_COMPLETE,
                     this, &GameManagerGameImpl::OnJoinCompleteReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_LEFT,
                     this, &GameManagerGameImpl::OnPlayerLeftReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_RELAY_MESSAGE,
                     this, &GameManagerGameImpl::OnRelayMessageReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_PROPERTY_CHANGE,
                     this, &GameManagerGameImpl::OnHostPropertyChangeReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_START_GAME_REQUEST,
                     this, &GameManagerGameImpl::OnStartGameRequestReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_START_GAME,
                     this, &GameManagerGameImpl::OnStartGameReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_END_GAME,
                     this, &GameManagerGameImpl::OnEndGameReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_VOIP_ENABLED_CHANGE,
                     this, &GameManagerGameImpl::OnVoipEnabledChangePacketReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_VOIP_RECEIVER_CHANGE,
                     this, &GameManagerGameImpl::OnVoipReceiverChangePacketReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_MIGRATION_FINISH,
                     this, &GameManagerGameImpl::OnHostMigrationCompleteReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_PLAYGROUP_CHANGE,
                     this, &GameManagerGameImpl::OnPlayerPlayGroupChangeReceived);
}
// 0x8330C918
GameManagerGameImpl::~GameManagerGameImpl()
{
    // The players go first; the host player owns the host link.

    mActiveList.RemoveAll();
    mPlayerList.RemoveAll();

    // The local player was one of them.
    mLocalPlayer = NULL;

    // Tell the theater the game is left (no answer is waited for).
    char buf[256];
    Transaction ft(buf, sizeof(buf));
    ServiceHubImpl::Instance()->GetTheaterService()->LeaveGame(&ft, mLobbyRef, mGameRef);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft);

    // The game is no longer joinable through presence.
    UpdateGamePresenceSettings(true);

    // VoIP ends with the game.
    mGameManager->ShutdownVoip();

    // Without a host player (the join never got that far) nobody else deletes the host link.

    if (mHostPlayer == NULL && mHostLink != NULL)
    {
        delete mHostLink;
        mHostLink = NULL;
    }

    // The packet handlers that need the game; ClearPacketHandler resets them for the next game.
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_HELLO);
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_HOST_ROSTER_ELEM);
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN);
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY);
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_MESH_ESTABLISHED);
    ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_LEFT);

    // Invites to this game are no longer valid.
    CommunicatorImpl *commimpl = (CommunicatorImpl *)HubSingle::Instance()->GetCommunicator();
    if (mCommunicatorAvailable && commimpl != NULL)
    {
        commimpl->RevokeAllGameInvites();
        commimpl->RemoveListener(this);
    }

    // Packets queued by the receive thread.
    Threads::Instance()->Enter();
    mIncomingSystemQueue.RemoveAll();
    Threads::Instance()->Leave();

    // The game browser game the queue was looked up with.
    if (mQueuedGameBrowserGame != NULL)
    {
        mQueuedGameBrowserGame->RemoveRef();
    }

    // The Xbox 360 session and the notification listener.

    mXb360Session.Shutdown();

    if (mXb360NotificationListener != NULL)
    {
        CloseHandle(mXb360NotificationListener);
        mXb360NotificationListener = NULL;
    }

    // Callbacks still pending for this game (theater transactions, the queued game lookup) must not
    // reach the deleted object.

    static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor())->CancelByTransactorObject(this);

    // The game browser's lookup of the queued game.
    ServiceHubImpl::Instance()->GetGameBrowserImpl()->CancelLookupGameRequest(this);

    Clear();
}

/// Whether the local player is the game's host: it hosts the game, or it is the first participant
/// of the player list.
// 0x8330CDA8
bool GameManagerGameImpl::IsGameHost() const
{
    if (mIsHosting)
    {
        return true;
    }
    else
    {
        // Otherwise the host is the first participant; a local observer never hosts.
        if (mLocalPlayer != NULL && mLocalPlayer->GetPlayerType() == GAME_PLAYER_TYPE_PARTICIPANT)
        {
            unsigned int count = GetPlayerCount();
            for (unsigned int i = 0; i < count; ++i)
            {
                GameManagerPlayer *player = GetPlayerByIndex(i);
                if (player->GetPlayerType() == GAME_PLAYER_TYPE_PARTICIPANT)
                {
                    // The first participant decides.
                    return player->GetUserId() == mLocalPlayer->GetUserId();
                }
            }
        }
    }
    return false;
}
// 0x8330CF38
void GameManagerGameImpl::Clear()
{
    mGameManager = NULL;
    mDispatcher = NULL;
    mGameType = THEATER_GAME_TYPE_GAME;
    mGameState = GAMEMANAGER_GAME_STATE_NULL;

    mOverrideListenPortOffset = 0;
    mIsHosting = false;
    mHostLink = NULL;
    mHostPlayer = NULL;
    mHostUserId = 0;
    mLocalPlayer = NULL;
    mLastHostPlayerRef = 0;
    mLocalPlayerRef = 0;
    mLocalPlayerType = GAME_PLAYER_TYPE_PARTICIPANT;

    mFirstConnectionMade = false;
    mAllowUnsafeDeliveries = false;
    mRosterElemCount = 0;
    mRosterElemSize = 0;

    mDestroyFlag = NONE;
    mDestroyError = 0;
    mDestroyReason = 0;
    mNetworkType = GAMEMANAGER_CLIENT_SERVER;
    mCurrentJoinMode = GAMEMANAGER_JOIN_MODE_OPEN;
    mCurrentJoinFlags = 0;
    mHostMigrationEnabled = false;
    mRanked = false;
    mEnableGamePresenceUpdates = true;
    mJoinInProgress = true;
    mJoinViaPresence = true;
    mInviteStatus = GAMEMANAGER_INVITE_STATUS_ENABLED;
    mInProgress = false;

    // Participants and observers.
    for (int i = 0; i < 2; ++i)
    {
        mPlayerTypeCapacity[i] = 0;
        mPlayerTypeCount[i] = 0;
        mVoipEnabledForPlayerType[i] = false;
    }

    mVoipType = GAMEMANAGER_VOIP_TYPE_MESH;
    mGameVoipEnabled = true;
    mLastHWVoipEnabled = false;

    mDelayConnLostSignalTime = 0;
    mDelayConnLost = false;

    mDataExtender = NULL;

    mQueuedGameBrowserGame = NULL;
    mQueuePosition = 0;
    mQueueSize = 0;

    // The listener handle itself is closed by the destructor.
    mXb360NotificationListener = NULL;

    // Messages waiting to be resent, and the blocks their data was copied into.

    mMessageBackupList.clear();
    mMessageBackupPool.clear();
}
// 0x8330D1C8
void GameManagerGameImpl::BackupMessage(unsigned int size, const char *data, int player)
{
    AllocNamePusher tempMemPusher("GameManagerHostedGameImpl::BackupMessage");
    Debug::Instance()->Log("GM: System message failed to send. Backing up.\n");
    // Keeps a system message that failed to send (size bytes of data, to player ref player; -1: the host)
    // for ProcessBackedupMessages: the data goes into the first block of mMessageBackupPool with room.
    BackupMessageDataHeapT *dataHeap = NULL;
    plasma_eastl::list<BackupMessageDataHeapT,plasma_eastl::allocator>::iterator i = mMessageBackupPool.begin();
    while (i != mMessageBackupPool.end())
    {
        // mUsed bytes of the block are taken.
        if (i->mUsed < sizeof(i->mHeap) && size <= sizeof(i->mHeap) - i->mUsed)
        {
            dataHeap = &*i;
            break;
        }
        else
            ++i;
    }

    // None has room: the pool is expected to be empty then (one block holds every backed-up message).
    if (dataHeap == NULL)
    {
        FESL_VERIFY(mMessageBackupPool.size() == 0);
        mMessageBackupPool.push_front();
        dataHeap = &mMessageBackupPool.front();
    }

    // Copy the message into the block and remember where it went.
    char *dataPtr = &dataHeap->mHeap[dataHeap->mUsed];
    memcpy(dataPtr, data, size);
    dataHeap->mUsed += size;

    // Idle resends it from there.
    mMessageBackupList.push_back(BackupMessageT(size, dataPtr, player));
}
// 0x8330D3D0
void GameManagerGameImpl::ProcessBackedupMessages()
{
    AllocNamePusher tempMemPusher("GameManagerHostedGameImpl::ProcessBackedupMessages");

    // Resends the backed-up system messages (BackupMessage) over the link of the player each goes to (or
    // the host link). Messages with no link are dropped; those whose send fails stay for the next Idle. A sent
    // message's data is cut out of its block by moving the rest of the block down; the mData of the
    // messages backed up after it in the same block is not adjusted (as in the binary).




    plasma_eastl::fixed_list<BackupMessageT,32,1>::iterator msgItr = mMessageBackupList.begin();

    while (msgItr != mMessageBackupList.end())
    {
        // The link the message goes over: the host link, or the peer link of its player.
        GameManagerConnection *link = NULL;
        if (msgItr->mPlayer == -1)
        {
            // To the host.
            link = GetHostConnection();
        }
        else
        {
            // To a player, while it is still in the game.
            GameManagerPlayerImpl *plyr = GetPlayerByRefInternal(msgItr->mPlayer);
            if (plyr != NULL)
                link = plyr->GetPeerLink();
        }

        // No link (the player or host is gone): drop the message; else send it reliable, system, encrypted.
        if (link == NULL || link->SendData(msgItr->mData, msgItr->mSize, true, true, true) == ERR_OK)
        {
            // Sent (or dropped): cut the message's data out of the block that holds it.




            plasma_eastl::list<BackupMessageDataHeapT,plasma_eastl::allocator>::iterator heapItr = mMessageBackupPool.begin();
            while (heapItr != mMessageBackupPool.end())
            {
                if ((*msgItr).mData >= (*heapItr).mHeap && (*msgItr).mData < (*heapItr).mHeap + sizeof((*heapItr).mHeap))
                {
                    // Move the rest of the block down over the message.


                    memmove(msgItr->mData, msgItr->mData + msgItr->mSize, sizeof(heapItr->mHeap) - msgItr->mSize - (msgItr->mData - heapItr->mHeap));
                    heapItr->mUsed -= msgItr->mSize;
                    break;
                }
                else
                    ++heapItr;
            }

            msgItr = mMessageBackupList.erase(msgItr);
        }
        else
        {
            // Try again on the next Idle.


            ++msgItr;
        }
    }




}
// 0x8330D698
void GameManagerGameImpl::Idle(unsigned long curMillis)
{
    // Resend what failed to send before.
    ProcessBackedupMessages();

    // The host link.
    if (mHostLink != NULL)
        mHostLink->Idle(curMillis);


    if (mHostLink != NULL)
        mHostLink->IdleUnsecure(curMillis);

    // The player links (a client/server game has only the host link).
    if (IsPeerToPeer() || IsHosting())
    {
        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
            player->Idle(curMillis);
        }
    }

    // System packets the receive thread queued.
    ProcessIncomingSystemPackets();

    // Tell the others when the local player's voice hardware (headset) comes or goes.
    if (mLocalPlayer != NULL && mLocalPlayer->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
    {
        bool voipEnabled = mGameManager->IsVoipLocalHWAvailable();
        if (voipEnabled != mLastHWVoipEnabled)
        {
            mLastHWVoipEnabled = voipEnabled;
            mLocalPlayer->SetVoipHWEnabled(voipEnabled);
            SendVoipEnabledChangePacket();
        }
    }

    if (mDelayConnLost)
    {
        // A lost host connection is reported only after CONN_LOST_SIGNAL_DELAY_MS (OnConnectionLost),
        // so that a host migration starting meanwhile can take over.


        if (IsMigrating())
        {
            // The migration handles the lost host.

            mDelayConnLost = false;
        }
        else
        {
            // Time is up (the millisecond counter may have wrapped around since).
            if (curMillis >= mDelayConnLostSignalTime)
            {
                if (curMillis - mDelayConnLostSignalTime < 0x80000000)
                    mDelayConnLost = false;
            } else
            if (mDelayConnLostSignalTime - curMillis > 0x80000000)
            {
                mDelayConnLost = false;
            }

            if (!mDelayConnLost)
            {
                DoConnectionLost();
            }
        }
    }

    // The Xbox 360 session's asynchronous work.

    mXb360Session.Idle(curMillis);

    // System notifications: a changed mute list mutes or unmutes the players in it.
    DWORD notifyID;
    ULONG_PTR notifyParam;


    while (XNotifyGetNext(mXb360NotificationListener, 0, &notifyID, &notifyParam))
    {
        switch (notifyID)
        {
            case XN_SYS_MUTELISTCHANGED:
            {
                BOOL bMuted;
                XUID xuid;

                DWORD localPlayerIndex = ConnectionImpl::Instance()->GetActiveUserIndex();

                // Compare each player's mute state with the local user's mute list.
                void *itr = mActiveList.GetHeadPos();
                while (itr != NULL)
                {
                    GameManagerPlayerImpl *plyr = mActiveList.GetNext(itr);
                    if (plyr->GetUser()->GetXuid(&xuid))
                    {
                        GameManagerSpeakerStatus speak = plyr->GetSpeakingStatus();
                        XUserMuteListQuery(localPlayerIndex, xuid, &bMuted);

                        if (speak == GAMEMANAGER_SPEAKER_STATUS_MUTED)
                        {
                            if (bMuted == FALSE)
                            {
                                // Taken off the mute list.
                                plyr->SetMuteFlag(false);
                            }
                        }
                        else
                        {
                            if (bMuted == TRUE)
                            {
                                // Put on the mute list.
                                plyr->SetMuteFlag(true);
                            }
                        }
                    }
                }
            }
        }

    }

}
// 0x8330DA90
unsigned short GameManagerGameImpl::GetExternalPort() const
{
    // The external port the echo service found, else the listen port.
    return mGameManager->GetExternalPort() != 0 ? mGameManager->GetExternalPort() : mGameManager->GetListenPort();
}
unsigned short GameManagerGameImpl::GetListenPort() const  // 0x8330DB18
{
    int listenPort = 0;  // 6001 for a game, 6002 for a playgroup
    switch (mGameType)
    {
        case THEATER_GAME_TYPE_GAME:
        {
            listenPort = 6001;
            break;
        }
        case THEATER_GAME_TYPE_PLAYGROUP:
        {
            listenPort = 6002;
            break;
        }
        default:
        {
            FESL_VERIFY(false && "invalid game type");
        }
    }

    return listenPort;
}
// 0x8330DC00
GameBrowserGame *GameManagerGameImpl::GetGameBrowserGame() const
{
    return mQueuedGameBrowserGame;
}



/// The name of the game.
// 0x8330DC30
const char *GameManagerGameImpl::GetGameBrowserGameName() const
{
    return mGameName;
}




/// Whether players can be invited into the game now.
// 0x8330DC60
bool GameManagerGameImpl::IsSendInviteAvailable() const
{
    // Invites need joinable games: not disabled, not (unless join in progress is enabled) in progress,
    // sent by the host when only the host may invite, and a join mode other than closed.

    return mInviteStatus != GAMEMANAGER_INVITE_STATUS_DISABLED && (mJoinInProgress || !mInProgress) && (mInviteStatus != GAMEMANAGER_INVITE_STATUS_HOST_ONLY || IsGameHost()) && mCurrentJoinMode != GAMEMANAGER_JOIN_MODE_CLOSED;
}
// 0x8330DD18
bool GameManagerGameImpl::IsJoinViaPresenceAvailable() const
{
    return mJoinViaPresence && (mJoinInProgress || !mInProgress);
}
// 0x8330DD98
void *GameManagerGameImpl::GetXb360SessionHandle() const
{
    // Only the Xbox 360 build has a session.
    return mXb360Session.GetHandle();



}
// 0x8330DDD0
void GameManagerGameImpl::OnHostPropertyChangeReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf)
{
    // The host's HOST_PROPERTY_CHANGE packet, in the order SendHostPropertyChangePacket encodes it.
    buf.DecodeBool(mRanked);
    buf.DecodeBool(mJoinInProgress);
    buf.DecodeBool(mJoinViaPresence);

    char inviteStatus;
    buf.DecodeChar(inviteStatus);
    mInviteStatus = (GameManagerInviteStatus)inviteStatus;

    char joinMode;
    buf.DecodeChar(joinMode);
    mCurrentJoinMode = (GameManagerJoinMode)joinMode;
    unsigned short joinFlags;
    buf.DecodeUint16(joinFlags);
    mCurrentJoinFlags = joinFlags;

    unsigned int oldMaxPlayerCount = GetMaxPlayerCount();
    unsigned int oldMaxVoipPlayerCount = GetMaxVoipPlayerCount();

    DecodePlayerTypeInfo(buf);

    unsigned int newMaxPlayerCount = GetMaxPlayerCount();
    unsigned int newMaxVoipPlayerCount = GetMaxVoipPlayerCount();

    // More player slots: the player lists and the slot list grow with them.
    if (oldMaxPlayerCount != newMaxPlayerCount)
    {
        unsigned int listSize = mPlayerList.GetAllocatedSize();
        if (newMaxPlayerCount > listSize)
        {
            unsigned int growAmount = newMaxPlayerCount - listSize;
            mPlayerList.Grow(growAmount);
            mActiveList.Grow(growAmount);
            mPlayerSlotList.resize(newMaxPlayerCount, NULL);
        }
    }

    if (oldMaxVoipPlayerCount != newMaxVoipPlayerCount)
    {
        mVoipSlotList.resize(GetMaxVoipPlayerCount(), NULL);

        // The VoIP is set up for a number of players: start it again.
        StopVoip(true);
        RestartVoip();
    }

    char GameName[128];
    buf.DecodeString(GameName, sizeof(GameName));
    strcpy(mGameName, GameName);

    UpdateGamePresenceSettings(false);

    // R: ranked, Prog: join in progress, Pres: join via presence, I: invites.
    Debug::Instance()->Logf(256,
        "GM: Received host property update: GM: R=%s, Prog=%s, Pres=%s, I=%s, Participants=[%i of %i], Observers=[%i of %i]\n",
        mRanked ? "T" : "F", mJoinInProgress ? "T" : "F", IsJoinViaPresenceAvailable() ? "T" : "F", IsSendInviteAvailable() ? "T" : "F",
        mPlayerTypeCount[GAME_PLAYER_TYPE_PARTICIPANT], mPlayerTypeCapacity[GAME_PLAYER_TYPE_PARTICIPANT],

        mPlayerTypeCount[GAME_PLAYER_TYPE_OBSERVER], mPlayerTypeCapacity[GAME_PLAYER_TYPE_OBSERVER]);
}
// 0x8330E140
void GameManagerGameImpl::EnableGamePresenceUpdates(bool enable)
{
    mEnableGamePresenceUpdates = enable;

    // Bring the session's presence settings up to date now.
    if (mEnableGamePresenceUpdates)
    {
        UpdateGamePresenceSettings(false);
    }
}
// 0x8330E190
void GameManagerGameImpl::UpdateGamePresenceSettings(bool leavingGame)
{
    // Sets the Xbox 360 session's flags from the game's settings: arbitration for ranked games, and the
    // join via presence, join in progress and invite restrictions (all of them for an observer, who
    // cannot bring anybody in). The session is the one the communicator's presence works with, so
    // nothing is done for a LAN game or without a communicator.
    //
    // leavingGame is not used on the Xbox 360.































    if (UsesCommunicator())
    {
        // XSESSION_CREATE_* flags.
        unsigned int flags = 0;
        flags |= mRanked ? XSESSION_CREATE_USES_ARBITRATION : 0;

        if (mLocalPlayerType == GAME_PLAYER_TYPE_OBSERVER)
        {
            flags |= XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED;
            flags |= XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED;
            flags |= XSESSION_CREATE_INVITES_DISABLED;
        }
        else
        {
            flags |= (!mJoinViaPresence) << 9;          // XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED
            flags |= (!mJoinInProgress) << 10;          // XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED
            flags |= (!IsSendInviteAvailable()) << 8;   // XSESSION_CREATE_INVITES_DISABLED
        }

        // The session size follows the queue length (GetXb360SessionMaxPlayers).
        Functor1<int> cb;
        MakeFunctor(cb, this, &GameManagerGameImpl::SessionModifyCb);
        mXb360Session.ModifySession(cb, GetXb360SessionMaxPlayers(mQueueSize), flags);
    }


}
// 0x8330E328
void GameManagerGameImpl::SessionModifyCb(int err)
{

    FESL_VERIFY(err == ERR_OK);
}






/// Sets the handler of a system packet type to a plain function.
// 0x8330E3B0
void GameManagerGameImpl::SetPacketHandler(int packetType, void (*fp)(int, GameManagerPlayerImpl *, const DecodingBuffer &))
{
    Functor3<int,GameManagerPlayerImpl *,DecodingBuffer const &> functor(fp);
    SetPacketHandler(packetType, functor);
}
// 0x8330E430
void GameManagerGameImpl::SetPacketHandler(int packetType, Functor3<int,GameManagerPlayerImpl *,DecodingBuffer const &> &functor)
{
    FESL_VERIFY(packetType >= 0 && packetType < GAMEMANAGER_PACKET_TYPE_COUNT);
    if (packetType >= 0 && packetType < GAMEMANAGER_PACKET_TYPE_COUNT)
    {
        mPacketCallbacks[packetType] = functor;
    }
}
// 0x8330E548
void GameManagerGameImpl::ClearPacketHandler(int packetType)
{
    FESL_VERIFY(packetType >= 0 && packetType < GAMEMANAGER_PACKET_TYPE_COUNT);
    if (packetType >= 0 && packetType < GAMEMANAGER_PACKET_TYPE_COUNT)
    {
        mPacketCallbacks[packetType].Clear();
    }
}
// 0x8330E608
void GameManagerGameImpl::HandleIncomingPacket(const GameManagerConnectionPacket *pkt)
{
    if (pkt->system)
    {
        FESL_VERIFY(!pkt->unsafe);

        // A system packet is queued for ProcessIncomingSystemPackets (this runs on the receive thread).
        FESL_VERIFY(pkt->dataSize <= GAMEMANAGER_DATA_PACKET_SIZE_MAX);
        if (pkt->dataSize <= GAMEMANAGER_DATA_PACKET_SIZE_MAX)
        {
            // Copied into a new entry of mIncomingSystemQueue.
            Threads::Instance()->Enter();
            IncomingSystemPacket *qpkt = mIncomingSystemQueue.PushTail(NULL);
            memcpy(qpkt->mData, pkt->data, pkt->dataSize);
            qpkt->mSize = pkt->dataSize;
            qpkt->mRef = pkt->ref;
            Threads::Instance()->Leave();
        }
    }
    else
    {
        // A game packet goes to the listeners; without a ref it came from the host.
        int pr = pkt->ref;
        if (pr <= -1 && mHostPlayer != NULL)
            pr = mHostPlayer->GetPlayerRef();

        GetDispatcher()->Dispatch(&GameManagerListener::OnReceive, pr, (const char *)pkt->data, pkt->dataSize, pkt->unsafe);
    }
}
// 0x8330E830
void GameManagerGameImpl::ProcessIncomingSystemPackets()
{
    // Hands the packets HandleIncomingPacket queued to the handlers of their packet types (players no
    // longer in the game: dropped). The queue's first entry each time: a handler may change the queue.
    IncomingSystemPacket *pkt = mIncomingSystemQueue.Get(0);
    while (pkt != NULL)
    {
        DecodingBuffer buf(pkt->mData, pkt->mSize);
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(pkt->mRef);

        if (player != NULL || pkt->mRef == -1)
        {
            char type = 0;
            buf.DecodeChar(type);

            // The handler for the packet type.
            if (mPacketCallbacks[type].IsValid())
            {
                mPacketCallbacks[type](type, player, buf);
            }
            else
            {
                Debug::Instance()->Log("GM: ProcessIncomingSystemPackets: Packet not processed. Something deleted the class handling this object\n");
            }
        }
        else
        {
            Debug::Instance()->Logf(256, "GM: ProcessIncomingSystemPackets: Packet not processed. player = 0x%p, pkt plyr ref =%d\n", player, pkt->mRef);
        }

        // Handled (or dropped): next one.
        mIncomingSystemQueue.Remove(pkt, true);
        pkt = mIncomingSystemQueue.Get(0);
    }
}

/**
  \brief Makes the game a failed join: the destroy request JOIN with the error and denial reason
         (DispatchDestroyListener reports it to the listeners as OnGameJoined).
*/











// 0x8330E9E8
void GameManagerGameImpl::Join(GameManagerImpl *gameManager, Dispatcher<GameManagerListener,8> *dispatcher, int errCode, int denialReason)
{
    mGameManager = gameManager;
    mDispatcher = dispatcher;
    SetDestroyFlag(JOIN, errCode, denialReason);
}

/// Starts joining the game of enterGameTransaction (the theater's enter-game request; EnterGameCb gets the answer).
// 0x8330EA48
void GameManagerGameImpl::Join(GameManagerImpl *gameManager, Transaction *enterGameTransaction, TheaterGameType type, GamePlayerType playerType, Dispatcher<GameManagerListener,8> *dispatcher)
{

    mGameManager = gameManager;
    mGameType = type;
    mDispatcher = dispatcher;
    mLocalPlayerType = playerType;

    if (type == THEATER_GAME_TYPE_GAME)
    {
        // Unsafe (unreliable, unencrypted) deliveries as the title set them up; never in a playgroup.
        mAllowUnsafeDeliveries = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetEnableUnsafeGamePacketDelivery();
    }
    else
    {
        mAllowUnsafeDeliveries = false;
    }

    // Wait for the theater's answer.
    SetGameState(GAMEMANAGER_GAME_STATE_WAITING_FOR_ENTRY_RESPONSE);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(enterGameTransaction, this, &GameManagerGameImpl::EnterGameCb, NULL, DEFAULT_TIMEOUT);
}

/**
  \brief The theater's answer to the enter-game request: the game now waits for the host to allow the
         entry (the enter-game notice), or for its turn in the join queue (the queued game is looked up
         in the game browser); other errors fail the join.
*/





// 0x8330EBB8
void GameManagerGameImpl::EnterGameCb(Transaction *res, void *)
{
    TheaterEnterGameResult egr(res);

    if (!res->IsInError())
    {
        SetGameState(GAMEMANAGER_GAME_STATE_WAITING_FOR_ALLOW);
        mLobbyRef = egr.GetLobbyId();
        mGameRef = egr.GetGameId();
    }
    // The game is full and has a join queue: this console waits in it.
    else if (res->GetErrorCode() == THEATER_ERR_QUEUED)
    {
        SetGameState(GAMEMANAGER_GAME_STATE_QUEUED);
        mLobbyRef = egr.GetLobbyId();
        mGameRef = egr.GetGameId();
        mQueuePosition = egr.GetQueuePosition();
        mQueueSize = egr.GetQueueLength();

        // GetGameBrowserGame returns the game once LookupQueuedGameCb has it.
        Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> cb;
        MakeFunctor(cb, this, &GameManagerGameImpl::LookupQueuedGameCb);

        static_cast<GameBrowserImpl *>(HubSingle::Instance()->GetGameBrowser())->LookupGameInternal(mLobbyRef, mGameRef, cb);
    }
    else
    {
        // The join failed.
        SetDestroyFlag(JOIN, res->GetErrorCode(), egr.GetReason());
    }


}

/**
  \brief The game browser's lookup of the queued game (EnterGameCb): keeps the game and reports the
         queued game to the game manager and the listeners; a failed lookup fails the join.
*/
// 0x8330ED58
void GameManagerGameImpl::LookupQueuedGameCb(GameBrowserGameImpl *game, const LookupByUserKey *, int err)
{
    if (err == ERR_OK)
    {
        mQueuedGameBrowserGame = game;

        // The game manager keeps the queued games; the listeners hear OnGameQueued.



        mGameManager->HandleGameQueued(this);



        GetDispatcher()->Dispatch(&GameManagerListener::OnGameQueued, static_cast<GameManagerQueuedGame *>(this));
    }
    else
    {
        SetDestroyFlag(JOIN, err, 0);
    }

}

/**
  \brief The theater's enter-game notice: the host allowed the entry (or the queue's turn came). Keeps the
         host's user id, encryption key, entry ticket and the local player's ref, then connects to the host
         (the hosting console reports its own entry instead); a notice without a ticket fails the join.
*/

// 0x8330EE28
void GameManagerGameImpl::HandleEnterGameNotice(Transaction *res)
{
    TheaterEnterGameNoticeResult egnr(res);

    mHostUserId = egnr.GetHostUserId();
    Utilities::StringCopy(mEKEY, sizeof(mEKEY), egnr.GetEncryptionKey());

    if (strlen(egnr.GetTicket()) != 0)
    {
        // The local player's ref in the game.
        mLocalPlayerRef = egnr.GetPlayerId();

        // The host's own entry (it creates the game, then enters it): the hosted game tells the
        // theater the host player entered.
        if (IsHosting())
        {
            static_cast<GameManagerHostedGameImpl *>(this)->SendHostPlayerEntered(&egnr);
            return;
        }

        // The ticket the host checks in our hello (SendHelloMessage).


        Utilities::StringCopy(mEntryTicket, sizeof(mEntryTicket), egnr.GetTicket());

        if (IsQueued())
        {
            // Our turn in the queue came: the game manager moves the game from its queued games to the
            // game being joined.


            mGameManager->HandleQueuedGameEnter(this);
        }

        // A LAN game joins the host's system link session first.

        if (IsLAN())
        {
            XNKID kid;
            XNKEY key;
            egnr.GetXb360LANSessionInfo(&kid, &key);
            GetXb360Session()->JoinSystemLinkSession(&kid, &key);
        }

        // Connect to the host; OnConnectionEstablished sends our hello.


        SetGameState(GAMEMANAGER_GAME_STATE_CONNECTING);
        MakeHostConnection(egnr.GetAddress());
    }

    else
    {
        // The entry was refused.
        SetDestroyFlag(JOIN, res->GetErrorCode(), egnr.GetReason());
    }
}
/// Writes the connection id of player ref in this game (lobby, game and player ref in hex) into buf.
// 0x8330F028
void GameManagerGameImpl::MakeConnId(int ref, char *buf, unsigned int bufSize)
{
    sprintf(buf, "%x%x%x", mLobbyRef, mGameRef, ref);
    Debug::Instance()->Logf(256, "\nMakeConnId created connident: 0x%s\n", buf);
}


/// Makes the link to the host at hostAddress (the connection factory's, with this game's callbacks) and
/// starts connecting; OnConnectionEstablished gets the result.
// 0x8330F0B8
void GameManagerGameImpl::MakeHostConnection(Address *hostAddress)
{
    char connId[32];

    MakeConnId(mLocalPlayerRef, connId, sizeof(connId));

    // The link to the host, by the host's user id; unsafe deliveries only when the title allows them.
    mHostLink = mGameManager->GetGameConnectionFactory()->CreateConnection(connId, mHostUserId,
                                                                           mGameManager->GetDemanglerType(),
                                                                           GetListenPort(), mEKEY,
                                                                           GetAllowUnsafeDeliveries());

    Functor1<int> connectCb, disconnectCb;
    Functor warningCb;
    MakeFunctor(connectCb, this, &GameManagerGameImpl::OnConnectionEstablished);
    MakeFunctor(disconnectCb, this, &GameManagerGameImpl::OnConnectionLost);
    MakeFunctor(warningCb, this, &GameManagerGameImpl::OnConnectionWarning);
    Functor1<GameManagerConnectionPacket const *> receiveCb;
    MakeFunctor(receiveCb, this, &GameManagerGameImpl::HandleIncomingPacket);
    mHostLink->Initialize(-1, connectCb, disconnectCb, warningCb, receiveCb);

    // The demangler finds the host's address; a game (not a playgroup) uses the session's presence.
    GameManagerDemangler::DemangleArguments args;
    args.address = hostAddress;

    args.session = GetXb360Session();
    args.usesPresence = mGameType == THEATER_GAME_TYPE_GAME;



    mHostLink->Connect(false, &args);
}

/**
  \brief The host link's connect callback: the first connection made to the host creates the fake
         session (CreateFakeSession), then the hello goes to the host.
*/


// 0x8330F2E8
void GameManagerGameImpl::OnConnectionEstablished(int err)
{
    if (err != ERR_OK)
        // The connection failed; OnConnectionLost follows.

        FESL_VERIFY(err == ERR_OK);
    else
    {
        // Only the first connection says hello.
        FESL_VERIFY(!mFirstConnectionMade);
        if (!mFirstConnectionMade)
        {
            // Hello once the fake session is there.
            mFirstConnectionMade = true;



            CreateFakeSession();
        }
    }




}


/// Before the hello: a host reached through Xbox Live (internet pair, SID, XLSP address) needs a session,
/// so a closed two-participant session is made first (SendHelloMessage follows it).
// 0x8330F400
void GameManagerGameImpl::CreateFakeSession()
{
    // Hosts behind the Xbox Live service (internet pair, service id, XLSP) are reached through a
    // session; a session of two participants, closed to everything else, is enough for that.


    if (mHostLink->GetRemoteAddress()->GetType() == AddressInternetPair || mHostLink->GetRemoteAddress()->GetType() == AddressSID || mHostLink->GetRemoteAddress()->GetType() == AddressXLSP)
    {
        Functor1<int> cb;
        MakeFunctor(cb, this, &GameManagerGameImpl::SendHelloMessage);
        GameManagerCreateGameParams params;

        // The host and us.

        params.SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, 2);

        params.SetInviteStatus(GAMEMANAGER_INVITE_STATUS_DISABLED);
        params.SetJoinInProgressEnabled(false);
        params.SetJoinViaPresenceEnabled(false);

        mXb360Session.CreateSession(cb, &params, true, true);
    }
    else
    {
        SendHelloMessage(ERR_OK);
    }

}



/// Sends the hello to the host: the protocol version and the entry ticket (after the fake session, if one was made).
// 0x8330F570
void GameManagerGameImpl::SendHelloMessage(int err)
{
    FESL_VERIFY(err == ERR_OK && "Xenon: Error creating fake session!");

    // HELLO: protocol version, entry ticket.
    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_HELLO);
    encoder.EncodeSint16(GAMEMANAGER_PROTOCOL_VERSION);
    encoder.EncodeString(mEntryTicket);

    SendToHostInternal(encoder, true, true, true);
    Debug::Instance()->Log("GM: Sent hello to host.\n");
}
/// Whether a received system packet is bad: a decoding error, or (usePlayer) no player it came from.
// 0x8330F6A0
bool GameManagerGameImpl::CheckDecodingError(bool usePlayer, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    if (buf.GetErrorCode() != ERR_OK || (usePlayer && fromPlayer == NULL))
    {
        Debug::Instance()->Logf(128, "Packet encoding error! errorCode: %d\n", buf.GetErrorCode());
        return true;
    }

    return false;
}

/// Decodes the capacity and VoIP setting of each player type (EncodePlayerTypeInfo).
// 0x8330F750
void GameManagerGameImpl::DecodePlayerTypeInfo(const DecodingBuffer &buf)
{
    int i;
    unsigned short playerTypeCapacity;
    for (i = 0; i < 2; ++i)
    {
        buf.DecodeUint16(playerTypeCapacity);
        mPlayerTypeCapacity[i] = playerTypeCapacity;

        bool isVoipEnabled;
        buf.DecodeBool(isVoipEnabled);
        mVoipEnabledForPlayerType[i] = isVoipEnabled;
    }
}

/**
  \brief The host's HOST_HELLO, its answer to our hello: the game's settings (name, network and VoIP type,
         join mode, flags, player types, the session nonce), the roster size and the host player; sets up
         the player lists, the Xbox 360 session and the VoIP. The roster follows (OnHostRosterElemReceived).
*/



// 0x8330F818
void GameManagerGameImpl::OnHostHelloReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("GM: Received host hello.\n");

    // In the order the hosted game's OnHelloReceived encodes it.
    short version;
    buf.DecodeSint16(version);
    FESL_VERIFY(version == GAMEMANAGER_PROTOCOL_VERSION);

    // The game's name.
    buf.DecodeString(mGameName, sizeof(mGameName));

    // The length of the host's join queue (the session has room for one more player when there is one).
    short queueLength;
    buf.DecodeSint16(queueLength);

    char peerToPeer;
    buf.DecodeChar(peerToPeer);
    mNetworkType = (GameManagerNetworkType)peerToPeer;

    // The game's VoIP.
    char voipType;
    buf.DecodeChar(voipType);
    mVoipType = (GameManagerVoipType)voipType;

    // Who may join, and the flags of the restricted join modes.
    char joinMode;
    buf.DecodeChar(joinMode);
    mCurrentJoinMode = (GameManagerJoinMode)joinMode;
    unsigned short joinFlags;
    buf.DecodeUint16(joinFlags);
    mCurrentJoinFlags = joinFlags;

    buf.DecodeBool(mInProgress);
    buf.DecodeBool(mRanked);
    buf.DecodeBool(mJoinInProgress);
    buf.DecodeBool(mJoinViaPresence);

    char inviteStatus;
    buf.DecodeChar(inviteStatus);
    mInviteStatus = (GameManagerInviteStatus)inviteStatus;

    buf.DecodeBool(mHostMigrationEnabled);

    DecodePlayerTypeInfo(buf);
    unsigned int maxPlayerCount = GetMaxPlayerCount();

    unsigned __int64 nonce;
    buf.DecodeUint64(nonce);

    // The host's session nonce identifies the arbitrated session.
    mXb360Session.SetNonce(nonce);

    // The session gets the game's size (and the presence flags with UpdateGamePresenceSettings at the
    // end).

    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerGameImpl::SessionModifyCb);
    unsigned int sessionMaxPlayers = GetXb360SessionMaxPlayers(queueLength);
    mXb360Session.ModifySession(cb, sessionMaxPlayers, 0);

    // The roster: the host player (below) and one HOST_ROSTER_ELEM packet per other player.

    mRosterElemCount = 0;

    unsigned short rosterSize;
    buf.DecodeUint16(rosterSize);
    mRosterElemSize = rosterSize;

    if (GetMaxVoipPlayerCount() != 0)
    {
        mVoipSlotList.resize(GetMaxVoipPlayerCount(), NULL);
    }

    // The player lists (the active list holds references to the players of mPlayerList).
    if (maxPlayerCount > 0)
    {
        // Sized for the game, growing in steps of one (OnHostPropertyChangeReceived grows them when the
        // host raises the capacities).
        mPlayerList.Alloc(maxPlayerCount, 0, false, false);
        mActiveList.Alloc(maxPlayerCount, 0, true, false);
        mPlayerSlotList.resize(maxPlayerCount, NULL);

        bool hasHostPlayer;
        buf.DecodeBool(hasHostPlayer);
        if (hasHostPlayer)
        {
            mHostPlayer = AddPlayerFromBuffer(buf);
            mHostPlayer->AddPlayerToRecentPlayers();
            ++mRosterElemCount;
        }
    }

    // VoIP for the local player's type, when the game has VoIP.
    mGameVoipEnabled = mVoipEnabledForPlayerType[mLocalPlayerType] && mVoipType != GAMEMANAGER_VOIP_TYPE_DISABLED;

    if (GetVoipType() != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        mGameManager->StartupVoip(GetMaxVoipPlayerCount(), GetVoipType(), mLocalPlayerRef, this);
    }

    // The host player takes over the host link as its peer link.
    if (mHostPlayer != NULL)
    {
        mHostPlayer->FixupHostPeerLink();
    }

    UpdateGamePresenceSettings(false);
}

/**
  \brief A HOST_ROSTER_ELEM: one more player of the game (ourselves among them). Once the roster is
         complete the peer links of a peer to peer game are made and the host gets our ROSTER_ACK.
*/

// 0x8330FC70
void GameManagerGameImpl::OnHostRosterElemReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Logf(256, "GM: Received roster element.\n");

    // The player of the packet; our own entry is the local player.
    GameManagerPlayerImpl *player = AddPlayerFromBuffer(buf);

    __int64 localId = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId();
    if (player->GetUserId() == localId)
    {
        mLocalPlayer = player;
    }
    else
    {
        // Somebody we played with.
        player->AddPlayerToRecentPlayers();
    }

    // The host player came with the hello.
    ++mRosterElemCount;
    Debug::Instance()->Logf(256, "GM: Processed roster notice for player id %i (%d of %d).\n",

                            player->GetPlayerRef(), mRosterElemCount, mRosterElemSize);

    // The whole roster is here.
    if (mRosterElemCount == mRosterElemSize)
    {
        // In a peer to peer game connect to every other player (not the host: the host link).
        if (IsPeerToPeer())
        {
            int localRef = mLocalPlayer->GetPlayerRef();
            void *pos = mPlayerList.GetHeadPos();
            while (pos != NULL)
            {
                GameManagerPlayerImpl *peer = mPlayerList.GetNext(pos);
                if (!peer->IsLocalPlayer() && !peer->IsHost())
                {
                    // Of two players the one with the higher ref connects.
                    peer->EstablishPeerLink(peer->GetPlayerRef() >= localRef);
                }
            }
        }

        // Tell the host; its JOIN_COMPLETE follows when everybody is connected.
        SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_ROSTER_ACK);
        SendToHostInternal(encoder, true, true, true);
        Debug::Instance()->Log("GM: Sent roster ack to host.\n");
    }
}

/**
  \brief The host's JOIN_COMPLETE for the local player: we are in the game; the links to the joined
         players carry data now, and (outside a host migration) the listeners hear OnGameJoined.
*/

// 0x8330FFA8
void GameManagerGameImpl::OnJoinCompleteReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    int rosterRef;

    buf.DecodeSint32(rosterRef);

    Debug::Instance()->Logf(256, "GM: Received join complete for player %i.\n", rosterRef);

    FESL_VERIFY(rosterRef == mLocalPlayerRef);
    if (rosterRef == mLocalPlayerRef)
    {
        // The local player is active now.
        UpdateGamePresenceSettings(false);

        MakePlayerActive(mLocalPlayer);

        // Data may go over the peer links of the joined players.
        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *plyr = mPlayerList.GetNext(pos);
            if (plyr->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
            {
                if (plyr->GetPeerLink() != NULL)
                    plyr->GetPeerLink()->SetReadyForData(true);
            }
        }

        if (!IsMigrating())
        {
            // A rejoin during host migration is reported by the migration.


            TelemetryHelperLogEvent('GMGR', 'ACTJ', NULL);
            SetGameState(GAMEMANAGER_GAME_STATE_ACTIVE);

            GetDispatcher()->Dispatch(&GameManagerListener::OnGameJoined, static_cast<GameManagerGame *>(this), mGameManager->TranslateErrorCode(ERR_OK), 0, &buf);
        }
    }
}






/// The host's START_GAME_REQUEST: the session's arbitration registration first (SessionRegisterCb answers).
// 0x833101C8
void GameManagerGameImpl::OnStartGameRequestReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("GM: Game Start Request Received\n");

    // Ranked games are arbitrated: register for it before the start.

    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerGameImpl::SessionRegisterCb);
    mXb360Session.ArbitrationRegister(cb);



}
// 0x83310288
void GameManagerGameImpl::SessionRegisterCb(int err)
{
    FESL_VERIFY(err == ERR_OK);
    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_START_GAME_READY);
    SendToHostInternal(encoder, true, true, true);
}
// 0x83310368
void GameManagerGameImpl::OnStartGameReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("GM: Game Start Received\n");

    // The host's START_GAME: every player is registered (START_GAME_READY); the session starts, and
    // SessionStartCb reports the start to the listeners.









    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerGameImpl::SessionStartCb);
    mXb360Session.StartSession(cb);

}
// 0x83310428
void GameManagerGameImpl::SessionStartCb(int err)
{
    FESL_VERIFY(err == ERR_OK);

    mInProgress = true;
    UpdateGamePresenceSettings(false);

    if (!IsMigrating())
    {
        // A host migration restarts the session without a new game start.
        GetDispatcher()->Dispatch(&GameManagerListener::OnGameStart, mGameManager->TranslateErrorCode(ERR_OK));
    }
}
// 0x83310528
void GameManagerGameImpl::OnEndGameReceived(int type, GameManagerPlayerImpl *hostPlayer, const DecodingBuffer &buf)
{
    // The host's END_GAME: the session ends, and SessionEndCb reports it to the listeners.





    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerGameImpl::SessionEndCb);
    mXb360Session.EndSession(cb);

}
// 0x833105C0
void GameManagerGameImpl::SessionEndCb(int err)
{
    FESL_VERIFY(err == ERR_OK);

    mInProgress = false;
    UpdateGamePresenceSettings(false);
    GetDispatcher()->Dispatch(&GameManagerListener::OnGameEnd);
}

/**
  \brief Size of the game's Xbox 360 session: the participants' capacity, plus one for the player coming
         out of the join queue when there is a queue.
*/

// 0x83310680
unsigned int GameManagerGameImpl::GetXb360SessionMaxPlayers(unsigned int queueLength) const
{
    // Observers have no place in the session.

    unsigned int count = GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT);
    if (queueLength > 0)
    {
        ++count;
    }

    return count;
}

/**
  \brief Adds (or updates) the player a roster or player-join packet describes: the player of its ref, a
         new one when there is none, initialized from the packet and put in its game and VoIP slots.
*/

// 0x833106F8
GameManagerPlayerImpl *GameManagerGameImpl::AddPlayerFromBuffer(const DecodingBuffer &buf)
{
    int pr;
    buf.DecodeSint32(pr);

    // A player already known by its ref is reused.
    GameManagerPlayerImpl *result = GetPlayerByRefInternal(pr);
    if (result == NULL)
    {
        result = mPlayerList.PushTail(NULL);
    }

    // The rest of the packet is the player's.
    result->Init(this, pr, buf);

    // Its slots.
    mPlayerSlotList[result->GetSlotId()] = result;
    if (result->GetVoipSlotId() > -1)
    {
        mVoipSlotList[result->GetVoipSlotId()] = result;
    }

    // A player that already joined is active at once.
    if (result->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
        MakePlayerActive(result);

    return result;
}
/// Makes a joined player active: its link carries data, it is in the active list and counted by type.
// 0x83310828
void GameManagerGameImpl::MakePlayerActive(GameManagerPlayerImpl *player)
{
    player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_JOINED);
    if (GetLocalPlayer() != NULL && player == GetLocalPlayer() && !GetLocalPlayer()->IsHost())
        GetHostConnection()->SetReadyForData(true);
    else if (player->GetPeerLink() != NULL)
        player->GetPeerLink()->SetReadyForData(true);
    mActiveList.PushTail(player);

    // The player types' counts (participants, observers).
    IncrementPlayerTypeCount(player->GetPlayerType());

    // In a client/server VoIP game every other player's voice comes through the host; the host
    // itself connects in its own MakePlayerActive.

    if (!player->IsLocalPlayer() && GetVoipType() == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER && !IsHosting())
    {
        player->MakeVoipConnection(player->GetPlayerRef());
    }
}
// 0x83310A28
void GameManagerGameImpl::CleanupPlayerVoip(GameManagerPlayerImpl *player)
{
    // A leaving player's VoIP slot: its connection goes (when we have VoIP ourselves), the slots after
    // it move down by one, and every player keeps the index of its slot.

    if (player->GetVoipSlotId() != -1)
    {
        if (mLocalPlayer != NULL && mLocalPlayer->GetVoipSlotId() != -1)
        {
            // A mesh fixes the send masks of the other players.
            mGameManager->CleanupVoipConnection(player->GetVoipSlotId(), GetVoipType() == GAMEMANAGER_VOIP_TYPE_MESH);
        }

        // Out of the slot list, which keeps its size.
        mVoipSlotList.erase(&mVoipSlotList[player->GetVoipSlotId()]);
        mVoipSlotList.resize(GetMaxVoipPlayerCount(), NULL);
        player->SetVoipSlotId(-1);

        // The slots of the others moved.
        for (unsigned int counter = 0; counter < mVoipSlotList.size(); ++counter)
        {
            if (mVoipSlotList[counter] != NULL)
            {
                mVoipSlotList[counter]->SetVoipSlotId(counter);
            }
        }
    }
}
// 0x83310BA8
unsigned int GameManagerGameImpl::GetMaxPlayerCount() const
{
    unsigned int capacity = 0;
    for (int i = 0; i < 2; ++i)
    {
        capacity += mPlayerTypeCapacity[i];
    }
    return capacity;
}
// 0x83310C38
unsigned int GameManagerGameImpl::GetPlayerTypeCount(GamePlayerType playerType) const
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        return mPlayerTypeCount[playerType];
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");
    return 0;
}
// 0x83310CE8
unsigned int GameManagerGameImpl::GetPlayerTypeCapacity(GamePlayerType playerType) const
{
    if (playerType < GAME_PLAYER_TYPE_COUNT)
        return mPlayerTypeCapacity[playerType];
    else
        FESL_ASSERT(false && "GAME_PLAYER_TYPE_COUNT can only be used for iterating over the playerType (it's not a valid type itself)!");
    return 0;
}
/// The player of the game (joining or active) with the given ref, or NULL.
// 0x83310D98
GameManagerPlayerImpl *GameManagerGameImpl::GetPlayerByRefInternal(int ref) const
{
    GameManagerPlayerImpl *result = NULL;

    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *test = mPlayerList.GetNext(pos);
        if (test->GetPlayerRef() == ref)
        {
            result = test;
            break;
        }
    }

    return result;
}
// 0x83310E68
GameManagerPlayer *GameManagerGameImpl::GetPlayerByRef(int ref) const
{
    GameManagerPlayer *result = NULL;

    void *pos = mActiveList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *test = mActiveList.GetNext(pos);
        if (test->GetPlayerRef() == ref)
        {
            result = test;
            break;
        }
    }

    return result;
}
// 0x83310F38
GameManagerPlayerImpl *GameManagerGameImpl::GetPlayerBySlotIdInternal(int slotId) const
{
    if (slotId >= 0 && slotId < (int)GetMaxPlayerCount())
    {
        return mPlayerSlotList[slotId];
    }
    else
    {
        FESL_ASSERT(false && "Slot index out of bounds.");
        return NULL;
    }
}
/// The player of the game (joining or active) with the given user id, or NULL.
// 0x83311010
GameManagerPlayerImpl *GameManagerGameImpl::GetPlayerByUserInternal(__int64 id) const
{
    GameManagerPlayerImpl *result = NULL;

    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *test = mPlayerList.GetNext(pos);
        if (test->GetUserId() == id)
        {
            result = test;
            break;
        }
    }

    return result;
}

// 0x833110E0
GameManagerPlayer *GameManagerGameImpl::GetPlayerByUser(__int64 id) const
{
    GameManagerPlayer *result = NULL;
    void *pos = mActiveList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *test = mActiveList.GetNext(pos);
        if (test->GetUserId() == id)
        {
            result = test;
            break;
        }
    }

    return result;
}
// 0x833111B0
GameManagerPlayerImpl *GameManagerGameImpl::GetPlayerByNameInternal(const char *username) const
{
    GameManagerPlayerImpl *result = NULL;

    if (username != NULL)
    {
        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
            if (strcmp(player->GetName(), username) == 0)
            {
                result = player;
                break;
            }
        }
    }

    return result;
}
// 0x833112A0
GameManagerPlayer *GameManagerGameImpl::GetPlayerByName(const char *username) const
{
    GameManagerPlayer *result = NULL;

    if (username != NULL)
    {
        void *pos = mActiveList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mActiveList.GetNext(pos);
            if (strcmp(player->GetName(), username) == 0)
            {
                result = player;
                break;
            }
        }
    }

    return result;
}

// 0x83311390
GameManagerPlayerImpl *GameManagerGameImpl::GetPlayerByXuidInternal(unsigned __int64 &xuid) const
{
    GameManagerPlayerImpl *result = NULL;

    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *test = mPlayerList.GetNext(pos);
        unsigned __int64 testXuid;
        test->GetUser()->GetXuid(&testXuid);
        if (testXuid == xuid)
        {
            result = test;
            break;
        }
    }

    return result;
}
// 0x83311488
void GameManagerGameImpl::OnPlayerJoinReceived(int type, GameManagerPlayerImpl *, const DecodingBuffer &buf)
{
    // The host's PLAYER_JOIN: another player joins. The local player's ref decides who connects to whom.
    int localRef = mLocalPlayer->GetPlayerRef();

    int rosterRef;

    buf.DecodeSint32(rosterRef);

    Debug::Instance()->Logf(256, "GM: Received join for player %i.\n", rosterRef);

    if (CheckDecodingError(false, NULL, buf)) return;

    if (rosterRef != localRef)
    {
        // The rest of the packet is the player's.
        GameManagerPlayerImpl *joinPlayer = AddPlayerFromBuffer(buf);
        joinPlayer->AddPlayerToRecentPlayers();

        if (IsPeerToPeer())
        {
            // Of two players the one with the higher ref connects (as in OnHostRosterElemReceived);
            // PLAYER_JOIN_MESH_ESTABLISHED makes the player active.
            joinPlayer->EstablishPeerLink(rosterRef >= localRef);
        }
        else
        {
            // A client/server game has no peer links: the player is active at once (AddPlayerFromBuffer).
            if (IsActive())
            {
                // The listeners hear about players only once we are in the game ourselves.

                GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerJoin, static_cast<GameManagerPlayer *>(joinPlayer));
            }
        }
    }
}
// 0x83311630
void GameManagerGameImpl::OnPlayerJoinQueryReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    // The answer goes back to the host as PLAYER_JOIN_QUERY_RESULT.
    __int64 id = 0;
    buf.DecodeSint64(id);

    bool allow = CheckUserIdAllowed(id);

    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY_RESULT);
    encoder.EncodeSint64(id);
    encoder.EncodeBool(allow);
    SendToHostInternal(encoder, true, true, true);
}
// 0x83311700
void GameManagerGameImpl::OnPlayerJoinFullMeshReceived(int type, GameManagerPlayerImpl *, const DecodingBuffer &buf)
{
    int pr;
    buf.DecodeSint32(pr);

    Debug::Instance()->Logf(256, "GM: Received full mesh for player %i.\n", pr);

    if (CheckDecodingError(false, NULL, buf)) return;
    // Every player is connected to the joining player: it is active now.
    GameManagerPlayerImpl *joinPlayer = GetPlayerByRefInternal(pr);
    if (joinPlayer != NULL)
    {
        if (joinPlayer != mLocalPlayer)
        {
            MakePlayerActive(joinPlayer);

            // Joining players are reported once we are in the game ourselves.
            if (IsActive())
            {

                GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerJoin, static_cast<GameManagerPlayer *>(joinPlayer));
            }
        }
    }
}
// 0x83311838
bool GameManagerGameImpl::CheckUserIdAllowed(__int64 id)
{
    // Whether the user may join by the join flags: the host checks the FRIENDS, RECENT_PLAYERS, CLUB flags
    bool result = false;
    // and the EXTENDED_* ones, every other player only the EXTENDED_* ones.
    // A friend.

    if ((mCurrentJoinFlags & (IsHosting() ? GAMEMANAGER_JOIN_FLAG_FRIENDS | GAMEMANAGER_JOIN_FLAG_EXTENDED_FRIENDS : GAMEMANAGER_JOIN_FLAG_EXTENDED_FRIENDS)) != 0 && UsesCommunicator())
    {
        CommunicatorImpl *comm = (CommunicatorImpl *)HubSingle::Instance()->GetCommunicator();
        result = comm->GetFriendListInternal()->GetByUserId(id) != NULL;
    }

    // A recent player.


    if (!result && (mCurrentJoinFlags & (IsHosting() ? GAMEMANAGER_JOIN_FLAG_RECENT_PLAYERS | GAMEMANAGER_JOIN_FLAG_EXTENDED_RECENT_PLAYERS : GAMEMANAGER_JOIN_FLAG_EXTENDED_RECENT_PLAYERS)) != 0 && UsesCommunicator())
    {
        // Nothing: the recent players list is not consulted.







    }
    // A member of one of our clubs.
    if (!result && (mCurrentJoinFlags & (IsHosting() ? GAMEMANAGER_JOIN_FLAG_CLUB | GAMEMANAGER_JOIN_FLAG_EXTENDED_CLUB : GAMEMANAGER_JOIN_FLAG_EXTENDED_CLUB)) != 0)
    {
        ClubManager *cm = HubSingle::Instance()->GetClubManager();
        if (cm != NULL)
        {
            for (int counter = 0; !result && counter < cm->GetMyClubCount(); ++counter)
            {
                MyClub *club = cm->GetMyClubByIndex(counter);
                result = club->GetMemberByUser(id) != NULL;
            }
        }
    }

    return result;
}

/**
  \brief Leaves the game: a queued game leaves its queue, the host hands the game over (host migration), a
         player says goodbye to the host; DispatchDestroyListener reports OnLeaveGameComplete.
*/

// 0x83311AB8
void GameManagerGameImpl::LeaveGame()
{
    if (!IsQueued())
    {
        if (mLocalPlayer == mHostPlayer)
        {
            HostTransferLeaveGame(NULL);
        }
        else
        {
            // GOODBYE: the host removes us from the game and tells the others.


            SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_GOODBYE);
            SendToHostInternal(encoder, true, true, true);

            // Gone at once; there is no answer to wait for.
            SetDestroyFlag(LEAVE, 0, 0);
        }
    }
    else
    {
        // Out of the queue: the theater hears it when the game is destroyed.
        SetDestroyFlag(LEAVE, 0, 0);
    }
}

// 0x83311BA8
void GameManagerGameImpl::HostTransferLeaveGame(GameManagerPlayer *newHostPlayer)
{
    // The host leaves by handing the game to newHostPlayer (the theater transfers the host role).
    if (mLocalPlayer != mHostPlayer)
    {
        FESL_ASSERT(false && "Host migration operation only valid on a hosted game!");
        return;
    }

    if (!IsHostMigrationEnabled())
    {
        FESL_ASSERT(false && "Host migration is disabled for this game!");
        return;
    }
    // The new host; -1 lets the theater choose.
    int pr = -1;

    if (newHostPlayer != NULL)
    {
        pr = newHostPlayer->GetPlayerRef();

        if (pr == mLocalPlayer->GetPlayerRef())
        {
            FESL_VERIFY(false && "Host migration to local player not permitted - default to random.");
            pr = -1;
        }

        if (newHostPlayer->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER)
        {
            FESL_VERIFY(false && "Host migration to an observer not permitted - default to random.");
            pr = -1;
        }
    }

    SetGameState(GAMEMANAGER_GAME_STATE_MIGRATING_INIT);

    char buf[256];
    Transaction txn(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->TransferHost(&txn, GetLobbyRef(), GetGameRef(), pr, false);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&txn);

    // The local player is gone from the game (the others hear it from the new host).

    static_cast<GameManagerHostedGameImpl *>(this)->RemovePlayerFromGame(mHostPlayer, GAMEMANAGER_REMOVE_DISCONNECTED, true);

    // Left.
    SetDestroyFlag(LEAVE, 0, 0);
}

// 0x83311F50
void GameManagerGameImpl::OnPlayerLeftReceived(int type, GameManagerPlayerImpl *, const DecodingBuffer &buf)
{
    // The host's PLAYER_LEFT: the player of the ref left, for the reason (GameManagerRemoveReason).
    int pr;
    char reason;
    buf.DecodeSint32(pr);
    buf.DecodeChar(reason);

    Debug::Instance()->Logf(256, "GM: Received leave announcement for player %i.\n", pr);

    if (CheckDecodingError(false, NULL, buf)) return;

    if (pr != mLocalPlayerRef)
    {
        GameManagerPlayerImpl *leavePlayer = GetPlayerByRefInternal(pr);

        if (leavePlayer != NULL)
        {
            bool isHost = leavePlayer == mHostPlayer;

            // The host left: the game goes into host migration (below).
            if (isHost)
            {
                mLastHostPlayerRef = mHostPlayer->GetPlayerRef();
                mHostPlayer = NULL;
            }

            // Out of the Xbox 360 session (no answer is waited for), the player lists and the slots.

            unsigned __int64 xuid;
            leavePlayer->GetUser()->GetXuid(&xuid);
            Functor1<int> cb;
            mXb360Session.RemovePlayer(cb, &xuid);

            // The player object itself is destroyed below.
            mActiveList.Remove(leavePlayer, true);
            mPlayerList.Remove(leavePlayer, false);
            mPlayerSlotList[leavePlayer->GetSlotId()] = NULL;

            if (leavePlayer->GetVoipSlotId() > -1)
            {
                CleanupPlayerVoip(leavePlayer);
            }

            // Only joined players were counted (MakePlayerActive).
            if (leavePlayer->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
            {
                DecrementPlayerTypeCount(leavePlayer->GetPlayerType());
            }

            // The listeners only heard of joined players.

            if (IsActive() && leavePlayer->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
            {

                GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerLeave, static_cast<GameManagerPlayer *>(leavePlayer), (int)reason);
            }

            leavePlayer->~GameManagerPlayerImpl();

            // The host is gone: wait for the theater to pick the new host.
            if (isHost)
            {

                SwitchToHostMigrationMode();
            }
        }

        UpdateGamePresenceSettings(false);
    }
    else  // We were removed: disconnected from an active game, else the join failed.
    {
        if (IsActive() || IsMigrating())
        {
            SetDestroyFlag(DISCONNECT, 0, reason);
        }
        else
        {
            SetDestroyFlag(JOIN, GAMEMANAGER_ERR_FAILED_TO_CONNECT_TO_HOST, 0);
        }
    }
}
// 0x833122A0
void GameManagerGameImpl::OnConnectionWarning()
{
    Debug::Instance()->Logf(128, "GM: Warning: No activty detected from host (%d).\n");

    if (IsHostMigrationEnabled())
    {
        // Tell the theater the host may be lost; it starts a host migration if the others lost it too.
        int hostId = -1;
        if (mHostPlayer != NULL)
        {
            hostId = mHostPlayer->GetPlayerRef();
        }

        char buf[256];
        Transaction txn(buf, sizeof(buf));
        ServiceHubImpl::Instance()->GetTheaterService()->SignalHostLost(&txn, GetLobbyRef(), GetGameRef(), hostId);
        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&txn);
    }
}
// 0x83312480
void GameManagerGameImpl::OnConnectionLost(int err)
{
    if (GetDestroyFlag() != NONE)
        return;

    if (IsHostMigrationEnabled())
    {
        mDelayConnLostSignalTime = Threads::Instance()->GetCurMillis() + CONN_LOST_SIGNAL_DELAY_MS;
        mDelayConnLost = true;
    }
    else
    {
        DoConnectionLost();
    }
}
// 0x83312530
void GameManagerGameImpl::DoConnectionLost()
{
    if (!IsMigrating())
    {
        FakeLocalDisconnectPacket();
    }
}


// 0x83312580
void GameManagerGameImpl::FakeLocalDisconnectPacket()
{
    // PLAYER_LEFT of the local player, reason GAMEMANAGER_REMOVE_DISCONNECTED.

    PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_LEFT, mLocalPlayerRef);
    encoder.EncodeChar(GAMEMANAGER_REMOVE_DISCONNECTED);

    GameManagerConnectionPacket pkt;
    pkt.system = true;
    pkt.data = encoder.GetData();
    pkt.dataSize = encoder.GetDataLen();
    pkt.unsafe = false;
    pkt.ref = -1;
    HandleIncomingPacket(&pkt);

}

/**
  \brief Requests the game's destruction (DispatchDestroyListener, called by the game manager's idle, reports
         it to the listeners and deletes the game).
  \param flag    What happens: destroyed, left, disconnected, join failed, create failed, join cancelled.
  \param err     The error reported.
  \param reason  The denial or removal reason reported.
*/
// 0x83312630
void GameManagerGameImpl::SetDestroyFlag(GameManagerGameImpl::DestroyFlag flag, int err, int reason)
{
    mDestroyFlag = flag;
    mDestroyError = err;
    mDestroyReason = reason;
}
// 0x83312680
void GameManagerGameImpl::DispatchDestroyListener()
{
    // Reports the pending destroy request (SetDestroyFlag) to the listeners.
    switch (GetDestroyFlag())
    {
        case DESTROY:
            if (IsQueued())
            {
                // The game of our queue is gone.
                GetDispatcher()->Dispatch(&GameManagerListener::OnQueuedGameDestroyed, static_cast<GameManagerQueuedGame *>(this));
            }
            else if (IsJoining())
            {
                // The game went away before we got in.

                GetDispatcher()->Dispatch(&GameManagerListener::OnGameJoined, (GameManagerGame *)NULL, GAMEMANAGER_ERR_GAME_NOT_FOUND, 0, (const DecodingBuffer *)NULL);
            }
            else
            {
                GetDispatcher()->Dispatch(&GameManagerListener::OnGameDestroyed);
            }
            break;
        case LEAVE:
            if (!IsQueued())
            {
                // Left the game.


                TelemetryHelperLogEvent('GMGR', 'ACTL', NULL);
                GetDispatcher()->Dispatch(&GameManagerListener::OnLeaveGameComplete);
            }
            else
            {
                // Left the queue.
                GetDispatcher()->Dispatch(&GameManagerListener::OnLeaveQueuedGameComplete, static_cast<GameManagerQueuedGame *>(this));
            }
            break;
        case DISCONNECT:
            GetDispatcher()->Dispatch(&GameManagerListener::OnGameDisconnected, GetDestroyReason());
            break;
        case JOIN:
            // The join failed (theater error or denial).
            GetDispatcher()->Dispatch(&GameManagerListener::OnGameJoined, (GameManagerGame *)NULL, mGameManager->TranslateErrorCode(GetDestroyError()), GetDestroyReason(), (const DecodingBuffer *)NULL);
            break;
        case CANCEL:
            // The local user cancelled the join (CancelJoinGame).
            GetDispatcher()->Dispatch(&GameManagerListener::OnGameJoined, (GameManagerGame *)NULL, mGameManager->TranslateErrorCode(GetDestroyError()), 0, (const DecodingBuffer *)NULL);
            break;
        case CREATE:
            // Hosting failed.
            GetDispatcher()->Dispatch(&GameManagerListener::OnGameCreated, (GameManagerHostedGame *)NULL, mGameManager->TranslateErrorCode(GetDestroyError()));
            break;
        default:
            break;
    }

}
// 0x83312950
void GameManagerGameImpl::SetGameState(GameManagerGameState state)
{
    mGameState = state;
}
// 0x83312980
void GameManagerGameImpl::HandleGameRemovedNotice(Transaction *res)
{
    SetDestroyFlag(DESTROY, 0, 0);
}
// 0x833129B8
void GameManagerGameImpl::CancelJoinGame()
{
    FESL_VERIFY(IsJoining());
    if (IsJoining())
    {
        SetDestroyFlag(CANCEL, GAMEMANAGER_ERR_USER_CANCELLED_ENTRY, 0);
    }
}

/**
  \brief The theater's host transfer start notice: the host is being replaced. A game still being joined
         fails (denied: wait); otherwise the game drops its host and waits for the new one, and the listeners
         hear OnHostMigrationStart.
*/
// 0x83312A68
void GameManagerGameImpl::HandleHostTransferStartNotice(Transaction *txn)
{
    if (IsJoining())
    {
        SetDestroyFlag(JOIN, GAMEMANAGER_ERR_JOIN_DENIED, GAMEMANAGER_ENTRY_FAILURE_WAIT);
        return;
    }

    SwitchToHostMigrationMode();

    // Every player may become the host: the hosted game's side of the notice.
    static_cast<GameManagerHostedGameImpl *>(this)->HandleHostTransferStartNoticeHost(txn);
    GetDispatcher()->Dispatch(&GameManagerListener::OnHostMigrationStart, ERR_OK);
}
// 0x83312B20
void GameManagerGameImpl::SwitchToHostMigrationMode()
{
    // Drops the host and every peer link; the players wait for the new host's roster (PREROSTER).

    if (GetGameState() == GAMEMANAGER_GAME_STATE_MIGRATING)
        return;

    // Once only.
    SetGameState(GAMEMANAGER_GAME_STATE_MIGRATING);

    // The players stay, without links.
    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
        player->ShutdownPeerLink();
        player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_PREROSTER);
    }

    // The old host: its ref is kept for the new host's roster.
    if (mHostPlayer != NULL)
        mLastHostPlayerRef = mHostPlayer->GetPlayerRef();
    mHostLink = NULL;
    mHostPlayer = NULL;
    mFirstConnectionMade = false;
    mRosterElemCount = 0;
    mRosterElemSize = 0;

    // Nobody is active until the new host's roster.
    mActiveList.RemoveAll();

    for (int i = 0; i < 2; ++i)
    {
        mPlayerTypeCount[i] = 0;
    }

    // Packets from the old host are of no use any more.

    Threads::Instance()->Enter();
    mIncomingSystemQueue.RemoveAll();
    Threads::Instance()->Leave();

    // Neither are the messages that waited for it.
    mMessageBackupList.clear();
    mMessageBackupPool.clear();

    // The VoIP and the session restart with the new host.
    mGameManager->ShutdownVoip();

    // The session is the old host's.
    if (mXb360Session.IsSessionActive())
    {
        mXb360Session.DestroySessionImmediate();
    }

    // The game goes on once the migration is complete.
    GetDispatcher()->Dispatch(&GameManagerListener::OnGameInterrupted);
}

// 0x83312D50
void GameManagerGameImpl::HandleHostTransferFinishNotice(Transaction *txn)
{
    if (IsJoining())
    {
        SetDestroyFlag(JOIN, GAMEMANAGER_ERR_JOIN_DENIED, GAMEMANAGER_ENTRY_FAILURE_WAIT);
        return;
    }
    // The game may have a new ref.
    TheaterHostTransferFinishNoticeResult htfn(txn);
    if (htfn.GetNewGameRef() != 0)
        mGameRef = htfn.GetNewGameRef();

    if (IsHosting())
    {
        static_cast<GameManagerHostedGameImpl *>(this)->HandleHostTransferFinishNoticeHost(txn);
    }
    else
    {
        // Connect to the new host; there is no entry ticket this time.
        mHostUserId = htfn.GetHostUserId();
        mEntryTicket[0] = '\0';

        // A LAN game joins the new host's system link session.

        if (IsLAN())
        {
            XNKID kid;
            XNKEY key;
            htfn.GetXb360LANSessionInfo(&kid, &key);
            GetXb360Session()->JoinSystemLinkSession(&kid, &key);
        }

        // OnConnectionEstablished sends our hello as for a join.

        MakeHostConnection(htfn.GetAddress());
    }
}
/// The new host's HOST_MIGRATION_FINISH: the game is active again.
// 0x83312EE8
void GameManagerGameImpl::OnHostMigrationCompleteReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("GM: Received host migration finish packet.\n");

    // Players rejoined through the new host's roster.
    SetGameState(GAMEMANAGER_GAME_STATE_ACTIVE);

    // The listeners heard OnGameInterrupted and OnHostMigrationStart.
    GetDispatcher()->Dispatch(&GameManagerListener::OnHostMigrationFinish);
}

/**
  \brief A player's playgroup changed: sets it on the player and tells the others (the host broadcasts it,
         a player relays it through the host).
*/

// 0x83312F78
void GameManagerGameImpl::BroadcastPlayGroupChangeToPlayers(int pref, __int64 playerPlayGroupRef)
{
    // The player of the game.
    GameManagerPlayerImpl *playGroupPlayer = GetPlayerByRefInternal(pref);
    if (playGroupPlayer != NULL)
    {
        playGroupPlayer->SetPlayGroupReference(pref);  // binary bug, kept: the ref, not playerPlayGroupRef
    }

    // Only the host sends to everybody.
    SendPlayerPlayGroupChangeToPlayers(!IsHosting(), pref, playerPlayGroupRef);
}

// 0x83313028
void GameManagerGameImpl::OnPlayerPlayGroupChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    int prefToChange;
    buf.DecodeSint32(prefToChange);

    __int64 playerPlayGroupRef;
    buf.DecodeSint64(playerPlayGroupRef);

    bool broadcastToPlayers;
    buf.DecodeBool(broadcastToPlayers);

    GameManagerPlayerImpl *playGroupPlayer = GetPlayerByRefInternal(prefToChange);

    if (playGroupPlayer != NULL)
    {
        playGroupPlayer->SetPlayGroupReference(playerPlayGroupRef);
    }

    Debug::Instance()->Logf(256, "GM: Received player %d playgroup change to pg: %I64x.\n", prefToChange, playerPlayGroupRef);

    // A player's change relayed through the host goes on to the others.
    if (broadcastToPlayers)
    {
        SendPlayerPlayGroupChangeToPlayers(false, prefToChange, playerPlayGroupRef);
    }
}
/// Sends PLAYER_PLAYGROUP_CHANGE: to the host to relay (hostRelay), else to every player.
// 0x83313120
void GameManagerGameImpl::SendPlayerPlayGroupChangeToPlayers(bool hostRelay, int pref, __int64 playerPlayGroupRef)
{
    // The player's ref, its playgroup, and whether the host is to broadcast it.
    PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_PLAYGROUP_CHANGE, pref);

    encoder.EncodeSint64(playerPlayGroupRef);

    // The host relays it to the others (OnPlayerPlayGroupChangeReceived).

    if (hostRelay)
    {
        encoder.EncodeBool(true);
        SendToHostInternal(encoder, true, true, true);
        Debug::Instance()->Logf(256, "GM: Sending player %d playgroup change to host.\n", pref);
    }
    else
    {
        encoder.EncodeBool(false);
        BroadcastInternal(encoder, true, true, true);
        Debug::Instance()->Logf(256, "GM: Broadcasting player %d playgroup change.\n", pref);
    }
}






// 0x83313278
int GameManagerGameImpl::BroadcastInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted)
{
    int result = buf.GetErrorCode();
    if (result != ERR_OK)
    {
        Debug::Instance()->Logf(1024, "BroadcastInternal: buf encoding error %d\n", result);
        return result;
    }

    return BroadcastInternal(buf.GetData(), buf.GetDataLen(), reliable, system, encrypted);
}
// 0x83313350
int GameManagerGameImpl::BroadcastInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted)
{
    int err = 0;

    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);

        // Not to ourselves. Game data only to joined players; system data (roster, join) also to
        // players between their roster and the join completing.

        if (player != mLocalPlayer && (player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED || (system && player->GetPlayerState() >= GAMEMANAGER_PLAYER_STATE_ROSTERSENT)))
        {
            err |= player->SendToInternal(buf, bufSize, reliable, system, encrypted);
        }
    }

    return err;
}
// 0x83313478
int GameManagerGameImpl::BroadcastInternalReliable(const EncodingBuffer &buf, bool system, GameManagerPlayerImpl *unreliablePlayer, bool encrypted)
{
    int result = buf.GetErrorCode();
    if (result != ERR_OK)
    {
        Debug::Instance()->Logf(1024, "BroadcastInternalReliable: buf encoding error %d\n", result);
        return result;
    }

    int err = 0;

    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);

        // As BroadcastInternal, reliable to everybody except unreliablePlayer.


        if (player != mLocalPlayer && (player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED || (system && player->GetPlayerState() >= GAMEMANAGER_PLAYER_STATE_ROSTERSENT)))
        {
            bool reliable = true;
            if (player == unreliablePlayer)
            {

                reliable = false;
            }

            err |= player->SendToInternal(buf.GetData(), buf.GetDataLen(), reliable, system, encrypted);
        }
    }

    return err;
}

// 0x83313620
int GameManagerGameImpl::SendToHostInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted)
{
    int result = buf.GetErrorCode();
    if (result != ERR_OK)
    {
        Debug::Instance()->Logf(1024, "SendToHostInternal: buf encoding error %d\n", result);
        return result;
    }

    if (mHostLink != NULL)
    {
        result = mHostLink->SendData(buf.GetData(), buf.GetDataLen(), system, reliable, encrypted);
    }

    if (result != ERR_OK && system == true)
    {
        // A system message that failed is resent later (ProcessBackedupMessages).
        BackupMessage(buf.GetDataLen(), buf.GetData(), -1);
        result = ERR_OK;
    }

    return result;
}
// 0x83313760
int GameManagerGameImpl::SendToHostInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted)
{
    if (IsHosting())
    {
        FESL_VERIFY(false && "Host can't send to self.");
        return -1;
    }

    int result = 0;
    if (mHostLink != NULL)
    {
        result = mHostLink->SendData(buf, bufSize, system, reliable, encrypted);
    }

    if (result != ERR_OK && system == true)
    {
        // Resent later (ProcessBackedupMessages).
        BackupMessage(bufSize, (const char *)buf, -1);
        result = ERR_OK;
    }

    return result;
}

/**
  \brief The host's PLAYER_RELAY_MESSAGE: game data another player sent through the host (no direct
         connection to it); handled like data received from that player.
*/


// 0x833138B0
void GameManagerGameImpl::OnRelayMessageReceived(int type, GameManagerPlayerImpl *, const DecodingBuffer &buf)
{
    int pr;
    buf.DecodeSint32(pr);

    if (CheckDecodingError(false, NULL, buf)) return;

    GameManagerPlayerImpl *fromPlayer = GetPlayerByRefInternal(pr);
    if (fromPlayer != NULL)
    {
        char data[GAMEMANAGER_DATA_PACKET_SIZE_MAX];
        unsigned int dataSize;
        buf.DecodeBinaryExtent(data, dataSize, sizeof(data));
        if (CheckDecodingError(false, NULL, buf)) return;

        GameManagerConnectionPacket pkt;
        pkt.system = false;
        pkt.data = data;
        pkt.dataSize = dataSize;
        pkt.unsafe = false;
        pkt.ref = fromPlayer->GetPlayerRef();
        HandleIncomingPacket(&pkt);
    }
}





/// Whether the local player has voice hardware (a headset).
// 0x833139D8
bool GameManagerGameImpl::IsLocalVoipHWAvailable() const
{
    return mGameManager->IsVoipLocalHWAvailable();
}
// 0x83313A10
void GameManagerGameImpl::SetSendingVoiceEnabled(bool send)
{
    mGameManager->SetVoipMuted(!send);
}
// 0x83313A50
bool GameManagerGameImpl::IsSendingVoiceEnabled() const
{
    return !mGameManager->GetVoipMuted();
}
/// Tells the others whether the local player has voice hardware now (VOIP_ENABLED_CHANGE; the host relays it).
// 0x83313A98
void GameManagerGameImpl::SendVoipEnabledChangePacket()
{
    // The local player's ref and whether it has voice hardware.

    PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_VOIP_ENABLED_CHANGE, GetLocalPlayer()->GetPlayerRef());
    encoder.EncodeBool(mGameManager->IsVoipLocalHWAvailable());
    if (IsHosting())
    {
        BroadcastInternal(encoder, true, true, true);
    }
    else
    {
        // The host passes it on (OnVoipEnabledChangePacketReceived).
        SendToHostInternal(encoder, true, true, true);
    }

    Debug::Instance()->Logf(256, "GM: Sending voip change\n");
}


// 0x83313BF0
void GameManagerGameImpl::OnVoipEnabledChangePacketReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    int ref;
    buf.DecodeSint32(ref);
    bool enabled;
    buf.DecodeBool(enabled);

    Debug::Instance()->Logf(256, "GM: Received voip change (ID=%i, V=%s)\n", ref, enabled ? "On" : "Off");

    GameManagerPlayerImpl *player = GetPlayerByRefInternal(ref);
    if (player != NULL)
    {
        player->SetVoipHWEnabled(enabled);

        // The player's speaking status changed with it (enabled or disabled).

        if (!player->IsLocalPlayer())
        {

            GetDispatcher()->Dispatch(&GameManagerListener::OnSpeakingStatusChanged, static_cast<GameManagerPlayer *>(player), player->GetSpeakingStatus());
        }
    }

    if (IsHosting())
    {
        // The host passes it on to the others.

        PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_VOIP_ENABLED_CHANGE, ref);
        encoder.EncodeBool(enabled);
        BroadcastInternal(encoder, true, true, true);
        Debug::Instance()->Logf(256, "GM: Rebroadcasting voip change\n");
    }

}



/// VOIP_RECEIVER_CHANGE: the players we send voice to (a count and refs to enable, then to disable).
// 0x83313DE0
void GameManagerGameImpl::OnVoipReceiverChangePacketReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Logf(256, "GM: Received voip receiver change\n");
    unsigned char enableCount;
    unsigned char disableCount;
    buf.DecodeUint8(enableCount);

    // Send voice to these.
    for (unsigned int counter = 0; counter < enableCount; ++counter)
    {
        int ref = -1;
        buf.DecodeSint32(ref);
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(ref);
        if (player != NULL)

            player->EnableVoiceSending(true);

    }

    buf.DecodeUint8(disableCount);

    // No more voice to these.
    for (unsigned int counter = 0; counter < disableCount; ++counter)
    {
        int ref = -1;
        buf.DecodeSint32(ref);
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(ref);
        if (player != NULL)

            player->EnableVoiceSending(false);
    }

}


// 0x83313F70
void GameManagerGameImpl::OnBlockUser(CommBlockedUser *user, int err)
{
    if (err == ERR_OK && user != NULL)
    {
        // A user blocked for everything or for voice is muted when in the game.
        if (user->GetBlockType() == MESSENGER_ATTRIBUTE_BLOCK_ALL || user->GetBlockType() == MESSENGER_ATTRIBUTE_VOIP)
        {


            GameManagerPlayerImpl *player = static_cast<GameManagerPlayerImpl *>(GetPlayerByName(user->GetUsername()));

            if (player != NULL)
            {
                player->SetMuteFlag(true);
            }
        }
    }
}
// 0x83314050
void GameManagerGameImpl::OnUnblockUser(CommBlockedUser *user, int err)
{
    if (err == ERR_OK && user != NULL)
    {
        // An unblocked user in the game can be heard again.

        GameManagerPlayerImpl *player = static_cast<GameManagerPlayerImpl *>(GetPlayerByName(user->GetUsername()));

        if (player != NULL)
        {
            player->SetMuteFlag(false);
        }
    }
}
// 0x833140F0
void GameManagerGameImpl::OnSetBlockType(CommBlockedUser *user, int err)
{
    if (err == ERR_OK && user != NULL)
    {
        // The player is muted while blocked for everything or for voice.

        GameManagerPlayerImpl *player = static_cast<GameManagerPlayerImpl *>(GetPlayerByName(user->GetUsername()));

        if (player != NULL)
        {

            if (user->GetBlockType() == MESSENGER_ATTRIBUTE_BLOCK_ALL || user->GetBlockType() == MESSENGER_ATTRIBUTE_VOIP)
            {
                player->SetMuteFlag(true);
            }
            else
            {
                player->SetMuteFlag(false);
            }
        }
    }
}
/// Stops the game's VoIP (and the game manager's VoIP system, when shutdownVoipSystem) until RestartVoip.
// 0x833141E0
void GameManagerGameImpl::StopVoip(bool shutdownVoipSystem)
{
    if (mVoipType != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        mGameVoipEnabled = false;

        if (shutdownVoipSystem)
            mGameManager->ShutdownVoip();
    }
}
// 0x83314238
void GameManagerGameImpl::RestartVoip()
{
    if (mVoipType != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        GameManagerPlayer *localPlayer = GetLocalPlayer();
        mGameVoipEnabled = localPlayer == NULL || mVoipEnabledForPlayerType[localPlayer->GetPlayerType()];

        if (mGameVoipEnabled)
        {
            mGameManager->StartupVoip(GetMaxVoipPlayerCount(), GetVoipType(), mLocalPlayerRef, this);

            // Voice connections to the players we are connected to.
            void *pos = mPlayerList.GetHeadPos();
            while (pos != NULL)
            {
                GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
                if (!player->IsLocalPlayer() && player->HasDirectConnection())
                {
                    player->MakeVoipConnection(player->GetPlayerRef());
                }
            }
        }
    }
}
/// The players the game's VoIP is set up for: the capacities of the player types with VoIP.
// 0x83314408
unsigned int GameManagerGameImpl::GetMaxVoipPlayerCount() const
{
    unsigned int count = 0;
    for (int i = GAME_PLAYER_TYPE_PARTICIPANT; i < GAME_PLAYER_TYPE_COUNT; ++i)
    {
        if (IsVoipEnabledForPlayerType((GamePlayerType)i))
            count += GetPlayerTypeCapacity((GamePlayerType)i);
    }
    return count;
}


// 0x833144B8
void GameManagerGameImpl::OnVoipStatusChanged(VoipRefT *pVoip, VoipCbTypeE eCbType, int iValue)
{
    // The DirtySDK VoIP's events (the game manager's OnVoipStatusChanged forwards them): headset changes,
    // who is talking, and whether we are talking. The listeners hear the changed speaking statuses.
    GameManagerImpl *gm = ServiceHubImpl::Instance()->GetGameManagerImpl();

    switch (eCbType)
    {
        case VOIP_CBTYPE_HSETEVENT:
        {
            // iValue: a bit per user index with a headset.
            gm->SetHeadsetConnectedBits(iValue);

            // Ours.
            bool bLocalPlayerHW = (iValue & (1 << ConnectionImpl::Instance()->GetActiveUserIndex())) != 0;

            GameManagerPlayerImpl *plyr = static_cast<GameManagerPlayerImpl *>(GetLocalPlayer());
            if (plyr != NULL)
            {
                // The local player's speaking status follows.
                plyr->SetVoipHWEnabled(bLocalPlayerHW);


                GameManagerSpeakerStatus status = plyr->GetSpeakingStatus();


                GetDispatcher()->Dispatch(&GameManagerListener::OnSpeakingStatusChanged, static_cast<GameManagerPlayer *>(plyr), status);
            }

            break;
        }
        case VOIP_CBTYPE_FROMEVENT:
        {
            // iValue: a bit per VoIP slot that is talking. Report the players whose bit changed.


            unsigned int oldStatus = gm->GetVoipSpeakingBits();
            gm->SetVoipSpeakingBits(iValue);


            GameManagerPlayerImpl *plyr = NULL;
            unsigned int playerCount = GetPlayerCount();
            bool wasSpeaking = false, isSpeaking = false;
            for (unsigned int i = 0; i < playerCount; ++i)
            {
                // Players of the game, by index.
                plyr = GetPlayerByIndexInternal(i);

                if (plyr != NULL)
                {
                    if (plyr->GetVoipSlotId() >= 0)
                    {
                        wasSpeaking = (oldStatus & (1 << plyr->GetVoipSlotId())) != 0;
                        isSpeaking = (iValue & (1 << plyr->GetVoipSlotId())) != 0;

                        if (wasSpeaking != isSpeaking)
                        {
                            // Players without voice hardware stay disabled.
                            GameManagerSpeakerStatus status = plyr->GetSpeakingStatus();



                            if (status != GAMEMANAGER_SPEAKER_STATUS_DISABLED)
                            {


                                GetDispatcher()->Dispatch(&GameManagerListener::OnSpeakingStatusChanged, static_cast<GameManagerPlayer *>(plyr), status);
                            }
                        }
                    }
                }
                else
                    // The end of the player list.
                    break;
            }

            break;
        }
        case VOIP_CBTYPE_SENDEVENT:
        {
            bool wasSpeaking = gm->GetVoipSpeaking();
            gm->SetVoipSpeaking(iValue > 0);

            if (wasSpeaking != (iValue > 0))
            {
                GameManagerPlayerImpl *plyr = static_cast<GameManagerPlayerImpl *>(GetLocalPlayer());
                if (plyr != NULL)
                {
                    // We started or stopped talking.
                    GameManagerSpeakerStatus status = plyr->GetSpeakingStatus();


                    GetDispatcher()->Dispatch(&GameManagerListener::OnSpeakingStatusChanged, static_cast<GameManagerPlayer *>(plyr), status);
                }
            }
            break;
        }
    }
}






/// The theater's queue info notice: our new position in the queue of the game.
// 0x83314848
void GameManagerGameImpl::HandleQueueNotice(Transaction *res)
{
    TheaterQueueInfoNotice result(res);
    mQueuePosition = result.GetQueuePosition();
    mQueueSize = result.GetQueueLength();

    // The listeners show it.

    GetDispatcher()->Dispatch(&GameManagerListener::OnQueuePositionUpdated, static_cast<GameManagerQueuedGame *>(this));
}


// 0x83314918
void GameManagerGameImpl::IncrementPlayerTypeCount(GamePlayerType playerType)
{
    ++mPlayerTypeCount[playerType];
}
/// One player of the type less (never below zero).
// 0x83314968
void GameManagerGameImpl::DecrementPlayerTypeCount(GamePlayerType playerType)
{
    if (mPlayerTypeCount[playerType] > 0)
        --mPlayerTypeCount[playerType];
}


















GameManagerHostedGame::~GameManagerHostedGame() {}  // 0x833149D8
// 0x83314A08
GameManagerHostedGameImpl::GameManagerHostedGameImpl() : mCreateGameParams(), mPersistentId()
{
    Clear();

    // The host's own system packets, besides those of every player (GameManagerGameImpl).
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_HELLO,
                     this, &GameManagerHostedGameImpl::OnHelloReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_ROSTER_ACK,
                     this, &GameManagerHostedGameImpl::OnRosterAckReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY_RESULT,
                     this, &GameManagerHostedGameImpl::OnPlayerJoinQueryResultReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_GOODBYE,
                     this, &GameManagerHostedGameImpl::OnGoodbyeReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_ESTABLISHED,
                     this, &GameManagerHostedGameImpl::OnConnectionChangeReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_LOST,
                     this, &GameManagerHostedGameImpl::OnConnectionChangeReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_RELAY_REQUEST,
                     this, &GameManagerHostedGameImpl::OnRelayRequestReceived);
    SetPacketHandler(GAMEMANAGER_PACKET_TYPE_START_GAME_READY,
                     this, &GameManagerHostedGameImpl::OnStartGameReadyReceived);
}
// 0x83314C30
GameManagerHostedGameImpl::~GameManagerHostedGameImpl()
{
    if (mGameManager != NULL)
    {
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_HELLO);
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_ROSTER_ACK);
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY_RESULT);
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_GOODBYE);
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_ESTABLISHED);
        ClearPacketHandler(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_LOST);
    }

    // The theater's callbacks for this game.
    static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor())->CancelByTransactorObject(this);

    DestroyBasicAttributeMap();
    DestroyDetailAttributeMap();

    // The VoIP manager, the custom join queue and the seat reservations.
    if (mVoipManager != NULL)
    {
        delete mVoipManager;
        mVoipManager = NULL;
    }

    if (mQueuedPlayerList != NULL)
    {
        delete mQueuedPlayerList;
        mQueuedPlayerList = NULL;
    }

    if (mReservationList != NULL)
    {
        delete mReservationList;
        mReservationList = NULL;
    }

    Clear();
}
// 0x83314EF8
void GameManagerHostedGameImpl::Clear()
{
    memset(mResetTicket, 0, sizeof(mResetTicket));
    memset(mSecret, 0, sizeof(mSecret));
    memset(mGameName, 0, sizeof(mGameName));

    mBasicAttributeMap = NULL;
    mDetailedAttributeMap = NULL;

    mHostMigrationFinishTime = 0;
    mQueueLength = 0;
    mDataExtender = NULL;
    mJoiningObserverCount = 0;
    mLastAvailablePlayerSlotCount = 0;

    mVoipManager = NULL;

    mQueuedPlayerList = NULL;
    mReservationList = NULL;

    // The arbitration registration (CheckRegisteredUserCount).
    mRegisterCount = 0;
    mRegisterStartTime = 0;

    mGameNameDirty = false;
}
// 0x83314FF0
void GameManagerHostedGameImpl::DestroyBasicAttributeMap()
{
    if (mBasicAttributeMap != NULL)
    {
        delete mBasicAttributeMap;
        mBasicAttributeMap = NULL;
    }
}
// 0x83315090
void GameManagerHostedGameImpl::DestroyDetailAttributeMap()
{
    if (mDetailedAttributeMap != NULL)
    {
        delete mDetailedAttributeMap;
        mDetailedAttributeMap = NULL;
    }
}


/// As GameManagerGameImpl::MakePlayerActive; an observer stops counting as joining, the theater gets
/// the new player type counts.
// 0x83315130
void GameManagerHostedGameImpl::MakePlayerActive(GameManagerPlayerImpl *player)
{
    GameManagerGameImpl::MakePlayerActive(player);

    if (player->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER)
    {
        --mJoiningObserverCount;
    }

    UpdateTheaterPlayerTypeInfo();
}
// 0x833151A0
int GameManagerHostedGameImpl::AssignPlayerSlot(GameManagerPlayerImpl *playerToAssign)
{
    // The first free game slot, or -1.
    int result = -1;

    unsigned int maxPlayerCount = GetMaxPlayerCount();
    for (unsigned int counter = 0; counter < maxPlayerCount; ++counter)
    {
        if (mPlayerSlotList[counter] == NULL)
        {
            mPlayerSlotList[counter] = playerToAssign;
            result = counter;
            break;
        }
    }

    FESL_VERIFY(result != -1);
    return result;
}
// 0x833152D0
int GameManagerHostedGameImpl::AssignVoipSlot(GamePlayerType playerType, GameManagerPlayerImpl *playerToAssign)
{
    // The first free VoIP slot (players of a type without VoIP get none), or -1.
    int result = -1;

    if (IsVoipEnabledForPlayerType(playerType))
    {
        unsigned int maxPlayerCount = GetMaxVoipPlayerCount();
        FESL_ASSERT(maxPlayerCount <= mVoipSlotList.capacity());

        for (unsigned int counter = 0; counter < maxPlayerCount; ++counter)
        {
            if (mVoipSlotList[counter] == NULL)
            {
                mVoipSlotList[counter] = playerToAssign;
                result = counter;
                break;
            }
        }
    }

    return result;
}

/**
  \brief Makes the game a failed create: the destroy request CREATE with the error (DispatchDestroyListener
         reports it to the listeners as OnGameCreated).
*/




// 0x83315420
void GameManagerHostedGameImpl::Create(GameManagerImpl *gameManager, Dispatcher<GameManagerListener,8> *dispatcher, int destroyErrorCode)
{
    mGameManager = gameManager;
    mDispatcher = dispatcher;
    SetDestroyFlag(CREATE, destroyErrorCode, 0);
}


/// Starts hosting a game of the create parameters; SessionCreateCb goes on with the theater.
// 0x83315480
void GameManagerHostedGameImpl::Create(GameManagerImpl *gameManager, const GameManagerCreateGameParams *createParams, TheaterGameType type, unsigned short overrideListenPortOffset, Dispatcher<GameManagerListener,8> *dispatcher)
{
    mGameManager = gameManager;
    mDispatcher = dispatcher;
    mCreateGameParams = *createParams;

    // A game needs a name. (The Theater create-game parameters are a protected base of mCreateGameParams.)
    if (strcmp(createParams->GetGameName(), "") == 0)
    {
        FESL_ASSERT(false && "Error: can't create a game with no name");
        mIsHosting = true;
        SetDestroyFlag(CREATE, GAMEMANAGER_ERR_GAMENAME_EMPTY, 0);
        return;
    }

    mReserveHost = ((TheaterCreateGameParams &)mCreateGameParams).GetReserveHostStatus();
    SetGameBrowserGameName(createParams->GetGameName());
    mQueueLength = createParams->GetQueueLength();

    // The port the game's connections listen on.
    mOverrideListenPortOffset = overrideListenPortOffset;
    ((TheaterCreateGameParams &)mCreateGameParams).SetPort(mGameManager->GetListenPort());

    // VoIP settings this platform cannot do.
    if (mCreateGameParams.GetVoipType() == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER)
    {
        FESL_VERIFY(false && "Client-Server VOIP works only on Win32/Linux platforms!\n");
        mCreateGameParams.SetVoipType(GAMEMANAGER_VOIP_TYPE_DISABLED);
    }

    // A VoIP mesh needs peer to peer connections.


    if (mCreateGameParams.GetVoipType() == GAMEMANAGER_VOIP_TYPE_MESH && mCreateGameParams.GetNetworkType() != GAMEMANAGER_PEER_PEER_PARTIAL && mCreateGameParams.GetNetworkType() != GAMEMANAGER_PEER_PEER_REQUIRED)
    {
        FESL_ASSERT(false && "VOIP must be disabled. Voip-Mesh requires a peer to peer network!\n");
        mCreateGameParams.SetVoipType(GAMEMANAGER_VOIP_TYPE_DISABLED);
    }

    // Host migration needs a host that is a player: not for a dedicated server (which does not reserve
    // a seat for itself), and not with a custom join queue (the queue lives on the host).












    if (mCreateGameParams.IsHostMigrationEnabled() && !mReserveHost)
    {
        FESL_VERIFY(false && "Host migration cannot be enabled with dedicated servers!\n");
        mCreateGameParams.SetHostMigrationEnabled(false);
    }


    if (mCreateGameParams.IsCustomQueuingEnabled())
    {
        if (mCreateGameParams.IsHostMigrationEnabled())
        {
            FESL_VERIFY(false && "Host migration cannot be enabled with custom queuing!\n");
            mCreateGameParams.SetHostMigrationEnabled(false);
        }
    }

    // No more players than the title allows.
    int maxPossiblePlayers = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetMaxPossibleGamePlayerCount();
    if (mCreateGameParams.GetMaxPlayers() > maxPossiblePlayers)
    {
        FESL_ASSERT(false && "Attempting to create a game with more players than the maximum possible players.");
        mIsHosting = true;
        SetDestroyFlag(CREATE, GAMEMANAGER_ERR_TOO_MANY_PLAYERS, 0);
        return;
    }

    // And at least one participant.
    if (mCreateGameParams.GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT) == 0)
    {
        FESL_ASSERT(false && "Error: can't create a game with zero participant capacity");
        mIsHosting = true;
        SetDestroyFlag(CREATE, GAMEMANAGER_ERR_ZERO_PARTICIPANT_GAME, 0);
        return;
    }

    // The player types.
    for (int i = GAME_PLAYER_TYPE_PARTICIPANT; i < GAME_PLAYER_TYPE_COUNT; ++i)
    {
        mPlayerTypeCapacity[i] = mCreateGameParams.GetPlayerTypeCapacity((GamePlayerType)i);
        mPlayerTypeCount[i] = 0;
        mVoipEnabledForPlayerType[i] = mCreateGameParams.IsVoipEnabledForPlayerType((GamePlayerType)i);
    }

    // The reset ticket is the hosted game's; the theater does not get it with the create.
    Utilities::StringCopy(mResetTicket, sizeof(mResetTicket), ((TheaterCreateGameParams &)mCreateGameParams).GetResetTicket());
    ((TheaterCreateGameParams &)mCreateGameParams).SetResetTicket("");

    // The game's settings.
    SetGameState(GAMEMANAGER_GAME_STATE_CREATING);
    mIsHosting = true;
    mGameType = type;
    ((TheaterCreateGameParams &)mCreateGameParams).SetGameType(type);
    mCurrentJoinMode = mCreateGameParams.GetJoinMode();
    mCurrentJoinFlags = mCreateGameParams.GetJoinFlags();
    ((TheaterCreateGameParams &)mCreateGameParams).SetTheaterJoinMode(GetTheaterJoinMode());

    mNetworkType = mCreateGameParams.GetNetworkType();
    mRanked = mCreateGameParams.IsRanked();
    mJoinInProgress = mCreateGameParams.IsJoinInProgressEnabled();
    mJoinViaPresence = mCreateGameParams.IsJoinViaPresenceEnabled();
    mInviteStatus = mCreateGameParams.GetInviteStatus();
    mVoipType = mCreateGameParams.GetVoipType();
    mHostMigrationEnabled = mCreateGameParams.IsHostMigrationEnabled();

    if (type == THEATER_GAME_TYPE_GAME)
    {
        // As in a joined game (GameManagerGameImpl::Join).
        mAllowUnsafeDeliveries = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetEnableUnsafeGamePacketDelivery();
    }
    else
    {
        mAllowUnsafeDeliveries = false;
    }

    // The player lists, sized for the game.
    mPlayerList.Alloc(mCreateGameParams.GetMaxPlayers(), 0, false, false);
    mActiveList.Alloc(mCreateGameParams.GetMaxPlayers(), 0, true, false);
    mPlayerSlotList.resize(mCreateGameParams.GetMaxPlayers(), NULL);
    mVoipSlotList.resize(GetMaxVoipPlayerCount(), NULL);
    mHostedPlayerList.Alloc(mCreateGameParams.GetMaxPlayers(), 0, false, false);

    // The game browser attributes, with the title's limits.
    GameManagerParameters *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    int attribCount, attribKeyMaxSize, attribValueMaxSize;

    gmParams->GetGameBaseAttributeLimits(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mBasicAttributeMap = StringMapAttributeMapBase::Create(attribCount, attribKeyMaxSize, attribValueMaxSize);

    gmParams->GetGameDetailedAttributeLimits(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mDetailedAttributeMap = StringMapAttributeMapBase::Create(attribCount, attribKeyMaxSize, attribValueMaxSize);

    // The title's data in the game's packets.
    SetDataExtender(mCreateGameParams.GetDataExtender());

    // The VoIP slots of the players are the host's to give.
    if (GetVoipType() != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        mVoipManager = new GameVoIPManagerImpl(this);
    }

    if (createParams->IsCustomQueuingEnabled())
    {
        mQueuedPlayerList = new GameManagerQueuedPlayerListImpl(this, mDispatcher);
    }

    // Seats reserved by the theater (HandleReservationNotifyNotice).
    mReservationList = new ReservationList;

    // The Xbox 360 session; an Xbox 360 session has at most 256 players.


    if (createParams->GetMaxPlayers() > 256)
    {
        FESL_VERIFY(createParams->GetMaxPlayers() < 256 && "Error: Cannon create Xenon Games with > 256 players!");

        SetDestroyFlag(CREATE, GAMEMANAGER_ERR_TOO_MANY_PLAYERS, 0);
        return;
    }

    // SessionCreateCb creates the theater game.
    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerHostedGameImpl::SessionCreateCb);

    // One more seat in the session for the player coming out of the queue (GetXb360SessionMaxPlayers).

    if (mQueueLength > 0)
    {
        mCreateGameParams.SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, mCreateGameParams.GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT) + 1);
    }

    mXb360Session.CreateSession(cb, &mCreateGameParams, true, mGameType == THEATER_GAME_TYPE_GAME);

    // The game itself keeps the real capacity.
    if (mQueueLength > 0)
    {
        mCreateGameParams.SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, mCreateGameParams.GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT) - 1);
    }





}
// 0x83315F90
void GameManagerHostedGameImpl::SessionCreateCb(int err)
{
    if (err == ERR_OK)
    {
        // The session exists: create the theater game with its id (OnCreateGameCb answers).

        ((TheaterCreateGameParams &)mCreateGameParams).SetXb360SessionId(&mXb360Session.GetSessionId());


        char buf[2048];
        Transaction ft(buf, sizeof(buf));



        ServiceHubImpl::Instance()->GetTheaterService()->CreateGame(&ft, (const TheaterCreateGameParams *)&mCreateGameParams, GetExternalPort());

        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft, this, &GameManagerHostedGameImpl::OnCreateGameCb, NULL, DEFAULT_TIMEOUT);

    }
    else
    {
        // No session, no game.
        SetDestroyFlag(CREATE, err, 0);
    }
}

// 0x83316110
void GameManagerHostedGameImpl::OnCreateGameCb(Transaction *res, void *)
{
    if (!res->IsInError())
    {
        TheaterCreateGameResult cgr(res);
        mLobbyRef = cgr.GetLobbyId();
        mGameRef = cgr.GetGameId();
        Utilities::StringCopy(mEKEY, sizeof(mEKEY), cgr.GetEncryptionKey());

        // The game browser attributes the game was created with are the published ones.
        mBasicAttributeMap->Copy(mCreateGameParams.GetAttributes());
        mBasicAttributeMap->ClearModifiedFlags();

        SetSecret(cgr.GetSecret());
        SetPersistentId(*cgr.GetPersistentId());

        // The game manager finds our external address (echo service).

        mGameManager->DoEcho(this);

        if (mReserveHost)
        {
            // The host is a player of its game: it enters it (CreateGameEnterGameCb, then the enter-game notice).
            char buf[512];

            Transaction txn(buf, sizeof(buf));

            ServiceHubImpl::Instance()->GetTheaterService()->EnterGameRequest(&txn, mLobbyRef, mGameRef, GetExternalPort(), GetListenPort(), NULL, NULL, 0, GAME_PLAYER_TYPE_PARTICIPANT, 0);

            ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&txn, this, &GameManagerHostedGameImpl::CreateGameEnterGameCb, NULL, DEFAULT_TIMEOUT);
        }
        else
        {
            // A dedicated server does not play: the game is ready.
            FinishCreatingGame();
        }
    }
    else
    {
        int err = res->GetErrorCode();

        // The theater still has a game of ours (a previous run that did not remove it): remove it, then
        // try again (RemoveUnmanagedGameCb).




        if (err == THEATER_ERR_IN_GAME)
        {

            char buf[64];
            Transaction txn(buf, sizeof(buf));
            ServiceHubImpl::Instance()->GetTheaterService()->RemoveGame(&txn, mGameType);

            ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&txn, this, &GameManagerHostedGameImpl::RemoveUnmanagedGameCb, NULL, DEFAULT_TIMEOUT);
        }
        else
        {
            // The create failed.
            SetDestroyFlag(CREATE, err, 0);
        }
    }
}







/// The theater's answer to the host's own enter-game request: on an error the game is removed again and the create fails.
// 0x833164B0
void GameManagerHostedGameImpl::CreateGameEnterGameCb(Transaction *res, void *)
{
    if (res->IsInError())
    {
        // Success goes on with the enter-game notice (HandleEnterGameNotice, SendHostPlayerEntered).


        char txnbuf[128];
        Transaction ft1(txnbuf, sizeof(txnbuf));
        ServiceHubImpl::Instance()->GetTheaterService()->RemoveGame(&ft1, GetLobbyRef(), GetGameRef());

        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);


        SetDestroyFlag(CREATE, res->GetErrorCode(), 0);
    }


}


/// The removal of an old game of ours (OnCreateGameCb): the create is tried again.
// 0x83316630
void GameManagerHostedGameImpl::RemoveUnmanagedGameCb(Transaction *res, void *)
{
    if (res->IsInError())
    {
        // It stays: the create fails.

        SetDestroyFlag(CREATE, res->GetErrorCode(), 0);
    }
    else
    {
        // As if the session had just been created.
        SessionCreateCb(ERR_OK);
    }
}


/// Tells the theater the host player entered its game (the enter-game notice for the host); HostPlayerEnteredCb answers.
// 0x833166A0
void GameManagerHostedGameImpl::SendHostPlayerEntered(const TheaterEnterGameNoticeResult *egnr)
{
    char txnbuf[512];

    Transaction ft1(txnbuf, sizeof(txnbuf));

    ServiceHubImpl::Instance()->GetTheaterService()->PlayerEntered(&ft1, GetLobbyRef(), GetGameRef(), egnr->GetPlayerId(), NULL, 0);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::HostPlayerEnteredCb, NULL, DEFAULT_TIMEOUT);
}


// 0x83316818
void GameManagerHostedGameImpl::HostPlayerEnteredCb(Transaction *res, void *)
{
    if (!res->IsInError())
    {
        TheaterPlayerEnteredResult result(res);

        // The host player is in its game.
        UpdateGamePresenceSettings(false);

        GameManagerPlayerImpl *player = GetPlayerByRefInternal(result.GetPlayerId());
        MakePlayerActive(player);


        FinishCreatingGame();
    }

    else
    {
        // The theater does not have us in the game: remove it (HostPlayerEnteredRemoveGameCb fails the create).
        char buf[512];
        Transaction ft1(buf, sizeof(buf));
        ServiceHubImpl::Instance()->GetTheaterService()->RemoveGame(&ft1, GetLobbyRef(), GetGameRef());

        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::HostPlayerEnteredRemoveGameCb, NULL, DEFAULT_TIMEOUT);
    }
}
// 0x833169E0
void GameManagerHostedGameImpl::HostPlayerEnteredRemoveGameCb(Transaction *res, void *)
{
    // The create failed with the enter error.
    SetDestroyFlag(CREATE, res->GetErrorCode(), 0);
}
// 0x83316A28
void GameManagerHostedGameImpl::FinishCreatingGame()
{
    // The game exists. A reset game (HandleResetGame) completes its reset first.
    if (mResetTicket[0] != '\0')
    {
        GameResetComplete();
    }

    // The host's VoIP, for the host player's type; the VoIP manager gives the players their slots.


    if (mVoipType != GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER)
    {
        mGameVoipEnabled = mVoipEnabledForPlayerType[mLocalPlayerType] && mVoipType != GAMEMANAGER_VOIP_TYPE_DISABLED;
    }


    if (mLocalPlayer != NULL && GetVoipType() != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        mGameManager->StartupVoip(GetMaxVoipPlayerCount(), GetVoipType(), mLocalPlayerRef, this);
    }

    // The host player is the first player with voice.

    if (mVoipManager != NULL)
    {
        mVoipManager->Initialize();

        if (mLocalPlayer != NULL && IsVoipEnabledForPlayerType(mLocalPlayer->GetPlayerType()))
        {
            mVoipManager->AddVoIPPlayer(mLocalPlayer->GetPlayerRef());
        }
    }

    SetGameState(GAMEMANAGER_GAME_STATE_ACTIVE);

    // Created.

    TelemetryHelperLogEvent('GMGR', 'ACTC', NULL);

    GetDispatcher()->Dispatch(&GameManagerListener::OnGameCreated, static_cast<GameManagerHostedGame *>(this), mGameManager->TranslateErrorCode(ERR_OK));
}

/**
  \brief The host's per-frame work: the arbitration registration and host migration timeouts, the custom
         queue's join queries, the available slot count the listeners see, the VoIP manager, then the game.
*/


// 0x83316C80
void GameManagerHostedGameImpl::Idle(unsigned long curMillis)
{
    if (IsHosting())
    {
        // Waiting for the players' arbitration registration (StartGame).

        if (mRegisterStartTime > 0)
        {
            CheckRegisteredUserCount(curMillis);
        }

        // A host migration waits for the players to rejoin (HandleHostTransferFinishNoticeHost).

        if (IsMigrating() && mHostMigrationFinishTime > 0)
        {
            CheckHostMigrationJoinCount(curMillis);
        }

        // Joining players wait for the other players' answers (PLAYER_JOIN_QUERY).
        if (!IsGameInProgress() || IsJoinInProgressEnabled())
        {
            UpdateJoinQueries(curMillis);
        }
    }

    // The listeners hear when the free slot count changes.
    unsigned int curAvailablePlayerSlotCount = GetAvailablePlayerSlotCount();

    if (mLastAvailablePlayerSlotCount != curAvailablePlayerSlotCount)
    {
        GetDispatcher()->Dispatch(&GameManagerListener::OnAvailableSlotCountUpdate, (int)curAvailablePlayerSlotCount);
        mLastAvailablePlayerSlotCount = curAvailablePlayerSlotCount;
    }

    if (mVoipManager != NULL)
    {
        mVoipManager->Idle(curMillis);
    }

    // What every game does.
    GameManagerGameImpl::Idle(curMillis);
}







/// Keeps the game's persistent id (the theater's, from the create).
// 0x83316E58
void GameManagerHostedGameImpl::SetPersistentId(const Guid &persistentId)
{
    mPersistentId = persistentId;
}
// 0x83316E90
void GameManagerHostedGameImpl::SetSecret(const char *secret)
{
    Utilities::StringCopy(mSecret, sizeof(mSecret), secret);
}
// 0x83316EC8
void GameManagerHostedGameImpl::SetJoinMode(GameManagerJoinMode mode)
{
    if (mode == mCurrentJoinMode)
        // Nothing changes.

        return;

    // The players (HOST_PROPERTY_CHANGE) and the theater.
    mCurrentJoinMode = mode;
    SendHostPropertyChangePacket();
    UpdateTheaterJoinMode();

    if (GetTheaterJoinMode() == THEATER_JOIN_CLOSED)
    {
        // Players that did not finish joining are removed.
        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
            if (!player->IsHost() && player->GetPlayerState() != GAMEMANAGER_PLAYER_STATE_JOINED)
            {
                RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_DISCONNECTED, true);
            }
        }
    }
}
// 0x83316FD8
void GameManagerHostedGameImpl::UpdateTheaterJoinMode()
{
    // The theater's join mode of the game (GetTheaterJoinMode), as a bracketed update.
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, GetLobbyRef(), GetGameRef(), true);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);

    // No name, no attributes: only the join mode changes.
    ServiceHubImpl::Instance()->GetTheaterService()->UpdateGameData(&ft1, GetLobbyRef(), GetGameRef(), NULL, NULL, GetTheaterJoinMode(), NULL);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft1);

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, GetLobbyRef(), GetGameRef(), false);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);
}

// 0x833172F8
void GameManagerHostedGameImpl::UpdateTheaterPlayerTypeInfo()
{
    // The theater's player type capacities and counts of the game, as a bracketed update.
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, GetLobbyRef(), GetGameRef(), true);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);


    ServiceHubImpl::Instance()->GetTheaterService()->UpdateGameData(&ft1, GetLobbyRef(), GetGameRef(), GetTheaterJoinMode(), mPlayerTypeCapacity, mPlayerTypeCount);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft1);

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, GetLobbyRef(), GetGameRef(), false);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);
}
// 0x83317610
void GameManagerHostedGameImpl::SetJoinFlags(unsigned int flags)
{
    mCurrentJoinFlags = flags;
    SendHostPropertyChangePacket();
}
// 0x83317648
TheaterJoinMode GameManagerHostedGameImpl::GetTheaterJoinMode() const
{
    if (mCurrentJoinMode == GAMEMANAGER_JOIN_MODE_CLOSED)
        return THEATER_JOIN_CLOSED;
    else
    if (mCurrentJoinMode == GAMEMANAGER_JOIN_MODE_WAIT || (!IsJoinInProgressEnabled() && IsGameInProgress()) || IsMigrating())
        return THEATER_JOIN_WAIT;

    return THEATER_JOIN_OPEN;
}
// 0x83317718
const char *GameManagerHostedGameImpl::GetGameBrowserAttribute(const char *name) const
{
    return mBasicAttributeMap->GetString(name);
}
// 0x83317768
const char *GameManagerHostedGameImpl::GetGameBrowserDetailedAttribute(const char *name) const
{
    return mDetailedAttributeMap->GetString(name);
}
// 0x833177B8
int GameManagerHostedGameImpl::SetGameBrowserAttribute(const char *name, const char *value)
{
    return mBasicAttributeMap->SetString(name, value);
}
// 0x83317810
int GameManagerHostedGameImpl::SetGameBrowserDetailedAttribute(const char *name, const char *value)
{
    return mDetailedAttributeMap->SetString(name, value);
}
// 0x83317868
GameManagerHostedPlayer *GameManagerHostedGameImpl::GetHostedPlayerByRef(int ref) const
{
    return mHostedPlayerList.GetByKey(ref, &GameManagerHostedPlayerImpl::GetPlayerRef);
}
// 0x833178D0
void GameManagerHostedGameImpl::SetPlayerTypeCapacity(GamePlayerType playerType, unsigned int capacity)
{
    // The players hear the new capacity (HOST_PROPERTY_CHANGE), the theater the new player type info.
    unsigned int originalCapacity = mPlayerTypeCapacity[playerType];
    if (originalCapacity == capacity)
        // Unchanged.
        return;

    // A game keeps at least one participant seat, and every player it has.

    if (playerType == GAME_PLAYER_TYPE_PARTICIPANT && capacity == 0)
    {
        FESL_ASSERT(false && "Error: cannot set the participant capacity to zero.");
        return;
    }


    if (capacity < mPlayerTypeCount[playerType])
    {
        FESL_VERIFY(false && "Error: cannot set the playerTypeCapacity below the current playerTypeCount.");
        return;
    }

    // No more players than the title allows.
    unsigned int originalMaxVoipPlayerCount = GetMaxVoipPlayerCount();
    unsigned int originalMaxPlayerCount = GetMaxPlayerCount();
    unsigned int newMaxPlayerCount = originalMaxPlayerCount + (capacity - originalCapacity);
    int maxPossiblePlayers = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams()->GetMaxPossibleGamePlayerCount();
    if (newMaxPlayerCount > maxPossiblePlayers)
    {
        FESL_ASSERT(false && "Error: Cannot raise maxPlayers above GameManagerParams::GetMaxPossibleGamePlayerCount");
        return;
    }

    mPlayerTypeCapacity[playerType] = capacity;

    // The player lists grow (they never shrink).
    unsigned int allocatedMaxCount = mPlayerList.GetAllocatedSize();
    if (newMaxPlayerCount > allocatedMaxCount)
    {
        unsigned int growthAmount = newMaxPlayerCount - allocatedMaxCount;
        mPlayerList.Grow(growthAmount);
        mActiveList.Grow(growthAmount);
        mPlayerSlotList.resize(newMaxPlayerCount, NULL);
        mHostedPlayerList.Grow(growthAmount);
    }

    // The VoIP is set up for a number of players: start it again.
    if (originalMaxVoipPlayerCount != GetMaxVoipPlayerCount())
    {
        mVoipSlotList.resize(GetMaxVoipPlayerCount(), NULL);

        StopVoip(true);
        RestartVoip();
    }

    // The session, the players and the theater.
    UpdateGamePresenceSettings(false);
    SendHostPropertyChangePacket();
    UpdateTheaterPlayerTypeInfo();
}

// 0x83317C18
void GameManagerHostedGameImpl::SetJoinInProgressEnabled(bool enabled)
{
    if (mJoinInProgress != enabled)
    {
        mJoinInProgress = enabled;
        UpdateGamePresenceSettings(false);
        SendHostPropertyChangePacket();

        // The theater's join mode depends on it while the game is in progress (GetTheaterJoinMode).
        if (mInProgress)
        {

            UpdateTheaterJoinMode();
        }
    }
}
// 0x83317C90
void GameManagerHostedGameImpl::SetJoinViaPresenceEnabled(bool enabled)
{
    if (mJoinViaPresence != enabled)
    {
        FESL_VERIFY(GetJoinMode() != Fesl::GAMEMANAGER_JOIN_MODE_CLOSED || enabled == false);
        mJoinViaPresence = enabled;
        UpdateGamePresenceSettings(false);
        SendHostPropertyChangePacket();
    }
}
// 0x83317D70
void GameManagerHostedGameImpl::SetInviteStatus(GameManagerInviteStatus inviteStatus)
{
    if (mInviteStatus != inviteStatus)
    {
        mInviteStatus = inviteStatus;
        UpdateGamePresenceSettings(false);
        SendHostPropertyChangePacket();
    }
}


/// Encodes the capacity and VoIP setting of each player type (DecodePlayerTypeInfo decodes them).
// 0x83317DD0
void GameManagerHostedGameImpl::EncodePlayerTypeInfo(SystemPacketEncoder &encoder)
{
    int i;
    for (i = 0; i < 2; ++i)
    {
        encoder.EncodeUint16(mPlayerTypeCapacity[i]);
        encoder.EncodeBool(mVoipEnabledForPlayerType[i]);
    }
}
/// Sends HOST_PROPERTY_CHANGE with the game's settings to the players (OnHostPropertyChangeReceived).
// 0x83317E60
void GameManagerHostedGameImpl::SendHostPropertyChangePacket()
{
    // Join via presence counts only while the game is not closed.
    Debug::Instance()->Log("Sending Host Property Change Packet\n");

    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_HOST_PROPERTY_CHANGE);
    encoder.EncodeBool(IsRanked());
    encoder.EncodeBool(IsJoinInProgressEnabled());
    encoder.EncodeBool(IsJoinViaPresenceEnabled() && GetJoinMode() != GAMEMANAGER_JOIN_MODE_CLOSED);
    encoder.EncodeChar(mInviteStatus);
    encoder.EncodeChar(GetJoinMode());
    encoder.EncodeUint16(GetJoinFlags());
    EncodePlayerTypeInfo(encoder);
    encoder.EncodeString(GetGameBrowserGameName());
    BroadcastInternal(encoder, true, true, true);
}

/**
  \brief The theater's enter-game host request: a player wants to join. Unless it is denied at once
         (TryPreemptiveDenyJoinGame) it becomes a player of the game waiting for approval, and the join mode
         decides: allowed, denied, asked of the other players (join queries) or left to the title.
*/


// 0x83318050
void GameManagerHostedGameImpl::HandleEnterGameHostRequest(Transaction *txn)
{
    AllocNamePusher tempMemPusher("GameManagerHostedGameImpl::HandleEnterGameHostRequest");

    TheaterEnterGameHostRequestResult eghr(txn);

    // A player with a reserved seat (ReservePlayerSeats) takes it.

    if (mReservationList != NULL)
    {
        int joiningPlayerRef = eghr.GetPlayerId();
        unsigned int n = mReservationList->erase(joiningPlayerRef);
        if (n > 0)
        {
            Debug::Instance()->Logf(256, "GM: Player %d taking theater reservation.\n", joiningPlayerRef);
        }
    }

    // Full, closed or no room for an observer: the theater hears the denial at once, no player is made.

    if (TryPreemptiveDenyJoinGame(&eghr))
    {


        return;
    }

    // The joining player.
    GameManagerPlayerImpl *player = mPlayerList.PushTail(NULL);
    if (player == NULL)
    {
        FESL_ASSERT(false && "Internal SDK Error while examining player");
        return;
    }

    // Its game and VoIP slots, and the host's record of it.
    player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_REQUESTING_APPROVAL);
    player->Init(this, AssignPlayerSlot(player), AssignVoipSlot(eghr.GetPlayerType(), player), &eghr);
    GameManagerHostedPlayerImpl *hostPlayer = mHostedPlayerList.PushTail(NULL);
    hostPlayer->Init(this, player, eghr.GetTicket());
    player->SetHostedPlayer(hostPlayer);

    // The host's own entry (it creates the game, then enters it): it is the host player.

    if (HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser() != NULL && eghr.GetUserId() == HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId())
    {

        mLocalPlayer = mHostPlayer = player;
        FESL_ASSERT(player->GetPlayerType() != GAME_PLAYER_TYPE_OBSERVER && "Hosting player cannot enter his own game as an observer");
        AllowPlayerEntryInternal(player, true, 0);
        return;
    }

    // An observer counts as joining until it is active (GetPreemptiveDenyReason, MakePlayerActive).

    if (player->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER)
    {
        ++mJoiningObserverCount;
    }

    // The join mode decides.
    switch (mCurrentJoinMode)
    {
        case GAMEMANAGER_JOIN_MODE_OPEN:
        {
            // Anybody.
            AllowPlayerEntryInternal(player, true, 0);

            break;
        }
        case GAMEMANAGER_JOIN_MODE_AUTO:
        {
            // Observers come in when the game takes them (OBSERVERS); they bring no group.

            if (player->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER && (mCurrentJoinFlags & GAMEMANAGER_JOIN_FLAG_OBSERVERS) != 0)
            {
                FESL_VERIFY(eghr.GetGroupSize() == 0);
                AllowPlayerEntryInternal(player, true, 0);
                return;
            }

            // The player and every member of its group must pass the host's join flags (CheckUserIdAllowed).
            bool allow = CheckUserIdAllowed(player->GetUserId());

            if (allow)
            {

                for (unsigned int counter = 0; allow && counter < eghr.GetGroupSize(); ++counter)
                {
                    allow = CheckUserIdAllowed(eghr.GetGroupUserIdByIndex(counter));
                }
            }

            // Otherwise the other players are asked (the EXTENDED_* flags: their friends, recent players,
            if (!allow && (mCurrentJoinFlags & (GAMEMANAGER_JOIN_FLAG_EXTENDED_FRIENDS | GAMEMANAGER_JOIN_FLAG_EXTENDED_RECENT_PLAYERS | GAMEMANAGER_JOIN_FLAG_EXTENDED_CLUB)) != 0)
            {
                // clubs); OnPlayerJoinQueryResultReceived and UpdateJoinQueries collect the answers.
                unsigned int plyrCount = 0;
                GameManagerPlayerImpl *playerFriend = NULL;

                for (int i = 0; i < (int)GetTotalPlayerCount(); ++i)
                {
                    playerFriend = GetPlayerByIndexInternal(i);
                    if (playerFriend == NULL)
                    {
                        Debug::Instance()->Logf(256, "Not as many people to query as we thought: Total:%d i:%d", GetTotalPlayerCount() - 2, i);
                        break;
                    }
                    else
                    // Not ourselves, not the joining player, and only players that got the roster.
                    if ((mLocalPlayer != NULL && playerFriend->GetUserId() == mLocalPlayer->GetUserId()) || playerFriend->GetUserId() == player->GetUserId() || playerFriend->GetPlayerState() < GAMEMANAGER_PLAYER_STATE_ROSTERSENT)
                    {

                        continue;
                    }

                    ++plyrCount;
                    SystemPacketEncoder joinQuery(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_QUERY);
                    joinQuery.EncodeSint64(player->GetUserId());
                    playerFriend->SendToInternal(joinQuery, true, true, true);
                }
                // The answers have a second.
                hostPlayer->SetJoinQueryCount(plyrCount);
                hostPlayer->SetJoinQueryTimeout(Threads::Instance()->GetCurMillis() + 1000);
                return;
            }

            // Allowed, or private.
            AllowPlayerEntryInternal(player, allow, !allow * GAMEMANAGER_ENTRY_FAILURE_PRIVATE);

            break;
        }
        case GAMEMANAGER_JOIN_MODE_CUSTOM:
        {
            // The title decides (OnPlayerRequestedEntry, then AllowPlayerEntry); it gets the user ids of
            // the player's group.

            __int64 *group = NULL;
            if (eghr.GetGroupSize() != 0)
            {
                group = (__int64 *)AllocatorImpl::InternalInstance()->Alloc(eghr.GetGroupSize() * sizeof(__int64), ALLOCATION_TYPE_TEMPORARY_USE);
                for (unsigned int counter = 0; counter < eghr.GetGroupSize(); ++counter)
                {
                    group[counter] = eghr.GetGroupUserIdByIndex(counter);
                }
            }

            Debug::Instance()->Logf(256, "Request from %s id = %i\n", player->GetName(), player->GetPlayerRef());




            GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerRequestedEntry, player->GetName(), player->GetUserId(), player->GetPlayerRef(), eghr.GetRequestAttributes(), (const __int64 *)group, eghr.GetGroupSize(), eghr.GetPlayGroupRef());

            // The listeners had their copy.
            if (group != NULL)
            {
                AllocatorImpl::InternalInstance()->Free(group, ALLOCATION_TYPE_DEFAULT);
            }

            break;
        }
        case GAMEMANAGER_JOIN_MODE_CLOSED:
            AllowPlayerEntryInternal(player, false, GAMEMANAGER_ENTRY_FAILURE_CLOSED);
            break;
        case GAMEMANAGER_JOIN_MODE_WAIT:
        {
            if (player->GetPlayerType() != GAME_PLAYER_TYPE_OBSERVER)
            {
                AllowPlayerEntryInternal(player, false, GAMEMANAGER_ENTRY_FAILURE_WAIT);
            }
            else
            {
                // Observers do not wait.
                AllowPlayerEntryInternal(player, true, 0);
            }
            break;
        }
        default:
        {
            FESL_ASSERT(false && "Unknown or invalid join mode; denying player join");
            AllowPlayerEntryInternal(player, false, GAMEMANAGER_ERR_SYSTEM);
        }
    }
}












/// Denies the theater's join request at once when GetPreemptiveDenyReason has a reason; true when denied.
// 0x83318B00
bool GameManagerHostedGameImpl::TryPreemptiveDenyJoinGame(const TheaterEnterGameHostRequestResult *eghr)
{
    bool playerAlreadyJoining = false;
    int denialReason = GetPreemptiveDenyReason(eghr->GetPlayerType(), eghr->GetName(), eghr->GetPlayerId(), playerAlreadyJoining);
    if (denialReason != 0)
    {
        char buf[512];
        Transaction ft1(buf, sizeof(buf));
        TheaterService *theater = ServiceHubImpl::Instance()->GetTheaterService();
        theater->EnterGameHostResponse(&ft1, GetLobbyRef(), GetGameRef(), false, eghr->GetPlayerId(), denialReason);

        theater->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::EnterGameHostResponseCb, (void *)eghr->GetPlayerId(), DEFAULT_TIMEOUT);
        return true;
    }

    return false;
}












/// Denies a joining player (AllowPlayerEntry) when GetPreemptiveDenyReason has a reason; true when denied.
// 0x83318CD0
bool GameManagerHostedGameImpl::TryPreemptiveDenyJoinGame(GameManagerPlayerImpl *player)
{
    bool playerAlreadyJoining = true;
    int denialReason = GetPreemptiveDenyReason(player->GetPlayerType(), player->GetName(), player->GetPlayerRef(), playerAlreadyJoining);
    if (denialReason != 0)
    {
        AllowPlayerEntryInternal(player, false, denialReason);
        return true;
    }

    return false;
}

/**
  \brief Why a player of the type cannot join now (a GameManagerJoinDeniedReason), or 0: observers need
         observer slots (a joining one already counts itself), participants an open game.
*/


// 0x83318DA0
int GameManagerHostedGameImpl::GetPreemptiveDenyReason(GamePlayerType playerType, const char *playerName, int playerRef, bool playerAlreadyJoining)
{
    if (playerType == GAME_PLAYER_TYPE_OBSERVER)
    {

        int observerCapacity = mPlayerTypeCapacity[GAME_PLAYER_TYPE_OBSERVER];
        if (observerCapacity == 0)
        {

            Debug::Instance()->Logf(256, "Denying observer %s (id = %i) because game doesn't support observers\n", playerName, playerRef);
            return GAMEMANAGER_ENTRY_FAILURE_OBSERVERS_DISABLED;
        }

        // The observers in the game and those joining.
        int totalObserverCount = mPlayerTypeCount[GAME_PLAYER_TYPE_OBSERVER] + mJoiningObserverCount;
        if (playerAlreadyJoining)
            --totalObserverCount;

        int numObserverSlots = observerCapacity - totalObserverCount;
        if (numObserverSlots <= 0)
        {
            FESL_ASSERT(numObserverSlots == 0 && "Internal Error: Negative ObserverCapacity -- check GMGImpl's state...");

            Debug::Instance()->Logf(256, "Denying observer %s (id = %i) because game has no available observer slots\n", playerName, playerRef);
            return GAMEMANAGER_ENTRY_FAILURE_OBSERVERS_FULL;
        }
    }
    else
    {
        // A game in progress takes participants only with join in progress.

        if (IsGameInProgress() && !IsJoinInProgressEnabled())
        {


            Debug::Instance()->Logf(256, "Denying participant %s (id = %i) because game is closed\n", playerName, playerRef);
            return GAMEMANAGER_ENTRY_FAILURE_CLOSED;
        }
    }

    return 0;
}

/**
  \brief The title's answer to OnPlayerRequestedEntry (custom join mode): lets the joining player of the
         ref in, or denies it for the reason; the join may still be denied for want of room.
*/

// 0x83318FC8
void GameManagerHostedGameImpl::AllowPlayerEntry(int ref, bool allow, int reason)
{
    // The player may have left meanwhile.

    GameManagerPlayerImpl *player = GetPlayerByRefInternal(ref);

    if (player == NULL)

        return;

    // The game may have filled up (or closed) while the title decided.


    if (TryPreemptiveDenyJoinGame(player))

        return;


    AllowPlayerEntryInternal(player, allow, reason);
}


/// Gives the theater the host's answer to a join request: allowed players wait for their hello, denied ones go.
// 0x83319058
void GameManagerHostedGameImpl::AllowPlayerEntryInternal(GameManagerPlayerImpl *player, bool allow, int reason)
{
    if (player == NULL)

        return;

    // Only once per player.
    FESL_ASSERT(player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_REQUESTING_APPROVAL);

    char buf[512];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->EnterGameHostResponse(&ft1, GetLobbyRef(), GetGameRef(), allow, player->GetPlayerRef(), reason);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::EnterGameHostResponseCb, (void *)player->GetPlayerRef(), DEFAULT_TIMEOUT);

    if (allow)
    {
        player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_APPROVED);
    }
    else
    {
        RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_DISCONNECTED, false);
    }
}
/// The theater's answer to our answer (player: the joining player's ref): we connect to an allowed player.
// 0x83319298
void GameManagerHostedGameImpl::EnterGameHostResponseCb(Transaction *txn, void *player)
{
    int pr = (int)player;
    if (!txn->IsInError())
    {
        // The player connects to us as well (its hello follows).
        GameManagerPlayerImpl *joinPlayer = GetPlayerByRefInternal(pr);
        if (joinPlayer != NULL && !joinPlayer->IsLocalPlayer())
        {


            joinPlayer->EstablishPeerLink(true);
        }
    }

}

// 0x83319340
void GameManagerHostedGameImpl::OnHelloReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf)
{
    if (CheckDecodingError(true, player, buf)) return;

    Debug::Instance()->Logf(256, "GM: Received hello for player %i.\n", player->GetPlayerRef());

    // A joining player's HELLO (SendHelloMessage): protocol version and entry ticket.
    short version;
    buf.DecodeSint16(version);
    if (version != GAMEMANAGER_PROTOCOL_VERSION)
    {
        Debug::Instance()->Logf(256, "GM: GameManager Protocol Version for player %i does not match!\n", player->GetPlayerRef());
    }

    char ticket[128];

    buf.DecodeString(ticket, sizeof(ticket));

    if (CheckDecodingError(true, player, buf)) return;

    // The host learns its own address as the players see it from the first link.
    if (mLocalPlayer != NULL && mLocalPlayer->GetPeerAddress() == NULL)
    {
        mLocalPlayer->CreatePeerAddress(player->GetPeerLink()->GetLocalAddress());
    }

    if (!IsMigrating())
    {
        // A new player: approved by the theater (AllowPlayerEntryInternal) and with the ticket the
        // theater gave it.


        if (player->GetPlayerState() != GAMEMANAGER_PLAYER_STATE_APPROVED)
        {
            Debug::Instance()->Logf(256, "GM: Player %i dropped, not approved!.\n", player->GetPlayerRef());
            RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_KICKED, false);
            return;
        }


        if (strcmp(ticket, player->GetHostedPlayerInternal()->GetTicket()) != 0)
        {
            Debug::Instance()->Logf(256, "GM: Player %i dropped, ticket mismatch!.\n", player->GetPlayerRef());
            RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_KICKED, false);
            return;
        }

        player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_PENDING_ACTIVE);

        // The theater hears the player entered; PlayerEnteredCb sends the roster.
        char txnbuf[512];
        Transaction ft1(txnbuf, sizeof(txnbuf));

        ServiceHubImpl::Instance()->GetTheaterService()->PlayerEntered(&ft1, GetLobbyRef(), GetGameRef(), player->GetPlayerRef(), NULL, 0);

        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::PlayerEnteredCb, NULL, DEFAULT_TIMEOUT);
    }
    else
    {
        // A player of the game rejoining the new host (host migration) gets the roster at once.
        player->AddPlayerToRecentPlayers();
        SendRosterToPlayer(player);
    }
}
// 0x83319770
void GameManagerHostedGameImpl::PlayerEnteredCb(Transaction *res, void *)
{
    TheaterPlayerEnteredResult per(res);

    if (!res->IsInError())
    {
        // The player is in the theater's game: it gets the roster (OnRosterAckReceived follows).
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(per.GetPlayerId());
        if (player != NULL)
        {
            player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_PREROSTER);
            player->AddPlayerToRecentPlayers();
            SendRosterToPlayer(player);
        }
    }



    else
    {
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(per.GetPlayerId());

        if (player != NULL && player != mLocalPlayer)
        {
            // The theater refused: the player goes.

            RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_CONNECTION_LOST, false);


            Debug::Instance()->Logf(256, "GM: Error (%i) on activation, removing player %i\n", res->GetErrorCode(), per.GetPlayerId());
        }
    }


}

// 0x833198D8
void GameManagerHostedGameImpl::SendRosterToPlayer(GameManagerPlayerImpl *player)
{
    // HOST_HELLO and the roster for player: the player itself and every player joining or in the game.

    int rosterLength = 0;
    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *playerElem = mPlayerList.GetNext(pos);


        if (playerElem == player || playerElem->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINING || playerElem->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
        {
            ++rosterLength;
        }
    }

    // HOST_HELLO, in the order OnHostHelloReceived decodes it.
    SystemPacketEncoder hello(GAMEMANAGER_PACKET_TYPE_HOST_HELLO);
    hello.EncodeSint16(GAMEMANAGER_PROTOCOL_VERSION);
    hello.EncodeString(mGameName);
    hello.EncodeSint16(mQueueLength);
    hello.EncodeChar(mNetworkType);
    hello.EncodeChar(mVoipType);

    // Join mode and flags, the game's state and settings.
    hello.EncodeChar(GetJoinMode());
    hello.EncodeUint16(GetJoinFlags());
    hello.EncodeBool(IsGameInProgress());
    hello.EncodeBool(IsRanked());
    hello.EncodeBool(IsJoinInProgressEnabled());
    hello.EncodeBool(IsJoinViaPresenceEnabled());
    hello.EncodeChar(mInviteStatus);
    hello.EncodeBool(IsHostMigrationEnabled());

    EncodePlayerTypeInfo(hello);

    // The session's nonce (arbitration).

    hello.EncodeUint64(mXb360Session.GetNonce());

    // The roster size, and the host player (no host player for a dedicated server).



    hello.EncodeUint16(rosterLength);


    GameManagerPlayer *hostPlayer = GameManagerGameImpl::GetHostPlayer();
    hello.EncodeBool(hostPlayer != NULL);
    if (hostPlayer != NULL)
    {
        hello.EncodeObject(*static_cast<GameManagerPlayerImpl *>(hostPlayer));
    }

    player->SendToInternal(hello, true, true, true);

    // The other players, one packet each (not the host player: it came with the hello).
    pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        SystemPacketEncoder rosterElem(GAMEMANAGER_PACKET_TYPE_HOST_ROSTER_ELEM);
        GameManagerPlayerImpl *playerElem = mPlayerList.GetNext(pos);



        if (playerElem != mHostPlayer && (playerElem == player || playerElem->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINING || playerElem->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED))
        {

            rosterElem.EncodeObject(*playerElem);
            player->SendToInternal(rosterElem, true, true, true);
        }
    }

    Debug::Instance()->Logf(256, "GM: Sent roster to player %i (%i elements)\n", player->GetPlayerRef(), rosterLength);
    player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_ROSTERSENT);


}
// 0x83319D28
void GameManagerHostedGameImpl::OnRosterAckReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Logf(256, "GM: Received roster ack from player %i.\n", fromPlayer->GetPlayerRef());

    if (!IsPeerToPeer())
    {
        MakePlayerActive(fromPlayer);
    }
    else
    {
        fromPlayer->SetPlayerState(GAMEMANAGER_PLAYER_STATE_JOINING);
    }

    // The others hear of the new player (PLAYER_JOIN).
    PlayerSystemPacketEncoder joinEncoder(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN, fromPlayer->GetPlayerRef());
    joinEncoder.EncodeObject(*fromPlayer);
    BroadcastInternal(joinEncoder, true, true, true);
    Debug::Instance()->Logf(256, "GM: Sent join announcement for player %i.\n", fromPlayer->GetPlayerRef());

    if (IsPeerToPeer())
    {
        // The player joins once it is connected to every other player (UpdateJoiningPlayers, as the
        // connection changes come in).


        UpdateJoiningPlayers();
    }
    else
    {
        // Client/server: joined now. The title's data for the game goes with the JOIN_COMPLETE.


        PlayerSystemPacketEncoder joincomplete(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_COMPLETE, fromPlayer->GetPlayerRef());
        if (mDataExtender != NULL)
            mDataExtender->EncodeExtraGameData(joincomplete);
        fromPlayer->SendToInternal(joincomplete, true, true, true);

        // Its voice.
        if (mVoipManager != NULL && IsVoipEnabledForPlayerType(fromPlayer->GetPlayerType()))
        {
            mVoipManager->AddVoIPPlayer(fromPlayer->GetPlayerRef());
        }

        // The listeners hear of players once the game is active.
        if (IsActive())
        {

            GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerJoin, static_cast<GameManagerPlayer *>(fromPlayer));
        }
    }
}
/// A player's answer to a join query (HandleEnterGameHostRequest): the first yes lets the user in, all noes deny it.
// 0x8331A058
void GameManagerHostedGameImpl::OnPlayerJoinQueryResultReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    // The joining user's id and the answer.
    __int64 id = 0;
    buf.DecodeSint64(id);
    bool allow = false;
    buf.DecodeBool(allow);

    GameManagerPlayerImpl *pPlayer = GetPlayerByUserInternal(id);
    GameManagerHostedPlayerImpl *pHostedPlayer = NULL;
    if (pPlayer != NULL)
    {
        pHostedPlayer = pPlayer->GetHostedPlayerInternal();
        pHostedPlayer->SetJoinQueryCount(pHostedPlayer->GetJoinQueryCount() - 1);
    }
    else
    {
        Debug::Instance()->Logf(256, "OnPlayerJoinQueryResultReceived, user id '%d' is invalid. From UID:%d\n", id, fromPlayer->GetUserId());
        return;
    }

    if (pHostedPlayer->GetJoinQueryCount() < 0)
    {
        // UpdateJoinQueries gave up on the answers.
        Debug::Instance()->Logf(256, "OnPlayerJoinQueryResultReceived, but the query already timed out. From UID:%d\n", fromPlayer->GetUserId());
    }
    else if (allow)
    {
        // Somebody knows the user: in.
        pHostedPlayer->SetJoinQueryTimeout(0);
        pHostedPlayer->SetJoinQueryCount(0);
        AllowPlayerEntry(pHostedPlayer->GetPlayerRef(), true, 0);
    }
    else if (pHostedPlayer->GetJoinQueryCount() == 0)
    {
        // Nobody did.
        pHostedPlayer->SetJoinQueryTimeout(0);
        AllowPlayerEntry(pHostedPlayer->GetPlayerRef(), false, GAMEMANAGER_ENTRY_FAILURE_PRIVATE);
    }
}
/// A player's PLAYER_CONNECTION_ESTABLISHED / _LOST about its link to the player of the ref (UpdateJoiningPlayers).
// 0x8331A2E0
void GameManagerHostedGameImpl::OnConnectionChangeReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf)
{
    int pr;
    buf.DecodeSint32(pr);

    if (CheckDecodingError(true, player, buf)) return;

    GameManagerPlayerImpl *fromImpl = player;
    GameManagerPlayerImpl *toImpl = GetPlayerByRefInternal(pr);
    if (toImpl != NULL)
    {
        GameManagerHostedPlayerImpl *hostedPlayer = static_cast<GameManagerHostedPlayerImpl *>(toImpl->GetHostedPlayer());

        if (type == GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_ESTABLISHED)
        {
            hostedPlayer->HandleConnectionEstablished(fromImpl);


            Debug::Instance()->Logf(256, "GM: Connection established from %i to %i.\n", fromImpl->GetPlayerRef(), toImpl->GetPlayerRef());
        }
        else
        {
            hostedPlayer->HandleConnectionLost(fromImpl);


            Debug::Instance()->Logf(256, "GM: Connection lost from %i to %i.\n", fromImpl->GetPlayerRef(), toImpl->GetPlayerRef());
        }

        // A joining player may be connected to everybody now (or have failed).

        UpdateJoiningPlayers();
    }
    else
    {
        // The player is gone already.
        Debug::Instance()->Log("GM: OnConnectionChangeReceived: Already booted player.\n");
    }
}

/**
  \brief The joining players of a peer to peer game: one connected to every other player joins (active, the
         others hear PLAYER_JOIN_MESH_ESTABLISHED, it gets JOIN_COMPLETE), one that cannot connect is removed.
*/


// 0x8331A4E8
void GameManagerHostedGameImpl::UpdateJoiningPlayers()
{
    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
        GameManagerHostedPlayerImpl *hostedPlayer = player->GetHostedPlayerInternal();

        if (player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINING)
        {
            int ready = IsMeshReady(hostedPlayer);

            if (ready == 1)
            {
                // Joined.
                MakePlayerActive(player);


                UpdateTheaterPlayerTypeInfo();

                // The others can talk to it now.

                PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_MESH_ESTABLISHED, player->GetPlayerRef());
                BroadcastInternal(encoder, true, true, true);
                Debug::Instance()->Logf(256, "GM: Sent join mesh announcement for player %i.\n", player->GetPlayerRef());

                // The player itself, with the title's data for the game.
                PlayerSystemPacketEncoder joincomplete(GAMEMANAGER_PACKET_TYPE_PLAYER_JOIN_COMPLETE, player->GetPlayerRef());
                if (mDataExtender != NULL)
                    mDataExtender->EncodeExtraGameData(joincomplete);
                player->SendToInternal(joincomplete, true, true, true);

                // Its voice.
                if (mVoipManager != NULL && IsVoipEnabledForPlayerType(player->GetPlayerType()))
                {
                    mVoipManager->AddVoIPPlayer(player->GetPlayerRef());
                }

                // The listeners hear of players once the game is active.
                if (IsActive())
                {

                    GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerJoin, static_cast<GameManagerPlayer *>(player));
                }
            }
            else if (ready == -1)
            {
                // A required connection failed.
                RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_CONNECTION_LOST, true);
            }
        }

    }
}

/**
  \brief Whether a joining player is connected to every other player (1), cannot be (-1: a required peer
         to peer link failed) or not yet (0); between two players the one with the lower ref reports.
*/



// 0x8331A7C0
int GameManagerHostedGameImpl::IsMeshReady(GameManagerHostedPlayerImpl *player)
{
    int result = 1;
    int pr = player->GetPlayerRef();
    GameManagerHostedPlayerImpl *hostPlayer = mHostPlayer != NULL ? mHostPlayer->GetHostedPlayerInternal() : NULL;
    void *pos = mHostedPlayerList.GetHeadPos();
    while (result == 1 && pos != NULL)
    {
        GameManagerHostedPlayerImpl *test = mHostedPlayerList.GetNext(pos);

        // Every other player (the host is connected to everybody), the player's view and the other's.

        if (test != player && test != hostPlayer && test->GetPlayerRef() < player->GetPlayerRef())
        {
            GameManagerConnectionState testState = test->GetConnectionState(pr);
            GameManagerConnectionState playerState = player->GetConnectionState(test->GetPlayerRef());

            // Connected both ways.

            if (testState == GAMEMANAGER_CONNECTION_STATE_CONNECTED && playerState == GAMEMANAGER_CONNECTION_STATE_CONNECTED)
            {

                result = 1;
            }

            else
            if (testState == GAMEMANAGER_CONNECTION_STATE_DISCONNECTED || playerState == GAMEMANAGER_CONNECTION_STATE_DISCONNECTED)
            {
                if (mNetworkType == GAMEMANAGER_PEER_PEER_REQUIRED)
                {
                    // Every link is required.
                    result = -1;
                }
                else
                {
                    // A partial mesh relays through the host.
                    result = 1;
                }
            }
            else
            {
                // Still connecting.
                result = 0;
            }
        }
    }

    return result;
}
// 0x8331A988
void GameManagerHostedGameImpl::UpdateJoinQueries(unsigned long curMillis)
{
    for (int i = 0; i < mHostedPlayerList.GetSize(); ++i)
    {
        GameManagerHostedPlayerImpl *hostPlayer = mHostedPlayerList.Get(i);
        unsigned long timeout = hostPlayer->GetJoinQueryTimeout();
        if (timeout != 0 && curMillis >= timeout)
        {

            hostPlayer->SetJoinQueryCount(0);
            hostPlayer->SetJoinQueryTimeout(0);
            AllowPlayerEntry(hostPlayer->GetPlayerRef(), false, GAMEMANAGER_ENTRY_FAILURE_PRIVATE);
        }
    }
}






/// A player's GOODBYE (it leaves the game): removed, the others hear it.
// 0x8331AAA8
void GameManagerHostedGameImpl::OnGoodbyeReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf)
{

    Debug::Instance()->Logf(256, "GM: Goodbye received from player %i\n", player->GetPlayerRef());


    RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_DISCONNECTED, true);
}
// 0x8331AB40
void GameManagerHostedGameImpl::HandlePlayerKick(Transaction *txn)
{
    // The theater's kick of a player (the host's own: we are disconnected).

    TheaterRemovePlayerResult per(txn);
    if (per.GetPlayerId() == mLocalPlayerRef)
    {
        FakeLocalDisconnectPacket();
    }
    else
    {
        GameManagerPlayerImpl *player = GetPlayerByRefInternal(per.GetPlayerId());
        if (player != NULL)
        {
            RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_DISCONNECTED, true);
        }
    }
}
// 0x8331AC00
void GameManagerHostedGameImpl::RemovePlayerFromGame(GameManagerPlayerImpl *player, int reason, bool broadcastRemoval)
{
    int pr = player->GetPlayerRef();

    // The others hear it (PLAYER_LEFT; the player itself unreliably) once it was joining.
    if (player->GetPlayerState() >= GAMEMANAGER_PLAYER_STATE_JOINING && broadcastRemoval)
    {
        PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_LEFT, pr);
        encoder.EncodeChar(reason);
        BroadcastInternalReliable(encoder, true, player, true);
        Debug::Instance()->Logf(256, "GM: Sent leave announcement for player %i.\n", pr);
    }

    // Out of the Xbox 360 session (no answer is waited for).
    unsigned __int64 xuid;


    player->GetUser()->GetXuid(&xuid);
    Functor1<int> cb;
    mXb360Session.RemovePlayer(cb, &xuid);

    // Out of the player lists and slots; the objects are destroyed below.

    mHostedPlayerList.Remove(player->GetHostedPlayerInternal(), false);
    mPlayerList.Remove(player, false);
    mActiveList.Remove(player, true);
    mPlayerSlotList[player->GetSlotId()] = NULL;

    if (player->GetVoipSlotId() > -1)
    {
        // Its voice.
        CleanupPlayerVoip(player);

        if (mVoipManager != NULL && IsVoipEnabledForPlayerType(player->GetPlayerType()))
        {
            mVoipManager->RemoveVoIPPlayer(pr);
        }
    }

    // A joined player was counted (MakePlayerActive), a joining observer counted as joining.


    if (player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
    {

        DecrementPlayerTypeCount(player->GetPlayerType());
        UpdateTheaterPlayerTypeInfo();
    }
    else
    {

        if (player->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER)
        {
            if (mJoiningObserverCount > 0)
                --mJoiningObserverCount;
        }
    }

    // The listeners heard of joined players only.

    if (IsActive() && player->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
    {

        GetDispatcher()->Dispatch(&GameManagerListener::OnPlayerLeave, static_cast<GameManagerPlayer *>(player), reason);
    }

    // The objects stay in the lists' storage: destroyed in place.
    if (player->GetHostedPlayerInternal() != NULL)
    {
        player->GetHostedPlayerInternal()->~GameManagerHostedPlayerImpl();
    }

    player->~GameManagerPlayerImpl();

    if (player == mLocalPlayer)
        mLocalPlayer = NULL;
    if (player == mHostPlayer)
        mHostPlayer = NULL;

    // The theater hears the player left.
    char buf[512];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->PlayerExited(&ft1, GetLobbyRef(), GetGameRef(), pr);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);

    // A joining player may not need it any more.
    UpdateJoiningPlayers();
}






/// Starts the game: players that did not finish joining are removed (unless join in progress is on); a ranked
/// game registers its players for arbitration first (START_GAME_REQUEST), then DoXb360SessionStart.
// 0x8331B0C8
void GameManagerHostedGameImpl::StartGame()
{
    if (mInProgress)
    {
        Debug::Instance()->Log("GM: GameManagerHostedGame::StartGame() ignored; game is already in progress...\n");
        FESL_ASSERT(mInProgress == false && "Error: trying to start a game that's already in progress.");
        return;
    }
    mInProgress = true;
    Debug::Instance()->Log("GM: GameManagerHostedGame::StartGame() game starting...\n");

    if (!mJoinInProgress)
    {
        // Nobody joins a started game.
        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);


            if (player->GetPlayerState() != GAMEMANAGER_PLAYER_STATE_JOINED)
            {

                RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_KICKED, true);
            }
        }

        // The theater closes the game (GetTheaterJoinMode).
        UpdateTheaterJoinMode();
    }

    // A ranked game is arbitrated: every player registers (OnStartGameRequestReceived), the host counts
    // the START_GAME_READY answers (OnStartGameReadyReceived, CheckRegisteredUserCount), then registers
    // itself and starts (SessionRegisterCb).




















    if (mRanked)
    {
        // The host player counts as registered; the time the players have starts now.




        mRegisterCount = mHostPlayer != NULL;
        SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_START_GAME_REQUEST);
        BroadcastInternal(encoder, true, true, true);


        mRegisterStartTime = Threads::Instance()->GetCurMillis();
    }
    else
    {
        DoXb360SessionStart();
    }

}
// 0x8331B2F8
void GameManagerHostedGameImpl::OnStartGameReadyReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    // CheckRegisteredUserCount waits for all of them.
    ++mRegisterCount;



}
// 0x8331B338
void GameManagerHostedGameImpl::CheckRegisteredUserCount(unsigned long curMillis)
{
    // Every player registered (or ten seconds passed): the host registers itself; SessionRegisterCb
    // drops the players the arbitration does not have.

    if (mRegisterCount >= GetPlayerCount() || mRegisterStartTime + 10000 < curMillis)
    {
        // Done waiting.
        mRegisterStartTime = 0;
        mRegisterCount = 0;

        Functor1<int> cb;
        MakeFunctor(cb, this, &GameManagerHostedGameImpl::SessionRegisterCb);
        mXb360Session.ArbitrationRegister(cb);
    }

}
// 0x8331B428
void GameManagerHostedGameImpl::SessionRegisterCb(int err)
{
    // The arbitration registration of the host: players it does not list are removed, then the game starts.
    if (err == ERR_OK)
    {
        // The registrants and their users.
        const XSESSION_REGISTRATION_RESULTS *results = mXb360Session.GetRegistrationResults();


        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);

            // Is the player's user one of the registrants' users?
            bool found = false;
            for (unsigned int counter = 0; !found && counter < results->wNumRegistrants; ++counter)
            {
                for (unsigned int userCounter = 0;
                     !found && userCounter < results->rgRegistrants[counter].bNumUsers;
                     ++userCounter)
                {
                    unsigned __int64 xuid;
                    player->GetUser()->GetXuid(&xuid);
                    found = xuid == results->rgRegistrants[counter].rgUsers[userCounter];
                }
            }

            if (!found)
            {
                // Not arbitrated: out of the ranked game.
                RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_ARBITRATION_FAILED, true);
            }
        }

        DoXb360SessionStart();
    }
    else
    {
        // The game does not start.
        mInProgress = false;
        UpdateGamePresenceSettings(false);

        // StartGame closed it (without join in progress): open it again.
        if (!mJoinInProgress)
        {
            UpdateTheaterJoinMode();
        }

        if (!IsMigrating())
        {
            // The listeners hear the start failed.
            GetDispatcher()->Dispatch(&GameManagerListener::OnGameStart, mGameManager->TranslateErrorCode(GAMEMANAGER_ERR_ARBITRATION_FAILED));
        }
        else
        {
            GameManagerGameImpl::LeaveGame();
        }
    }



}
// 0x8331B6C0
void GameManagerHostedGameImpl::DoXb360SessionStart()
{
    // The game is in progress from now on.
    mInProgress = true;
    UpdateGamePresenceSettings(false);

    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_START_GAME);
    BroadcastInternal(encoder, true, true, true);

    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerHostedGameImpl::SessionStartCb);
    mXb360Session.StartSession(cb);

}
// 0x8331B7A8
void GameManagerHostedGameImpl::SessionStartCb(int err)
{
    FESL_VERIFY(err == ERR_OK);
    if (!IsMigrating())
    {
        // Started.
        GetDispatcher()->Dispatch(&GameManagerListener::OnGameStart, mGameManager->TranslateErrorCode(ERR_OK));
    }
    else
    {
        FinishHostMigration();
    }
}
/// Ends the game: END_GAME to the players, the theater opens it again, and the Xbox 360 session ends (SessionEndCb).
// 0x8331B8A8
void GameManagerHostedGameImpl::EndGame()
{
    if (!mInProgress)
    {
        Debug::Instance()->Log("GM: GameManagerHostedGame::EndGame() ignored; game is not in progress...\n");
        FESL_ASSERT(mInProgress == true && "Error: trying to end a game that's not in progress.");
        return;
    }
    mInProgress = false;
    Debug::Instance()->Log("GM: GameManagerHostedGame::EndGame() game ending...\n");
    UpdateGamePresenceSettings(false);

    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_END_GAME);
    BroadcastInternal(encoder, true, true, true);

    // StartGame closed it (without join in progress).
    if (!mJoinInProgress)
    {
        UpdateTheaterJoinMode();
    }

    // SessionEndCb tells the listeners.



    Functor1<int> cb;
    MakeFunctor(cb, this, &GameManagerHostedGameImpl::SessionEndCb);
    mXb360Session.EndSession(cb);

}
// 0x8331BA70
void GameManagerHostedGameImpl::SessionEndCb(int err)
{
    FESL_VERIFY(err == ERR_OK);
    GetDispatcher()->Dispatch(&GameManagerListener::OnGameEnd);
}

/**
  \brief Publishes what changed to the theater, as one bracketed update: the basic attributes and the name,
         the detailed attributes, and the players' own data (GameManagerHostedPlayerImpl::Update).
*/




// 0x8331BB18
void GameManagerHostedGameImpl::PublishGameBrowserInfo()
{
    // Anything to publish?
    bool doUpdate = mBasicAttributeMap->IsModified() || mDetailedAttributeMap->IsModified() || mGameNameDirty;

    if (!doUpdate)
    {
        // A player's data.
        void *pos = mHostedPlayerList.GetHeadPos();
        while (!doUpdate && pos != NULL)
        {
            GameManagerHostedPlayerImpl *hp = mHostedPlayerList.GetNext(pos);
            doUpdate = hp->IsUpdateRequired();
        }
    }


    if (doUpdate)
    {
        char buf[4096];
        Transaction ft(buf, sizeof(buf));

        ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft, GetLobbyRef(), GetGameRef(), true);
        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft);

        // The name and the modified basic attributes.
        if (mBasicAttributeMap->IsModified() || mGameNameDirty)
        {

            StringMapAttributeMapBase *copyMap = StringMapAttributeMapBase::Create(mBasicAttributeMap, true);


            ServiceHubImpl::Instance()->GetTheaterService()->UpdateGameData(&ft, GetLobbyRef(), GetGameRef(), mGameName, copyMap, GetTheaterJoinMode(), NULL);
            ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft);

            delete copyMap;
        }

        // The modified detailed attributes.
        if (mDetailedAttributeMap->IsModified())
        {

            StringMapAttributeMapBase *copyMap = StringMapAttributeMapBase::Create(mDetailedAttributeMap, true);

            ServiceHubImpl::Instance()->GetTheaterService()->UpdateGameDetails(&ft, GetLobbyRef(), GetGameRef(), copyMap);
            ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft);

            delete copyMap;
        }

        // Published.
        mBasicAttributeMap->ClearModifiedFlags();
        mDetailedAttributeMap->ClearModifiedFlags();

        // The players' data.

        void *pos = mHostedPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerHostedPlayerImpl *hp = mHostedPlayerList.GetNext(pos);



            hp->Update(ServiceHubImpl::Instance()->GetTheaterService(), static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()), &ft);
        }


        ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft, GetLobbyRef(), GetGameRef(), false);
        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft);
        mGameNameDirty = false;
    }
}






/// Removes the game from the theater; RemoveGameCb destroys it.
// 0x8331C1C8
void GameManagerHostedGameImpl::DestroyGame()
{
    char buf[512];
    Transaction ft1(buf, sizeof(buf));
    ServiceHubImpl::Instance()->GetTheaterService()->RemoveGame(&ft1, GetLobbyRef(), GetGameRef());

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::RemoveGameCb, NULL, DEFAULT_TIMEOUT);
}
// 0x8331C328
void GameManagerHostedGameImpl::RemoveGameCb(Transaction *txn, void *)
{
    // Whatever the theater answered.
    SetDestroyFlag(DESTROY, 0, 0);
}






/// The host leaves its game, handing it to the player of newHostPlayerRef (HostTransferLeaveGame).
// 0x8331C368
void GameManagerHostedGameImpl::LeaveGame(int newHostPlayerRef)
{
    // No player of the ref: the theater chooses the new host.

    HostTransferLeaveGame(GetPlayerByRef(newHostPlayerRef));
}

/**
  \brief A player's PLAYER_RELAY_REQUEST: game data for a player it has no link to; the host passes it on as
         PLAYER_RELAY_MESSAGE from the sending player.
*/



// 0x8331C3C0
void GameManagerHostedGameImpl::OnRelayRequestReceived(int type, GameManagerPlayerImpl *player, const DecodingBuffer &buf)
{
    // The player the data goes to.
    int pr;
    buf.DecodeSint32(pr);

    if (CheckDecodingError(true, player, buf)) return;

    GameManagerPlayerImpl *toPlayer = GetPlayerByRefInternal(pr);
    if (toPlayer != NULL)
    {
        // From the sending player.

        PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_RELAY_MESSAGE, player->GetPlayerRef());

        char data[GAMEMANAGER_DATA_PACKET_SIZE_MAX];
        unsigned int dataSize;
        buf.DecodeBinaryExtent(data, dataSize, sizeof(data));

        if (CheckDecodingError(true, player, buf)) return;

        encoder.EncodeBinaryExtent(data, dataSize);
        toPlayer->SendToInternal(encoder, true, true, true);
    }
}





/// Has the theater hold seats in the game for the players for seconds; OnReserveSeats answers.
// 0x8331C518
void GameManagerHostedGameImpl::ReservePlayerSeats(const __int64 players[], unsigned int playerCount, int seconds)
{
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->ReservePlayers(&ft1, GetLobbyRef(), GetGameRef(), players, playerCount, THEATER_ACTION_HOLD, seconds);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::OnReserveSeats, NULL, DEFAULT_TIMEOUT);
}
// 0x8331C6A0
void GameManagerHostedGameImpl::OnReserveSeats(Transaction *res, void *)
{
    // ReservePlayerSeats is done.
    GetDispatcher()->Dispatch(&GameManagerListener::OnReserveSeatsComplete, mGameManager->TranslateErrorCode(res->GetErrorCode()));
}
// 0x8331C718
void GameManagerHostedGameImpl::ClearSeatReservations()
{
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->ReservePlayers(&ft1, GetLobbyRef(), GetGameRef(), NULL, 0, THEATER_ACTION_RELEASE_ALL, 0);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::OnClearSeats, NULL, DEFAULT_TIMEOUT);
}
// 0x8331C888
void GameManagerHostedGameImpl::OnClearSeats(Transaction *res, void *)
{
    // ClearSeatReservations is done.
    GetDispatcher()->Dispatch(&GameManagerListener::OnClearReservationsComplete, mGameManager->TranslateErrorCode(res->GetErrorCode()));
}





/// The theater's reclaim notice: the listeners hear OnGameReclaim.
// 0x8331C900
void GameManagerHostedGameImpl::HandleReclaimGame(Transaction *txn)
{
    GetDispatcher()->Dispatch(&GameManagerListener::OnGameReclaim);
}
// 0x8331C948
void GameManagerHostedGameImpl::HandleResetGame(Transaction *txn)
{
    AllocNamePusher tempMemPusher("GameManagerHostedGameImpl::HandleResetGame");

    // The theater resets the game for a new set of players: the reservations go to the theater first;
    // the notice is copied (transaction and buffer in one block) for OnSetReservedSeats, which frees it.
    Transaction *t = (Transaction *)AllocatorImpl::InternalInstance()->Alloc(txn->GetSize() + sizeof(Transaction), ALLOCATION_TYPE_TEMPORARY_USE);
    memset(t, 0, sizeof(Transaction));
    *t = *txn;

    // The buffer behind the transaction.
    char *buffer = (char *)(t + 1);
    txn->GetCopyOfBuffer(buffer, txn->GetSize());
    t->SetBuffer(buffer);

    // Hold the reserved seats for the title's reservation timeout.
    TheaterGameResetResult result(txn);
    int timeout = static_cast<ServiceHubImpl *>(HubSingle::Instance())->GetTitleParameters()->GetGameManagerParams()->GetGameReservationTimeoutSecs();
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    ServiceHubImpl::Instance()->GetTheaterService()->ReservePlayers(&ft1, GetLobbyRef(), GetGameRef(), result.GetReservations(), result.GetReservationCount(), THEATER_ACTION_HOLD, timeout);

    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1, this, &GameManagerHostedGameImpl::OnSetReservedSeats, t, DEFAULT_TIMEOUT);
}
// 0x8331CBC8
void GameManagerHostedGameImpl::OnSetReservedSeats(Transaction *res, void *txn)
{
    // txn: the copy of the reset notice (HandleResetGame).
    TheaterGameResetResult result((Transaction *)txn);

    // The reset game has the theater's number of participant seats, no observers and no players yet.

    SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, result.GetMaxPlayerCount());
    SetPlayerTypeCapacity(GAME_PLAYER_TYPE_OBSERVER, 0);
    for (int i = 0; i < 2; ++i)
    {
        mPlayerTypeCount[i] = 0;
    }

    Utilities::StringCopy(mResetTicket, sizeof(mResetTicket), result.GetResetTicket());

    // The title sets the game up again; GameResetComplete finishes the reset.

    GetDispatcher()->Dispatch(&GameManagerListener::OnGameReset, result.GetAttributes(), result.GetReservations(), result.GetReservationCount(), result.GetResetTicket(), (int)result.GetMaxPlayerCount());

    // The copy (the transaction is not destructed).
    AllocatorImpl::InternalInstance()->Free(txn, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x8331CD60
void GameManagerHostedGameImpl::GameResetComplete()
{
    char buf[1024];
    Transaction ft1(buf, sizeof(buf));

    UpdateTheaterPlayerTypeInfo();

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, mLobbyRef, mGameRef, true);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);

    // The reset ticket tells the theater the reset is complete.
    ServiceHubImpl::Instance()->GetTheaterService()->UpdateGameData(&ft1, mLobbyRef, mGameRef, NULL, NULL, GetTheaterJoinMode(), mResetTicket);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft1);

    ServiceHubImpl::Instance()->GetTheaterService()->UpdateBracket(&ft1, mLobbyRef, mGameRef, false);
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&ft1);

}

/**
  \brief Hands the host role to targetPlayer (a participant) while the game goes on; keepHostAlive keeps this
         console in the game. TransferHostCb gets the theater's answer; errors come back through it as well.
*/







// 0x8331D000
void GameManagerHostedGameImpl::TransferHost(GameManagerPlayer *targetPlayer, bool keepHostAlive)
{
    TheaterService *theaterService = ServiceHubImpl::Instance()->GetTheaterService();
    if (!IsHostMigrationEnabled())
    {
        FESL_ASSERT(false && "Attempt to transfer host when host migration not enabled.");
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(theaterService->GetTransactor());

        transactorImpl->QueueError(GAMEMANAGER_ERR_HOST_MIGRATION_DISABLED, this, &GameManagerHostedGameImpl::TransferHostCb, NULL);
        return;
    }
    // Observers cannot host.
    if (targetPlayer->GetPlayerType() != GAME_PLAYER_TYPE_PARTICIPANT)
    {
        FESL_ASSERT(false && "Attempt to transfer host to a non-participant.");
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(theaterService->GetTransactor());

        transactorImpl->QueueError(GAMEMANAGER_ERR_PLAYER_NOT_ELIGIBLE_TO_HOST, this, &GameManagerHostedGameImpl::TransferHostCb, NULL);
        return;
    }

    SetGameState(GAMEMANAGER_GAME_STATE_MIGRATING_INIT);

    // The theater starts the host migration (the host transfer notices follow).
    char buf[256];
    Transaction txn(buf, sizeof(buf));
    theaterService->TransferHost(&txn, GetLobbyRef(), GetGameRef(), targetPlayer->GetPlayerRef(), keepHostAlive);
    theaterService->GetTransactor()->Nonblock(&txn, this, &GameManagerHostedGameImpl::TransferHostCb, NULL, DEFAULT_TIMEOUT);

}
// 0x8331D2E8
void GameManagerHostedGameImpl::TransferHostCb(Transaction *res, void *)
{
    if (res->IsInError())
    {
        SetGameState(GAMEMANAGER_GAME_STATE_ACTIVE);
        GetDispatcher()->Dispatch(&GameManagerListener::OnHostMigrationStart, res->GetErrorCode());
    } else
        // The game goes into host migration (the theater's notices drive it).

        SwitchToHostMigrationMode();
}
// 0x8331D380
void GameManagerHostedGameImpl::HandleHostAcknowledgeNotice(Transaction *txn)
{
    char buf[512];

    Transaction ft1(buf, sizeof(buf));
    ServiceHubImpl::Instance()->GetTheaterService()->RespondToHostAcknowledge(&ft1, GetLobbyRef(), GetGameRef());
    ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Respond(&ft1);
}
// 0x8331D4C8
void GameManagerHostedGameImpl::HandleHostTransferStartNoticeHost(Transaction *txn)
{
    TheaterHostTransferStartNoticeResult result(txn);

    if (result.GetNewHostPlayerId() == mLocalPlayerRef)
    {
        // The theater's host transfer start notice, host side: we are the new host.
        mIsHosting = true;
        mHostPlayer = mLocalPlayer;
        SetSecret(result.GetSecret());
        SetPersistentId(*result.GetPersistentId());

        // A session of our own, with the game's settings.

        Functor1<int> cb;
        MakeFunctor(cb, this, &GameManagerHostedGameImpl::HostMigrationSessionCreateCb);


        mXb360Session.CreateSession(cb, GetXb360SessionMaxPlayers(mQueueLength), IsRanked(), IsJoinInProgressEnabled(), IsJoinViaPresenceAvailable(), GetInviteStatus(), true, mGameType == THEATER_GAME_TYPE_GAME);
    }
    // The old host (keeping itself alive in the game, TransferHost) is a player from now on: its
    // records of the players and its VoIP manager go.

    else if (IsHosting())
    {

        mIsHosting = false;
        mHostedPlayerList.RemoveAll();

        if (mVoipManager != NULL)
        {
            delete mVoipManager;
            mVoipManager = NULL;
        }
    }
}
// 0x8331D718
void GameManagerHostedGameImpl::HostMigrationSessionCreateCb(int err)
{
    if (err == ERR_OK)
    {
        // The theater gets our ports and the new session.
        char buf[1024];
        Transaction txn(buf, sizeof(buf));



        ServiceHubImpl::Instance()->GetTheaterService()->RespondToHostTransferRequest(&txn, GetLobbyRef(), GetGameRef(), mGameManager->GetListenPort(), GetExternalPort(), &mXb360Session.GetSessionId());

        // HandleHostTransferFinishNoticeHost follows (the theater's finish notice).



        ServiceHubImpl::Instance()->GetTheaterService()->GetTransactor()->Nonblock(&txn);




    }

}

// 0x8331D8B0
void GameManagerHostedGameImpl::HandleHostTransferFinishNoticeHost(Transaction *txn)
{
    TheaterHostTransferFinishNoticeResult result(txn);

    // The new host's game: the attribute maps (Create(createParams) made them for the old host).
    GameManagerParameters *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();

    int attribCount, attribKeyMaxSize, attribValueMaxSize;
    gmParams->GetGameBaseAttributeLimits(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mBasicAttributeMap = StringMapAttributeMapBase::Create(attribCount, attribKeyMaxSize, attribValueMaxSize);

    gmParams->GetGameDetailedAttributeLimits(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mDetailedAttributeMap = StringMapAttributeMapBase::Create(attribCount, attribKeyMaxSize, attribValueMaxSize);

    // The VoIP, with the VoIP manager of a host.
    if (GetVoipType() != GAMEMANAGER_VOIP_TYPE_DISABLED)
    {
        if (mLocalPlayer != NULL)
        {
            mGameManager->StartupVoip(GetMaxVoipPlayerCount(), GetVoipType(), mLocalPlayerRef, this);
        }


        mVoipManager = new GameVoIPManagerImpl(this);
        mVoipManager->Initialize();

        if (mLocalPlayer != NULL && IsVoipEnabledForPlayerType(mLocalPlayer->GetPlayerType()))
        {
            mVoipManager->AddVoIPPlayer(mLocalPlayer->GetPlayerRef());
        }
    }

    // The old host is gone unless it kept itself alive (TransferHost).
    if (!result.IsHostAlive())
    {
        GameManagerPlayerImpl *lastHost = GetPlayerByRefInternal(mLastHostPlayerRef);
        if (lastHost != NULL)
        {
            RemovePlayerFromGame(lastHost, GAMEMANAGER_REMOVE_DISCONNECTED, false);
        }
    }

    // Every player rejoins as an approved player: its hello gets the roster (OnHelloReceived).
    mJoiningObserverCount = 0;
    mHostedPlayerList.Alloc(GetMaxPlayerCount(), 0, false, false);
    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);

        if (player->GetPlayerType() == GAME_PLAYER_TYPE_OBSERVER)
        {
            ++mJoiningObserverCount;
        }

        // No ticket this time.
        player->SetPlayerState(GAMEMANAGER_PLAYER_STATE_APPROVED);


        GameManagerHostedPlayerImpl *hostPlayer = mHostedPlayerList.PushTail(NULL);
        hostPlayer->Init(this, player, "");
        player->SetHostedPlayer(hostPlayer);

        if (!player->IsLocalPlayer())
        {
            // The new host connects to every player.
            player->EstablishPeerLink(true);
        }
        else
        {
            // We are in the game.
            MakePlayerActive(player);
        }
    }

    // The players have ten seconds to rejoin (CheckHostMigrationJoinCount).
    mHostMigrationFinishTime = Threads::Instance()->GetCurMillis() + 10000;
}
// 0x8331DCC8
void GameManagerHostedGameImpl::CheckHostMigrationJoinCount(unsigned long curMillis)
{
    // Every player rejoined (or the time is up): the host migration ends; players that did not rejoin
    // are removed.
    if (mActiveList.GetSize() == mPlayerList.GetSize() || curMillis > mHostMigrationFinishTime)
    {



        void *pos = mPlayerList.GetHeadPos();
        while (pos != NULL)
        {
            GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
            if (player->GetPlayerState() != GAMEMANAGER_PLAYER_STATE_JOINED)
            {
                RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_DISCONNECTED, true);
            }
        }

        // Everybody left joined.
        mJoiningObserverCount = 0;

        // Done waiting.
        mHostMigrationFinishTime = 0;

        // A game in progress starts again (a ranked one is arbitrated again); FinishHostMigration then
        // follows from the session start (SessionStartCb).
        if (IsGameInProgress())
        {
            Debug::Instance()->Log("GM: 'restarting' game after host migration...\n");

            mInProgress = false;
            StartGame();
        }
        else
        {
            FinishHostMigration();
        }
    }
}
// 0x8331DE48
void GameManagerHostedGameImpl::FinishHostMigration()
{
    // Active, and open again in the theater.
    SetGameState(GAMEMANAGER_GAME_STATE_ACTIVE);

    UpdateTheaterJoinMode();

    // Players that did not get as far as the roster.
    void *pos = mPlayerList.GetHeadPos();
    while (pos != NULL)
    {
        GameManagerPlayerImpl *player = mPlayerList.GetNext(pos);
        if (player->GetPlayerState() <= GAMEMANAGER_PLAYER_STATE_PENDING_ACTIVE)
        {
            RemovePlayerFromGame(player, GAMEMANAGER_REMOVE_KICKED, false);
        }
    }

    // The players (OnHostMigrationCompleteReceived) and the listeners.
    Debug::Instance()->Log("GM: Sent host migration finish packet.\n");
    SystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_HOST_MIGRATION_FINISH);
    BroadcastInternal(encoder, true, true, true);


    GetDispatcher()->Dispatch(&GameManagerListener::OnHostMigrationFinish);
}
// 0x8331DF90
void GameManagerHostedGameImpl::SetGameBrowserGameName(const char *gameName)
{
    Utilities::StringCopy(mGameName, sizeof(mGameName), gameName);
    SendHostPropertyChangePacket();
    mGameNameDirty = true;
}
// 0x8331DFE0
const char *GameManagerHostedGameImpl::GetGameBrowserGameName() const
{
    return mGameName;
}

// 0x8331E010
unsigned int GameManagerHostedGameImpl::GetAvailablePlayerSlotCount() const
{
    // Free participant seats: the capacity less the joining players, observers and participants, and less
    unsigned int numReservations = mReservationList != NULL ? mReservationList->size() : 0;
    // the seats the theater holds for reservations.


    return GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT) - GetJoiningPlayerCount() - mJoiningObserverCount - GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT) - numReservations;
}

// 0x8331E0F8
void GameManagerHostedGameImpl::HandleReservationNotifyNotice(Transaction *txn)
{
    if (!txn->IsInError())
    {
        TheaterReservationNotifyResult result(txn);

        unsigned int numReservations = result.GetReservationCount();

        for (unsigned int i = 0; i < numReservations; ++i)
        {
            int pid = result.GetReservationAtIndex(i);
            plasma_eastl::pair<int,bool> val;
            val.first = pid;
            val.second = true;
            plasma_eastl::pair<ReservationList::iterator,bool> addResult = mReservationList->insert(val);


            FESL_VERIFY(addResult.second);
        }

        // Reservations the theater gave up.
        numReservations = result.GetCancelledReservationCount();
        for (unsigned int i = 0; i < numReservations; ++i)
        {
            int pid = result.GetCancelledReservationAtIndex(i);
            mReservationList->erase(pid);
        }
    }
    else
    {
        FESL_VERIFY(false);
    }
}

// 0x8331E2D8
void GameManagerHostedGameImpl::HandleReservationCancelledNotice(Transaction *txn)
{
    if (!txn->IsInError())
    {
        TheaterReservationCancelledResult result(txn);

        unsigned int numReservations = result.GetReservationCount();

        for (unsigned int i = 0; i < numReservations; ++i)
        {
            int pid = result.GetReservationAtIndex(i);
            mReservationList->erase(pid);
        }
    }
    else
    {
        FESL_VERIFY(false);
    }
}

/// The theater's queue enter notice: for the custom join queue (mQueuedPlayerList).
// 0x8331E3F8
void GameManagerHostedGameImpl::HandleQueuedPlayerEntryNotice(Transaction *txn)
{
    FESL_VERIFY(mQueuedPlayerList != NULL);
    if (mQueuedPlayerList != NULL)
    {
        mQueuedPlayerList->HandleQueuedPlayerEntryNotice(txn);
    }
}

// 0x8331E4A0
void GameManagerHostedGameImpl::HandleQueuedPlayerLeaveNotice(Transaction *txn)
{
    FESL_VERIFY(mQueuedPlayerList != NULL);
    if (mQueuedPlayerList != NULL)
    {
        mQueuedPlayerList->HandleQueuedPlayerLeaveNotice(txn);
    }
}

} // namespace Fesl
