// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupImpl: creating, joining and leaving a play group over a game manager game, its members, owner
/// changes, chat, attributes and presence session, and the tracker of the local user's public games.

#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/playgroupmanager/playgroupimpl.h"
#include "fesl/internal/playgroupmanager/playgroupmanagerimpl.h"
#include "fesl/internal/playgroupmanager/playgroupmemberimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/telemetrymanager.h"

#include <string.h>
#include <winsockx.h>

namespace Fesl {

extern const unsigned int PLAYGROUP_CHAT_LENGTH_MAX = 0x4a4u; // extern: the binary has its storage (0x82305E20)

// Telemetry groups of the play group module (kPlayGroupTelemetryModule).
enum { kPlayGroupTelemetryCreated = 'ACTC', kPlayGroupTelemetryMemberJoined = 'ACTJ', kPlayGroupTelemetryMemberLeft = 'ACTL' };

// The listen port offset of a play group's game ('pg'; GameManagerImpl::CreateGameInternal).
enum { kPlayGroupListenPortOffset = 0x7067 };


// 0x833A4238
PlayGroup::~PlayGroup()
{
}
// 0x833A4268
PlayGroupImpl::PlayGroupImpl() : mAttributeMap(MAX_ATTRIBUTE_COUNT)
{
    Clear();
    mAttributeMap.SetReadOnly(true);
    mTracker.Init(this);
    mInternalGameDispatcher.AddListener(this);
    static_cast<GameBrowserImpl *>(HubSingle::Instance()->GetGameBrowser())->AddInternalListener(this);

    // (The game is created or joined later: Create, Join.)
    mXb360Session.Initialize();

}
// 0x833A4430
PlayGroupImpl::~PlayGroupImpl()
{
    Clear();

    static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->RemoveInternalListener(this);
    static_cast<GameBrowserImpl *>(HubSingle::Instance()->GetGameBrowser())->RemoveInternalListener(this);


    for (MemberListType::iterator itr = mMemberMap.begin();
         itr != mMemberMap.end(); ++itr)
    {
        PlayGroupMemberImpl *member = itr->second;
        delete member;

    }
    mMemberMap.clear();


    mXb360Session.Shutdown();

}
// 0x833A4708
void PlayGroupImpl::Clear()
{
    mManager = NULL;
    mGame = NULL;
    mOwner = NULL;
    mLocalMember = NULL;
    mJoinMode = PLAYGROUP_JOIN_MODE_OPEN;
    mJoinModeTransition = PLAYGROUP_JOIN_MODE_OPEN;
    mJoinModeFlags = 0;
    mCreateFlags = 0;
    mCurrentGameLobbyRef = 0;
    mCurrentGameGameRef = 0;
    mDestroyFlag = NONE;
    mDestroyReason = 0;
    mDestroyErr = 0;
    mQueuedGameRefCount = 0;
}
// 0x833A47D0
void PlayGroupImpl::RegisterPacketHandlers()
{

    mGame->SetPacketHandler(PLAYGROUP_PACKET_TYPE_GAME_CHANGE, this, &PlayGroupImpl::OnGameChangeReceived);

    mGame->SetPacketHandler(PLAYGROUP_PACKET_TYPE_ATTRIBUTE_CHANGE, this, &PlayGroupImpl::OnAttributeChangeReceived);

    mGame->SetPacketHandler(PLAYGROUP_PACKET_TYPE_CHAT, this, &PlayGroupImpl::OnChatReceived);

    mGame->SetPacketHandler(PLAYGROUP_PACKET_TYPE_CREATE_PROXY, this, &PlayGroupImpl::OnCreateGameProxyReceived);

    mGame->SetPacketHandler(PLAYGROUP_PACKET_TYPE_XB360_PRESENCE_SESSION_CHANGE, this, &PlayGroupImpl::OnXb360PresenceSessionChangeReceived);

}
// 0x833A4900
void PlayGroupImpl::Idle(unsigned long curMillis)
{

    mXb360Session.Idle(curMillis);

}








// 0x833A4948
void PlayGroupImpl::Create(PlayGroupManagerImpl *manager, PlayGroupJoinMode joinMode, unsigned int joinModeFlags, unsigned int playGroupSize, const AttributeMap *attribs, unsigned int creationFlags)
{
    mManager = manager;
    mJoinMode = joinMode;
    mJoinModeFlags = joinModeFlags;
    mCreateFlags = creationFlags;

    int lr = -1;
    GameManagerCreateGameParams params;
    params.SetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT, playGroupSize);
    params.SetJoinMode(static_cast<GameManagerJoinMode>(joinMode));
    params.SetJoinFlags(joinModeFlags);

    params.SetGameName(HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUsername());
    params.SetLobbyRef(lr);
    params.SetNetworkType(GAMEMANAGER_PEER_PEER_PARTIAL);
    params.SetVoipType(static_cast<GameManagerVoipType>(!IsVoipDisabled()));
    params.SetRanked(false);
    params.SetJoinInProgressEnabled(true);
    params.SetJoinViaPresenceEnabled(true);
    params.SetInviteStatus(GAMEMANAGER_INVITE_STATUS_ENABLED);


    mAttributeMap.SetReadOnly(false);
    if (attribs != NULL)
    {
        params.GetAttributes()->Copy(attribs);
        mAttributeMap.Copy(attribs);
        mAttributeMap.ClearModifiedFlags();
    }


    mGame = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->CreateGameInternal(&params, THEATER_GAME_TYPE_PLAYGROUP, kPlayGroupListenPortOffset, &mInternalGameDispatcher);
    mGame->SetDataExtender(this);

    // No play group voice while the local user is in a public game.
    if (HubSingle::Instance()->GetGameManager()->GetGame() != NULL)
        mGame->StopVoip(false);

    RegisterPacketHandlers();
}
// 0x833A4C50
void PlayGroupImpl::OnGameCreated(GameManagerHostedGame *internalGame, int err)
{
    if (err == ERR_OK)
    {

        mMemberMap.reserve(mGame->GetMaxPlayerCount());


        PlayGroupMemberImpl *member = NULL;
        GameManagerPlayerImpl *localPlayerImpl = static_cast<GameManagerGameImpl *>(mGame)->GetLocalPlayerInternal();
        const int &pr = localPlayerImpl->GetPlayerRef();
        if (mMemberMap.find(pr) == mMemberMap.end())
        {
            member = new PlayGroupMemberImpl;
            mMemberMap[pr] = member;
        }
        else
        {
            member = mMemberMap[pr];
        }
        member->Init(localPlayerImpl);
        mOwner = member;
        mLocalMember = member;

        // Already in a public game: the play group follows it.
        GameManagerGame *game = HubSingle::Instance()->GetGameManager()->GetGame();
        if (game != NULL)
        {

            SetCurrentGameInfo(static_cast<GameManagerHostedGameImpl *>(game)->GetLobbyRef(), static_cast<GameManagerHostedGameImpl *>(game)->GetGameRef());
        }
        mTracker.EnableTracking(true);
        EnableXb360PresenceSession(true);

        ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(member->GetUser()->GetUserId(), GetReference());

        static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->AddInternalListener(this);




        TelemetryHelperLogEvent(kPlayGroupTelemetryModule, kPlayGroupTelemetryCreated, NULL);


        mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupCreated, static_cast<PlayGroup *>(this), ERR_OK);
    }
    else
    {
        mGame = NULL;
        SetDestroyFlag(CREATE, err, 0);
    }
}
// 0x833A5050
__int64 PlayGroupImpl::GetReference() const
{
    if (mGame != NULL)
    {
        __int64 ref = mGame->GetLobbyRef();
        return (ref << 32) + mGame->GetGameRef();
    }
    else
    {
        return 0;
    }
}







/** \brief Joins the play group of a user (the Join overloads: PlasmaUser, user id, user name, XUID). */
// 0x833A5108
void PlayGroupImpl::Join(PlayGroupManagerImpl *manager, const PlasmaUser *user, const AttributeMap *requestAttribs)
{
    if (user != NULL)
    {
        Join(manager, user->GetUserId(), requestAttribs);
    }
}
// 0x833A5178
void PlayGroupImpl::Join(PlayGroupManagerImpl *manager, __int64 user, const AttributeMap *requestAttribs)
{

    mGame = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->JoinGameInternal(user, requestAttribs, NULL, 0, THEATER_GAME_TYPE_PLAYGROUP, &mInternalGameDispatcher, GAME_PLAYER_TYPE_PARTICIPANT);
    JoinCommon(manager);
}
// 0x833A5210
void PlayGroupImpl::Join(PlayGroupManagerImpl *manager, const char *userName, const AttributeMap *requestAttribs)
{

    mGame = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->JoinGameInternal(userName, requestAttribs, NULL, 0, THEATER_GAME_TYPE_PLAYGROUP, &mInternalGameDispatcher, GAME_PLAYER_TYPE_PARTICIPANT);
    JoinCommon(manager);
}
// 0x833A52A8
void PlayGroupImpl::Join(PlayGroupManagerImpl *manager, unsigned __int64 xuid, const AttributeMap *requestAttribs)
{

    mGame = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->JoinGameInternal(xuid, requestAttribs, NULL, 0, THEATER_GAME_TYPE_PLAYGROUP, &mInternalGameDispatcher, GAME_PLAYER_TYPE_PARTICIPANT);
    JoinCommon(manager);
}
// 0x833A5340
void PlayGroupImpl::JoinCommon(PlayGroupManagerImpl *manager)
{
    mManager = manager;
    RegisterPacketHandlers();
    mGame->SetDataExtender(this);


    if (HubSingle::Instance()->GetGameManager()->GetGame() != NULL)
        mGame->StopVoip(false);
}
// 0x833A5430
void PlayGroupImpl::CancelJoin()
{
    FESL_VERIFY(mGame != NULL && mGame->IsJoining() && "Playgroup not being joined.");
    if (mGame != NULL && mGame->IsJoining())
    {
        mGame->CancelJoinGame();
    }
}
// 0x833A5520
void PlayGroupImpl::OnGameJoined(GameManagerGame *internalGame, int err, int denialReason, const DecodingBuffer *buf)
{
    if (err == ERR_OK)
    {

        mMemberMap.reserve(mGame->GetMaxPlayerCount());


        for (unsigned int counter = 0; counter < mGame->GetPlayerCount(); ++counter)
        {
            GameManagerPlayerImpl *player = static_cast<GameManagerPlayerImpl *>(mGame->GetPlayerByIndex(counter));
            PlayGroupMemberImpl *member = NULL;
            if (mMemberMap.find(player->GetPlayerRef()) == mMemberMap.end())
            {
                member = new PlayGroupMemberImpl;
                mMemberMap[player->GetPlayerRef()] = member;
            }
            else
            {
                member = mMemberMap[player->GetPlayerRef()];
            }
            member->Init(player);


            if (player->IsHost())
                mOwner = member;
            if (player->IsLocalPlayer())
                mLocalMember = member;
        }

        static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager())->AddInternalListener(this);


        DecodeExtraGameData(*buf);


        EnableXb360PresenceSession(!IsInGame());


        mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupJoined, static_cast<PlayGroup *>(this), ERR_OK, 0);
    }
    else
    {
        mGame = NULL;
        SetDestroyFlag(JOIN, err, denialReason);
    }
}


/** \brief A player joined the play group's game: it becomes a member (and joins the presence session). */
// 0x833A58A8
void PlayGroupImpl::OnPlayerJoin(GameManagerPlayer *player)
{
    PlayGroupMemberImpl *member = NULL;
    if (mMemberMap.find(player->GetPlayerRef()) == mMemberMap.end())
    {
        member = new PlayGroupMemberImpl;
        mMemberMap[player->GetPlayerRef()] = member;
    }
    else
    {
        member = mMemberMap[player->GetPlayerRef()];
    }
    member->Init(static_cast<GameManagerPlayerImpl *>(player));

    if (IsOwner())
    {
        ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(player->GetUserId(), GetReference());




        TelemetryHelperLogEvent(kPlayGroupTelemetryModule, kPlayGroupTelemetryMemberJoined, NULL);
    }




    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupMemberJoin, static_cast<PlayGroup *>(this), static_cast<PlayGroupMember *>(member));



    if (mXb360Session.IsSessionActive())
    {
        unsigned __int64 xuid;
        member->GetUser()->GetXuid(&xuid);
        Functor1<int> cb;
        mXb360Session.AddPlayer(cb, &xuid);
    }

}
// 0x833A5B30
void PlayGroupImpl::EncodeExtraGameData(EncodingBuffer &buf) const
{
    buf.EncodeSint32(mCurrentGameLobbyRef);
    buf.EncodeSint32(mCurrentGameGameRef);
    buf.EncodeUint32(mCreateFlags);
    EncodeAttributes(buf, true);


    buf.EncodeBinary(reinterpret_cast<const char *>(&mXb360Session.GetSessionId()), sizeof(XNKID));

}
// 0x833A5BB8
void PlayGroupImpl::DecodeExtraGameData(const DecodingBuffer &buf)
{
    buf.DecodeSint32(mCurrentGameLobbyRef);
    buf.DecodeSint32(mCurrentGameGameRef);
    buf.DecodeUint32(mCreateFlags);
    DecodeAttributes(buf);


    buf.DecodeBinary(reinterpret_cast<char *>(&mXb360PresenceSessionId), sizeof(XNKID));

}

/**
  \brief A player left the play group's game: its member is removed (owner or local member included) and a
         Play Now session of the owner is cancelled.
  \param player  The player.
  \param reason  Why it left.
*/
// 0x833A5C30
void PlayGroupImpl::OnPlayerLeave(GameManagerPlayer *player, int reason)
{

    PlayGroupMemberImpl *member = mMemberMap[player->GetPlayerRef()];

    if (IsOwner())
    {

        ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(player->GetUserId(), 0);



        TelemetryHelperLogEvent(kPlayGroupTelemetryModule, kPlayGroupTelemetryMemberLeft, NULL);
    }



    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupMemberLeave, static_cast<PlayGroup *>(this), static_cast<PlayGroupMember *>(member), reason);


    if (mXb360Session.IsSessionActive())
    {
        unsigned __int64 xuid;
        member->GetUser()->GetXuid(&xuid);
        Functor1<int> cb;
        mXb360Session.RemovePlayer(cb, &xuid);
    }


    if (mOwner == member)
    {
        mOwner = NULL;
    }
    if (mLocalMember == member)
    {
        mLocalMember = NULL;
    }

    delete member;
    mMemberMap.erase(player->GetPlayerRef());


    if (IsOwner())
    {

        if (static_cast<GameBrowserImpl *>(ServiceHubImpl::Instance()->GetGameBrowser())->IsPlayNowActive())
        {
            static_cast<GameBrowserImpl *>(ServiceHubImpl::Instance()->GetGameBrowser())->CancelPlayNowInternal(PLAYNOW_CANCEL_PLAYGROUP_MEMBERSHIP_CHANGE);
        }
    }
}






/** \brief The game's host migration started: the play group has no owner until it finishes. */
// 0x833A5F08
void PlayGroupImpl::OnHostMigrationStart(int errCode)
{
    FESL_ASSERT(errCode == ERR_OK);


    if (IsOwner())
    {
        mTracker.EnableTracking(false);
    }
    mOwner = NULL;


    EnableXb360PresenceSession(false);


    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupOwnerTransitionStart, static_cast<PlayGroup *>(this));
}
/** \brief The game's host migration finished: members are matched with the game's players again, the new host becomes the owner. */
// 0x833A6020
void PlayGroupImpl::OnHostMigrationFinish()
{

    GameManagerImpl *gmimpl = ServiceHubImpl::Instance()->GetGameManagerImpl();


    for (MemberListType::iterator itr = mMemberMap.begin();
         itr != mMemberMap.end(); )
    {
        GameManagerPlayerImpl *player = mGame->GetPlayerByRefInternal(itr->first);
        PlayGroupMemberImpl *member = itr->second;
        member->SetPlayer(player);
        if (player == NULL)
        {
            // The member did not make it into the migrated game.
            gmimpl->BroadcastPlayGroupChange(member->GetUser()->GetUserId(), 0);
            delete member;
            itr = mMemberMap.erase(itr);
        }
        else
        {

            gmimpl->BroadcastPlayGroupChange(member->GetUser()->GetUserId(), GetReference());
            ++itr;
        }
    }

    GameManagerPlayer *hostPlayer = static_cast<GameManagerGameImpl *>(mGame)->GetHostPlayer();
    FESL_VERIFY(hostPlayer != NULL);

    if (hostPlayer != NULL)
    {



        MemberListType::iterator iter = mMemberMap.find(hostPlayer->GetPlayerRef());
        FESL_VERIFY(iter != mMemberMap.end());
        if (iter != mMemberMap.end())
        {
            mOwner = iter->second;
        }
    }



    if (IsOwner())
    {
        mTracker.EnableTracking(true);
        EnableXb360PresenceSession(!IsInGame());
        SetJoinMode(static_cast<PlayGroupJoinMode>(mGame->GetJoinMode()), mGame->GetJoinFlags());
        mAttributeMap.SetReadOnly(false);
    }

    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupOwnerTransitionFinish, static_cast<PlayGroup *>(this));
}











/** \brief Returns the member at an index (in player reference order), or NULL. */
// 0x833A6480
PlayGroupMember *PlayGroupImpl::GetMemberAtIndex(unsigned int index)
{
    PlayGroupMember *result = NULL;
    if (index < mMemberMap.size())
    {
        result = mMemberMap.at(index).second;
    }

    return result;
}
// 0x833A64F8
PlayGroupMember *PlayGroupImpl::GetMemberByUser(PlasmaUser *user)
{
    if (user != NULL)
    {
        return GetMemberByUser(user->GetUserId());
    }
    else
    {
        return NULL;
    }
}
// 0x833A6570
PlayGroupMember *PlayGroupImpl::GetMemberByUser(__int64 id)
{
    GameManagerPlayer *player = mGame->GetPlayerByUser(id);
    if (player != NULL)
    {
        return mMemberMap[player->GetPlayerRef()];
    }
    else
    {
        return NULL;
    }
}
// 0x833A6620
PlayGroupMember *PlayGroupImpl::GetMemberByName(const char *name)
{
    GameManagerPlayer *player = mGame->GetPlayerByName(name);
    if (player != NULL)
    {
        return mMemberMap[player->GetPlayerRef()];
    }
    else
    {
        return NULL;
    }
}
// 0x833A66D0
void PlayGroupImpl::BuildJoinGameUserIdArray(__int64 *&array, unsigned int &arrayCount) const
{
    AllocNamePusher tempMemPusher("PlayGroupImpl::BuildJoinGameUserIdArray");

    if (GetMemberCount() > 1)
    {

        array = static_cast<__int64 *>(AllocatorImpl::InternalInstance()->Alloc((GetMemberCount() - 1) * sizeof(__int64), ALLOCATION_TYPE_TEMPORARY_USE));

        arrayCount = 0;
        for (MemberListType::const_iterator itr = mMemberMap.begin(), itrEnd = mMemberMap.end(); itr != itrEnd; ++itr)
        {
            PlayGroupMemberImpl *member = itr->second;
            if (member != GetLocalMember())
            {
                array[arrayCount] = member->GetUser()->GetUserId();
                arrayCount++;
            }
        }
    }
    else
    {
        array = NULL;
        arrayCount = 0;
    }
}






/** \brief Returns whether the members are in a public game. */
// 0x833A68A8
bool PlayGroupImpl::IsInGame() const
{

    return mCurrentGameLobbyRef > 0 && mCurrentGameGameRef > 0;
}
// 0x833A6918
void PlayGroupImpl::GetCurrentGameInfo(int &lr, int &gr) const
{
    lr = mCurrentGameLobbyRef;
    gr = mCurrentGameGameRef;
}
// 0x833A6960
void PlayGroupImpl::SetCurrentGameInfo(int lr, int gr)
{
    mCurrentGameLobbyRef = lr;
    mCurrentGameGameRef = gr;
}






// 0x833A69A0
PlayGroupImpl::PublicGameManagerTracker::PublicGameManagerTracker()
    : mPlayGroup(NULL)
{
}
// 0x833A69F0
PlayGroupImpl::PublicGameManagerTracker::~PublicGameManagerTracker()
{
    EnableTracking(false);
}
// 0x833A6A38
void PlayGroupImpl::PublicGameManagerTracker::Init(PlayGroupImpl *playgroup)
{
    mPlayGroup = playgroup;
}
// 0x833A6A68
void PlayGroupImpl::PublicGameManagerTracker::EnableTracking(bool enabled)
{
    if (enabled)
    {
        HubSingle::Instance()->GetGameManager()->AddListener(this);
    }
    else
    {
        HubSingle::Instance()->GetGameManager()->RemoveListener(this);
    }
}
// 0x833A6B38
void PlayGroupImpl::PublicGameManagerTracker::OnGameCreated(GameManagerHostedGame *game, int err)
{
    if (err == ERR_OK)
    {

        SendGameChange(game->GetLobbyRef(), game->GetGameRef());
    }
}



// 0x833A6BB8
void PlayGroupImpl::PublicGameManagerTracker::OnGameQueued(GameManagerQueuedGame *game)
{
    SendGameChange(static_cast<GameManagerGameImpl *>(game)->GetLobbyRef(), static_cast<GameManagerGameImpl *>(game)->GetGameRef());
}

// 0x833A6C80
void PlayGroupImpl::PublicGameManagerTracker::OnLeaveQueuedGameComplete(GameManagerQueuedGame *game)
{
    SendGameChange(0, 0);
}

// 0x833A6CB8
void PlayGroupImpl::PublicGameManagerTracker::OnQueuedGameDestroyed(GameManagerQueuedGame *game)
{
    SendGameChange(0, 0);
}


// 0x833A6CF0
void PlayGroupImpl::PublicGameManagerTracker::OnGameJoined(GameManagerGame *game, int err, int denialReason, const DecodingBuffer *buf)
{
    if (err == ERR_OK)
    {
        SendGameChange(game->GetLobbyRef(), game->GetGameRef());
    }
}
// 0x833A6D78
void PlayGroupImpl::PublicGameManagerTracker::OnLeaveGameComplete()
{
    SendGameChange(0, 0);
}
// 0x833A6DA8
void PlayGroupImpl::PublicGameManagerTracker::OnGameDisconnected(int reason)
{
    SendGameChange(0, 0);
}
// 0x833A6DE0
void PlayGroupImpl::PublicGameManagerTracker::OnGameDestroyed()
{
    SendGameChange(0, 0);
}
// 0x833A6E10
void PlayGroupImpl::OnPublicCreateGameCalled()
{
    mGame->StopVoip(true);

    EnableXb360PresenceSession(false);
    mGame->EnableGamePresenceUpdates(false);
}
// 0x833A6E68
void PlayGroupImpl::OnPublicJoinGameCalled()
{
    mGame->StopVoip(true);

    EnableXb360PresenceSession(false);
    mGame->EnableGamePresenceUpdates(false);
}
// 0x833A6EC0
void PlayGroupImpl::OnPublicGameDestroyComplete()
{
    mGame->RestartVoip();



    if (IsOwner())
    {
        EnableXb360PresenceSession(true);
    }
    mGame->EnableGamePresenceUpdates(true);
}
// 0x833A6F40
void PlayGroupImpl::OnPublicQueuedGame()
{
    ++mQueuedGameRefCount;
    if (mQueuedGameRefCount == 1)
    {

        mGame->RestartVoip();
    }
}
// 0x833A6F98
void PlayGroupImpl::OnPublicQueuedGameDestroyComplete()
{
    --mQueuedGameRefCount;
    if (mQueuedGameRefCount == 0)
    {

        if (IsOwner())
        {
            EnableXb360PresenceSession(true);
        }

        mGame->EnableGamePresenceUpdates(true);



        if (HubSingle::Instance()->GetGameManager()->GetGame() != NULL)
        {
            mGame->StopVoip(true);
        }
    }
}



/**
  \brief Tells the play group which public game the local user is in (0, 0: none), if that changed.
  \param lr  The game's lobby reference.
  \param gr  The game's game reference.
*/
// 0x833A7090
void PlayGroupImpl::PublicGameManagerTracker::SendGameChange(int lr, int gr)
{
    int oldLR;
    int oldGR;

    mPlayGroup->GetCurrentGameInfo(oldLR, oldGR);

    if (lr != oldLR || gr != oldGR)
    {
        mPlayGroup->SetCurrentGameInfo(lr, gr);

        SystemPacketEncoder msg(PLAYGROUP_PACKET_TYPE_GAME_CHANGE);
        msg.EncodeSint32(lr);
        msg.EncodeSint32(gr);

        mPlayGroup->GetGameInternal()->BroadcastInternal(msg, true, true, true);
        Debug::Instance()->Log("PG: Sent Game Change packet.\n");
    }
}
// 0x833A71D0
void PlayGroupImpl::OnGameChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("PG: Received Game Change packet.\n");


    buf.DecodeSint32(mCurrentGameLobbyRef);
    buf.DecodeSint32(mCurrentGameGameRef);

    if (IsInGame())
    {

        mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupGameJoined, static_cast<PlayGroup *>(this), mCurrentGameLobbyRef, mCurrentGameGameRef);
    }
    else
    {
        mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupGameLeave, static_cast<PlayGroup *>(this));
    }

}





/** \brief A Play Now session started: the owner closes the play group (keeping its join mode for afterwards). */
// 0x833A72D0
void PlayGroupImpl::OnPlayNowSessionStarted()
{
    if (IsOwner())
    {

        mJoinModeTransition = GetJoinMode();


        SetJoinMode(PLAYGROUP_JOIN_MODE_WAIT, GetJoinModeFlags());
    }
}
// 0x833A7380
void PlayGroupImpl::OnPlayNowSessionEnded()
{
    if (IsOwner())
    {

        SetJoinMode(mJoinModeTransition, GetJoinModeFlags());
    }

}

/**
  \brief Sends a member the request to create a game for the play group (PLAYGROUP_PACKET_TYPE_CREATE_PROXY).
  \param hostId            The user id of the member to host the game.
  \param createGameParams  The game's parameters.
  \param playNowAttribs    The Play Now attributes.
*/
// 0x833A7410
void PlayGroupImpl::HandleCreateGameProxy(__int64 hostId, const GameManagerCreateGameParamsEx *createGameParams, const AttributeMap *playNowAttribs)
{

    PlayGroupMemberImpl *member = static_cast<PlayGroupMemberImpl *>(GetMemberByUser(hostId));
    if (member != NULL)
    {

        SystemPacketEncoder msg(PLAYGROUP_PACKET_TYPE_CREATE_PROXY);
        msg.EncodeUint16(static_cast<unsigned short>(createGameParams->GetMaxPlayers()));
        msg.EncodeString(createGameParams->GetResetTicket());
        msg.EncodeString(createGameParams->GetGameProtocolVersion());
        msg.EncodeBool(createGameParams->IsRanked());
        msg.EncodeUint16(static_cast<unsigned short>(createGameParams->GetReserveCount()));


        const __int64 *reserveIds = createGameParams->GetReserveIds();
        for (unsigned int counter = 0; counter < createGameParams->GetReserveCount(); ++counter)
        {

            msg.EncodeSint64(reserveIds[counter]);
        }


        createGameParams->GetAttributes()->ToBuffer(msg);


        playNowAttribs->ToBuffer(msg);
        member->GetPlayer()->SendToInternal(msg, true, true, true);
    }
}

/** \brief PLAYGROUP_PACKET_TYPE_CREATE_PROXY: the owner asks this member to create the play group's game. */
// 0x833A75D8
void PlayGroupImpl::OnCreateGameProxyReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    AllocNamePusher tempMemPusher("PlayGroupImpl::OnCreateGameProxyReceived");


    unsigned short maxPlayers = 0;
    char resetTicket[128];
    char version[128];
    bool ranked = false;

    GameManagerCreateGameParamsEx params;

    buf.DecodeUint16(maxPlayers);
    buf.DecodeString(resetTicket, sizeof(resetTicket));
    buf.DecodeString(version, sizeof(version));
    buf.DecodeBool(ranked);


    unsigned short reserveCount = 0;
    __int64 *reserveIds = NULL;
    buf.DecodeUint16(reserveCount);
    if (reserveCount > 0)
    {
        reserveIds = static_cast<__int64 *>(AllocatorImpl::InternalInstance()->Alloc(reserveCount * sizeof(__int64), ALLOCATION_TYPE_TEMPORARY_USE));

        for (unsigned short counter = 0; counter < reserveCount; ++counter)
        {
            buf.DecodeSint64(reserveIds[counter]);
        }
    }

    GameBrowserImpl::PlayNowFillOutCreateGameParams(&params, maxPlayers, resetTicket, version, ranked);
    params.GetAttributes()->FromBuffer(buf);

    AttributeMap *playNowAttribs = AttributeMap::Create(128, 64, 64);
    playNowAttribs->FromBuffer(buf);

    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupCreateGame, static_cast<const GameManagerCreateGameParamsEx *>(&params), static_cast<const AttributeMap *>(playNowAttribs));
    AttributeMap::Destroy(playNowAttribs);

    if (reserveIds != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(reserveIds, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
















/** \brief PLAYGROUP_PACKET_TYPE_XB360_PRESENCE_SESSION_CHANGE: the owner's presence session id; join it. */
// 0x833A7810
void PlayGroupImpl::OnXb360PresenceSessionChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("PG: Received Xb360 Presence change packet.\n");

    buf.DecodeBinary(reinterpret_cast<char *>(&mXb360PresenceSessionId), sizeof(XNKID));
    EnableXb360PresenceSession(true);



}
// 0x833A7890
void PlayGroupImpl::EnableXb360PresenceSession(bool enable)
{

    if (!IsXb360GuideDisabled() && enable != mXb360Session.IsSessionActive())
    {

        if (enable)
        {

            Functor1<int> cb;
            MakeFunctor(cb, this, &PlayGroupImpl::OnXb360PresenceSessionEnabledCb);

            if (IsOwner())
            {
                mXb360Session.CreateSession(cb, GetMaxMemberCount(), XSESSION_CREATE_HOST | XSESSION_CREATE_USES_PRESENCE | XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK, true);
            }
            else
            {

                mXb360Session.JoinSession(cb, mXb360PresenceSessionId, true);
            }
        }
        else
        {
            mXb360Session.DestroySessionImmediate();
        }
    }
}
// 0x833A79E0
void PlayGroupImpl::OnXb360PresenceSessionEnabledCb(int err)
{

    if (err == ERR_OK)
    {

        for (MemberListType::iterator itr = mMemberMap.begin(), itrEnd = mMemberMap.end(); itr != itrEnd; ++itr)
        {
            unsigned __int64 xuid;
            PlayGroupMemberImpl *member = itr->second;
            if (member != mLocalMember)
            {
                // Everyone else joins the session.
                member->GetUser()->GetXuid(&xuid);
                mXb360Session.AddPlayerImmediate(&xuid);
            }

        }

        if (IsOwner())
        {

            SystemPacketEncoder msg(PLAYGROUP_PACKET_TYPE_XB360_PRESENCE_SESSION_CHANGE);
            msg.EncodeBinary(reinterpret_cast<const char *>(&mXb360Session.GetSessionId()), sizeof(XNKID));
            mGame->BroadcastInternal(msg, true, true, true);
            Debug::Instance()->Log("PG: Sent Xb360 Presence change packet.\n");


            SetJoinMode(GetJoinMode(), GetJoinModeFlags());

        }

    }
}





/** \brief A member's message: passed to the listeners (OnPlayGroupMessageReceived). */
// 0x833A7BF8
void PlayGroupImpl::OnReceive(int from, const char *data, unsigned int dataSize, bool unsafe)
{

    PlayGroupMemberImpl *member = NULL;
    if (from > -1)
    {
        member = mMemberMap[from];
    }


    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupMessageReceived, static_cast<PlayGroup *>(this), static_cast<PlayGroupMember *>(member), data, dataSize);

}
// 0x833A7CA0
void PlayGroupImpl::BroadcastChatMessage(const char *message, bool encrypted) const
{
    unsigned int len = strlen(message) + 1;
    SystemPacketEncoder msg(PLAYGROUP_PACKET_TYPE_CHAT);
    msg.EncodeString(message, len > PLAYGROUP_CHAT_LENGTH_MAX ? PLAYGROUP_CHAT_LENGTH_MAX : len);

    mGame->BroadcastInternal(msg, true, true, encrypted);

    FESL_VERIFY(len <= PLAYGROUP_CHAT_LENGTH_MAX);
}
// 0x833A7DD0
void PlayGroupImpl::OnChatReceived(int type, GameManagerPlayerImpl *sender, const DecodingBuffer &buf)
{
    char msg[PLAYGROUP_CHAT_LENGTH_MAX];
    buf.DecodeString(msg, PLAYGROUP_CHAT_LENGTH_MAX);


    PlayGroupMemberImpl *member = NULL;
    if (sender != NULL)
    {
        member = mMemberMap[sender->GetPlayerRef()];
    }



    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupChatMessageReceived, static_cast<PlayGroup *>(this), static_cast<PlayGroupMember *>(member), static_cast<const char *>(msg));
}






/** \brief A player's speaking status changed: passed to the listeners with the player's member. */
// 0x833A7EB0
void PlayGroupImpl::OnSpeakingStatusChanged(GameManagerPlayer *player, GameManagerSpeakerStatus status)
{

    PlayGroupMember *member = GetLocalMember();
    unsigned int index = 0;
    while (member != NULL && member->GetUser()->GetUserId() != player->GetUserId())
    {


        member = GetMemberAtIndex(index++);
    }


    if (member != NULL)
        mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupUserSpeakingStatusChanged, static_cast<PlayGroup *>(this), member, status);
}





/** \brief Leaves the play group (leaves its game). */
// 0x833A7FF8
void PlayGroupImpl::LeavePlayGroup()
{



    static_cast<GameManagerGameImpl *>(mGame)->LeaveGame();
}
// 0x833A8068
void PlayGroupImpl::OnLeaveGameComplete()
{


    ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(GetLocalMember()->GetUser()->GetUserId(), 0);



    mGame = NULL;
    SetDestroyFlag(LEAVE, ERR_OK, 0);
}
// 0x833A8130
void PlayGroupImpl::OnGameDisconnected(int reason)
{


    ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(GetLocalMember()->GetUser()->GetUserId(), 0);


    mGame = NULL;
    SetDestroyFlag(KICK, ERR_OK, reason);
}








/** \brief A user asks to join: passed to the listeners (the owner answers with AllowMemberEntry). */
// 0x833A8200
void PlayGroupImpl::OnPlayerRequestedEntry(const char *name, __int64 id, int ref, const AttributeMap *requestAttribs, const __int64 *group, unsigned int groupSize, __int64 playGroupRef)
{

    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupUserRequestedEntry, static_cast<PlayGroup *>(this), name, id, requestAttribs);
}
// 0x833A8278
void PlayGroupImpl::AllowMemberEntry(__int64 id, bool allow, int denyReason)
{

    GameManagerPlayerImpl *player = mGame->GetPlayerByUserInternal(id);

    FESL_VERIFY(player != NULL);
    if (player != NULL)
    {
        mGame->AllowPlayerEntry(player->GetPlayerRef(), allow, denyReason);
    }
}

/**
  \brief Writes the play group's attributes: the count, then each name and value.
  \param buf       The buffer.
  \param forceAll  true for all attributes, false for the modified ones.
*/
// 0x833A8388
void PlayGroupImpl::EncodeAttributes(EncodingBuffer &buf, bool forceAll) const
{

    unsigned int modifiedCount = 0;
    char key[MAX_ATTRIBUTE_KEY_LENGTH];
    bool modified;
    void *itr;


    if (!forceAll)
    {
        itr = mAttributeMap.GetFirstKeyPos();
        while (mAttributeMap.GetNextKeyInternal(itr, key, sizeof(key), modified))
        {
            if (modified)
            {
                ++modifiedCount;
            }
        }
    }
    else
    {
        modifiedCount = mAttributeMap.GetAttributeCount();
    }


    buf.EncodeChar(static_cast<char>(modifiedCount));
    itr = mAttributeMap.GetFirstKeyPos();
    while (mAttributeMap.GetNextKeyInternal(itr, key, sizeof(key), modified))
    {
        if (forceAll || modified)
        {
            buf.EncodeString(key);
            buf.EncodeString(mAttributeMap.GetString(key));
        }
    }
}
/** \brief Reads attributes written by EncodeAttributes into the play group's (read-only otherwise). */
// 0x833A8548
void PlayGroupImpl::DecodeAttributes(const DecodingBuffer &buf)
{
    char modifiedCount;
    char key[MAX_ATTRIBUTE_KEY_LENGTH];
    buf.DecodeChar(modifiedCount);


    mAttributeMap.SetReadOnly(false);
    char val[MAX_ATTRIBUTE_VALUE_LENGTH];


    for (int counter = 0; counter < modifiedCount; ++counter)
    {
        buf.DecodeString(key, sizeof(key));
        buf.DecodeString(val, sizeof(val));
        mAttributeMap.SetString(key, val);
    }

    mAttributeMap.SetReadOnly(true);
}
// 0x833A8638
void PlayGroupImpl::UpdatePlayGroup()
{
    FESL_VERIFY(IsOwner());
    if (IsOwner())
    {
        // The modified attributes go to the game browser and to the members.
        char key[MAX_ATTRIBUTE_KEY_LENGTH];
        bool modified;
        void *itr;
        itr = mAttributeMap.GetFirstKeyPos();
        while (mAttributeMap.GetNextKeyInternal(itr, key, sizeof(key), modified))
        {
            if (modified)
            {
                mGame->SetGameBrowserAttribute(key, mAttributeMap.GetString(key));
            }
        }
        mGame->PublishGameBrowserInfo();


        SystemPacketEncoder msg(PLAYGROUP_PACKET_TYPE_ATTRIBUTE_CHANGE);
        EncodeAttributes(msg, false);
        mGame->BroadcastInternal(msg, true, true, true);
        Debug::Instance()->Log("PG: Attributes changed packet sent.\n");
    }
}
// 0x833A8860
void PlayGroupImpl::OnAttributeChangeReceived(int type, GameManagerPlayerImpl *fromPlayer, const DecodingBuffer &buf)
{
    Debug::Instance()->Log("PG: Attributes changed packet received.\n");

    DecodeAttributes(buf);


    mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupAttributesChanged, static_cast<PlayGroup *>(this));
}







// 0x833A8900
PlayGroupJoinMode PlayGroupImpl::GetJoinMode() const
{
    return mJoinMode;
}
// 0x833A8930
unsigned int PlayGroupImpl::GetJoinModeFlags() const
{
    return mJoinModeFlags;
}
// 0x833A8960
void PlayGroupImpl::SetJoinMode(PlayGroupJoinMode joinMode, unsigned int joinModeFlags)
{
    FESL_VERIFY(IsOwner());
    if (IsOwner())
    {
        // Invite only: open to invited users, and not joinable via presence.
        if (joinMode == PLAYGROUP_JOIN_MODE_INVITE_ONLY)
        {
            mJoinMode = PLAYGROUP_JOIN_MODE_OPEN;
            mGame->SetJoinViaPresenceEnabled(false);
        }
        else
        {
            mJoinMode = joinMode;
            mGame->SetJoinViaPresenceEnabled(true);
        }

        mJoinModeFlags = joinModeFlags;
        mGame->SetJoinMode(static_cast<GameManagerJoinMode>(joinMode));


        mGame->SetJoinFlags(joinModeFlags);
        mGame->PublishGameBrowserInfo();

        if (mXb360Session.IsSessionActive())
        {
            unsigned int flags = 0;
            flags |= static_cast<unsigned int>(joinMode == PLAYGROUP_JOIN_MODE_INVITE_ONLY) << 9;     // XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED
            Functor1<int> cb;




            mXb360Session.ModifySession(cb, GetMaxMemberCount(), flags);
        }
    }
}







// 0x833A8BA8
void PlayGroupImpl::DestroyPlayGroup()
{
    FESL_ASSERT(IsOwner());
    if (IsOwner())
    {

        if (mGame != NULL)
        {
            mGame->DestroyGame();
        }

        // A Play Now session of the play group ends with it.
        if (static_cast<GameBrowserImpl *>(ServiceHubImpl::Instance()->GetGameBrowser())->IsPlayNowActive())
        {

            static_cast<GameBrowserImpl *>(ServiceHubImpl::Instance()->GetGameBrowser())->CancelPlayNowInternal(PLAYNOW_CANCEL_PLAYGROUP_MEMBERSHIP_CHANGE);
        }
    }
}
// 0x833A8CF8
void PlayGroupImpl::OnGameDestroyed()
{



    ServiceHubImpl::Instance()->GetGameManagerImpl()->BroadcastPlayGroupChange(GetLocalMember()->GetUser()->GetUserId(), 0);

    mGame = NULL;
    SetDestroyFlag(DESTROY, ERR_OK, 0);
}





/** \brief Marks the play group for destruction (the manager destroys it from Idle; DispatchDestroyListener). */
// 0x833A8DC0
void PlayGroupImpl::SetDestroyFlag(PlayGroupImpl::DestroyFlag flag, int err, int reason)
{
    mDestroyFlag = flag;
    mDestroyErr = err;
    mDestroyReason = reason;
}
// 0x833A8E10
void PlayGroupImpl::DispatchDestroyListener()
{
    switch (mDestroyFlag)
    {
        case JOIN:
            // A failed create or join reports no play group.
            mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupJoined, static_cast<PlayGroup *>(NULL), mManager->TranslateErrorCode(mDestroyErr), mDestroyReason);
            break;

        case CREATE:
            mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupCreated, static_cast<PlayGroup *>(NULL), mManager->TranslateErrorCode(mDestroyErr));
            break;

        case LEAVE:
            mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupLeaveComplete, static_cast<PlayGroup *>(this));
            break;

        case KICK:
            mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupKicked, static_cast<PlayGroup *>(this), mDestroyReason);
            break;

        case DESTROY:
            mManager->GetDispatcher()->Dispatch(&PlayGroupListener::OnPlayGroupDestroyed, static_cast<PlayGroup *>(this));
            break;
        default:
            FESL_VERIFY(false && "Bad destroy type.");
            break;
    }
}

} // namespace Fesl
