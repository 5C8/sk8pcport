// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerPlayerImpl and GameManagerHostedPlayerImpl: a player of a game manager game (its peer link,
/// VoIP state and encoding) and the hosting console's record of it (attributes, connection states).

#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/communicator/commlist.h"
#include "fesl/communicator/commuser.h"
#include "fesl/internal/addressimpl.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/communicator/plasmausermanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagergameimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/gamemanager/xb360session.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"

#include <xtl.h>
#include <xbox.h>
#include <xonline.h>

namespace Fesl {



GameManagerPlayer::~GameManagerPlayer() {}  // 0x8331E548
// 0x8331E578
GameManagerPlayerImpl::GameManagerPlayerImpl()
{
    Clear();
}
// 0x8331E5E0
GameManagerPlayerImpl::~GameManagerPlayerImpl()
{
    if (mUser != NULL)
    {
        // Give back the user Init or FromBuffer took.
        static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->ReleaseUser(PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER, mUser);
        mUser = NULL;
    }

    ShutdownPeerLink();

    if (mPeerAddress != NULL)
    {
        delete mPeerAddress;
        mPeerAddress = NULL;
    }



    Clear();
}
// 0x8331E740
void GameManagerPlayerImpl::Clear()
{
    mGame = NULL;
    mHostedPlayer = NULL;
    mPlayerRef = 0;
    mSlotId = -1;
    mVoipSlotId = -1;
    mUser = NULL;
    mPlayGroupRef = 0;

    mPlayerType = GAME_PLAYER_TYPE_PARTICIPANT;

    mPeerLink = NULL;
    mPlayerState = GAMEMANAGER_PLAYER_STATE_JOINING;
    mPeerAddress = NULL;

    mVoipHWEnabled = false;
    mVoipMuted = false;
    mVoipSendToEnabled = false;
}
// 0x8331E808
void GameManagerPlayerImpl::Init(GameManagerGameImpl *game, int pr, const DecodingBuffer &buf)
{
    mGame = game;
    // A player another console described: its encoded record (FromBuffer).
    mPlayerRef = pr;


    FromBuffer(buf);

    // Voice goes out to the player only in a client/server VoIP game until EnableVoiceSending says otherwise.

    mVoipSendToEnabled = mGame->GetVoipType() == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER;


    if (mGame->UsesCommunicator())
    {
        // A player the local user blocked (for everything or for voice) starts muted.
        CommBlockedUser *blocked = HubSingle::Instance()->GetCommunicator()->GetBlockList()->GetByName(mUser->GetUsername());



        bool muted = blocked != NULL && (blocked->GetBlockType() == MESSENGER_ATTRIBUTE_BLOCK_ALL || blocked->GetBlockType() == MESSENGER_ATTRIBUTE_VOIP);
        SetMuteFlag(muted);
    }
}




/// A player the theater's enter-game host request describes (the hosting console takes it into the game in
/// the given game and VoIP slots).
// 0x8331E9D8
void GameManagerPlayerImpl::Init(GameManagerGameImpl *game, int slotId, int voipSlotId, const TheaterEnterGameHostRequestResult *request)
{
    mGame = game;

    mUser = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER, request->GetName(), request->GetUserId());
    mPlayerRef = request->GetPlayerId();
    mSlotId = slotId;
    mVoipSlotId = voipSlotId;
    mUser->SetXuid(*request->GetXUID());
    mUser->SetSceNpIdByLookup();

    mPlayerType = request->GetPlayerType();
    mPlayGroupRef = request->GetPlayGroupRef();

    // Voice goes out to the player only in a client/server VoIP game until EnableVoiceSending says otherwise.

    mVoipSendToEnabled = mGame->GetVoipType() == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER;


    if (mGame->UsesCommunicator())
    {
        // A player the local user blocked (for everything or for voice) starts muted.
        CommBlockedUser *blocked = HubSingle::Instance()->GetCommunicator()->GetBlockList()->GetByName(mUser->GetUsername());



        bool muted = blocked != NULL && (blocked->GetBlockType() == MESSENGER_ATTRIBUTE_BLOCK_ALL || blocked->GetBlockType() == MESSENGER_ATTRIBUTE_VOIP);
        SetMuteFlag(muted);
    }

    // A remote player's console address, from the request.
    if (!IsLocalPlayer())
    {
        if (request->GetAddress() != NULL)
        {
            mPeerAddress = request->GetAddress()->Clone();
        }
    }
}

// 0x8331EC90
bool GameManagerPlayerImpl::IsHost() const
{
    return mGame->GetHostPlayer() == this;
}
// 0x8331ECF0
bool GameManagerPlayerImpl::IsLocalPlayer() const
{
    return mGame->GetLocalPlayer() == this;
}
// 0x8331ED50
void GameManagerPlayerImpl::Idle(unsigned long curMillis)
{
    if (mPeerLink != NULL)
        mPeerLink->Idle(curMillis);

    if (mPeerLink != NULL)
        mPeerLink->IdleUnsecure(curMillis);
}

/**
  \brief Creates the peer link to this remote player's console and connects it (as the server side, or as the
         client); the link reports to OnConnectionEstablished, OnConnectionLost and OnConnectionWarning, its
         packets go to the game (HandleIncomingPacket). The link is named for the player ref of the server side.
*/
// 0x8331EDE0
void GameManagerPlayerImpl::EstablishPeerLink(bool server)
{
    FESL_VERIFY(!IsHost() && !IsLocalPlayer());

    Functor1<int> connectCb, disconnectCb;
    Functor warningCb;
    MakeFunctor(connectCb, this, &GameManagerPlayerImpl::OnConnectionEstablished);
    MakeFunctor(warningCb, this, &GameManagerPlayerImpl::OnConnectionWarning);
    MakeFunctor(disconnectCb, this, &GameManagerPlayerImpl::OnConnectionLost);
    Functor1<GameManagerConnectionPacket const *> receiveCb;
    MakeFunctor(receiveCb, mGame, &GameManagerGameImpl::HandleIncomingPacket);

    GameManagerDemangler::DemangleArguments args;

    args.address = mPeerAddress;


    args.session = mGame->GetXb360Session();

    // Both ends name the link after the server side's player ref: this player's when this console serves,
    // else the local player's.
    char connId[32];

    mGame->MakeConnId(server ? mPlayerRef : mGame->GetLocalPlayer()->GetPlayerRef(), connId, sizeof(connId));


    mPeerLink = mGame->GetGameManager()->GetGameConnectionFactory()->CreateConnection(connId, GetUserId(), mGame->GetGameManager()->GetDemanglerType(), mGame->GetListenPort(), mGame->GetEncryptionKey(), mGame->GetAllowUnsafeDeliveries());
    mPeerLink->Initialize(mPlayerRef, connectCb, disconnectCb, warningCb, receiveCb);
    mPeerLink->Connect(server, &args);
}
// 0x8331F120
void GameManagerPlayerImpl::FixupHostPeerLink()
{
    mPeerLink = mGame->GetHostConnection();
    mPeerAddress->SetDemangledAddress(mPeerLink->GetRemoteAddress()->GetDemangledAddress());
    if (mGame->GetVoipType() == GAMEMANAGER_VOIP_TYPE_MESH)
        MakeVoipConnection(GetPlayerRef());
}
// 0x8331F1E8
void GameManagerPlayerImpl::ShutdownPeerLink()
{
    mGame->GetGameManager()->BreakVoipConnection(GetVoipSlotId());

    if (mPeerLink != NULL)
    {
        mPeerLink->Close();
        delete mPeerLink;
        mPeerLink = NULL;
    }
}

/**
  \brief Sends an encoded buffer to the player (SendToInternal of its data).
  \return ERR_OK, the buffer's encoding error, or the send error.
*/


// 0x8331F2D0
int GameManagerPlayerImpl::SendToInternal(const EncodingBuffer &buf, bool reliable, bool system, bool encrypted)
{
    int result = buf.GetErrorCode();
    if (result != ERR_OK)
    {
        Debug::Instance()->Logf(1024, "SendToInternal: buf encoding error %d\n", result);
        return result;
    }

    return SendToInternal(buf.GetData(), buf.GetDataLen(), reliable, system, encrypted);
}
// 0x8331F3A8
int GameManagerPlayerImpl::SendToInternal(const void *buf, unsigned int bufSize, bool reliable, bool system, bool encrypted)
{
    if (IsLocalPlayer())
    {
        FESL_VERIFY(false && "Can't send to self.");
        return -1;
    }

    int result = 0;
    if (mPeerLink != NULL)
    {
        result = mPeerLink->SendData(buf, bufSize, system, reliable, encrypted);

        if (result != ERR_OK && system == true)
        {
            // A system message that could not go out is kept, to be sent again (after a host migration).
            mGame->BackupMessage(bufSize, (const char *)buf, mPlayerRef);
            result = 0;
        }
    }
    else if (mGame->GetHostConnection() != NULL)
    {
        // No direct link to the player (client/server game): the host relays the data. System messages
        // never take this way.
        FESL_VERIFY(!system);








        PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_RELAY_REQUEST, mPlayerRef);
        encoder.EncodeBinaryExtent((const char *)buf, bufSize);
        result = mGame->SendToHostInternal(encoder, true, true, encrypted);
    }

    return result;
}

/**
  \brief The peer link is up: the player's address takes the link's (internal address of an address pair,
         demangled address), VoIP connects in a mesh game, and a joining player tells the host
         (PLAYER_CONNECTION_ESTABLISHED). A failed link does nothing here.
*/

// 0x8331F5E8
void GameManagerPlayerImpl::OnConnectionEstablished(int err)
{
    if (err == ERR_OK)
    {
        // A player known only from its link takes the link's address.
        if (mPeerAddress == NULL)
        {
            mPeerAddress = mPeerLink->GetRemoteAddress()->Clone();
        }
        else
        {
            // The internal address the link connected to replaces the one the player described.

            if (mPeerAddress->GetType() == AddressInternetPair)
            {

                static_cast<InternetAddressPair *>(mPeerAddress)->SetInternalAddress(((InternetAddressPair *)mPeerLink->GetRemoteAddress())->GetInternalAddress());
            }
        }

        // The address the demangler found.
        mPeerAddress->SetDemangledAddress(mPeerLink->GetRemoteAddress()->GetDemangledAddress());


        if (mGame->GetVoipType() == GAMEMANAGER_VOIP_TYPE_MESH)
            MakeVoipConnection(GetPlayerRef());

        // A joining console reports the new mesh link to the host.

        if (!mGame->IsHosting())
        {

            PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_ESTABLISHED, GetPlayerRef());

            if (mGame->SendToHostInternal(encoder, true, true, true) != ERR_OK)
                Debug::Instance()->Logf(256, "GM: Error Sending Peer Mesh connection to host for player %d\n", GetPlayerRef());
            else
                Debug::Instance()->Logf(256, "GM: Peer Mesh connection sent to host for player %d\n", GetPlayerRef());
        }
    }
}
// 0x8331F8A0
void GameManagerPlayerImpl::OnConnectionWarning()
{
    Debug::Instance()->Logf(256, "GM: Warning: No activity received from player %i\n", mPlayerRef);
}
// 0x8331F900
void GameManagerPlayerImpl::OnConnectionLost(int err)
{
    if (!mGame->IsMigrating())
    {
        if (!mGame->IsHosting())
        {
            // The host decides what happens to the player (PLAYER_CONNECTION_LOST).

            PlayerSystemPacketEncoder encoder(GAMEMANAGER_PACKET_TYPE_PLAYER_CONNECTION_LOST, GetPlayerRef());
            mGame->SendToHostInternal(encoder, true, true, true);

            // The link is gone either way.
            ShutdownPeerLink();
        }
        else
        {
            // The host drops the player from the game.

            static_cast<GameManagerHostedGameImpl *>(mGame)->RemovePlayerFromGame(this, 0, true);
        }
    }
}

/**
  \brief Mutes or unmutes the player.

  Empty in this build: the body (lines 378-414 of the original) is compiled out for Xenon, where muting goes
  through SetMuteFlag (the communicator's block list, Init).
*/
// 0x8331FA58
void GameManagerPlayerImpl::Mute(bool mute)
{





































}
// 0x8331FA80
void GameManagerPlayerImpl::MakeVoipConnection(unsigned int clientId)
{
    if (!mGame->IsVoipEnabledForPlayerType(GetPlayerType()))
        return;



    mGame->GetGameManager()->MakeVoipConnection(GetUser(), mGame->GetVoipType() == GAMEMANAGER_VOIP_TYPE_MESH ? GetPeerAddress() : mGame->GetHostConnection()->GetRemoteAddress(), GetVoipSlotId(), clientId, mGame->GetGameRef());

    // Voice to the player flows only if sending is enabled and the player is not muted.
    mGame->GetGameManager()->UpdateVoiceAllowed(GetVoipSlotId(), mVoipSendToEnabled && !mVoipMuted, !mVoipMuted);
}
// 0x8331FC38
void GameManagerPlayerImpl::SetMuteFlag(bool muted)
{
    mVoipMuted = muted;
    mGame->GetGameManager()->UpdateVoiceAllowed(GetVoipSlotId(), mVoipSendToEnabled && !mVoipMuted, !mVoipMuted);
}

// 0x8331FCE0
bool GameManagerPlayerImpl::IsVoiceSendingEnabled() const
{
    // The local player always sends.

    if (IsLocalPlayer())
    {
        return true;
    }

    return mVoipSendToEnabled;
}
// 0x8331FD40
void GameManagerPlayerImpl::EnableVoiceSending(bool enable)
{
    // Only a mesh game sends voice to each player directly; a client/server game sends it to the host.



    if (mGame->GetVoipTypeInternal() == GAMEMANAGER_VOIP_TYPE_MESH)
    {
        mVoipSendToEnabled = enable;
        mGame->GetGameManager()->UpdateVoiceAllowed(GetVoipSlotId(), mVoipSendToEnabled && !mVoipMuted, !mVoipMuted);
    }
}
// 0x8331FDF8
GameManagerSpeakerStatus GameManagerPlayerImpl::GetSpeakingStatus() const
{
    GameManagerSpeakerStatus result = GAMEMANAGER_SPEAKER_STATUS_ENABLED;

    if (!mVoipMuted)
    {
        if (IsVoipHWEnabled())
        {
            int voiceId = IsLocalPlayer() ? -1 : GetVoipSlotId();

            // Speaking when the VoIP layer hears the player (the local player is voice id -1), or, on the
            // host of a client/server game, when the host's VoIP manager hears the player's client.



            result = (GameManagerSpeakerStatus)!(mGame->GetGameManager()->IsVoipSpeaking(voiceId) || (mGame->IsHosting() && static_cast<GameManagerHostedGameImpl *>(mGame)->GetVoIPManagerInternal() != NULL && static_cast<GameManagerHostedGameImpl *>(mGame)->GetVoIPManagerInternal()->IsClientSpeaking(mPlayerRef)));
        }
        else
        {
            result = GAMEMANAGER_SPEAKER_STATUS_DISABLED;
        }
    }
    else
    {
        result = GAMEMANAGER_SPEAKER_STATUS_MUTED;
    }

    return result;
}
/**
  \brief Encodes the player for the other consoles (Init from a DecodingBuffer reads it back): ref, slots,
         name, user id, state, XUID, player type, the address (its type, then the address), VoIP hardware
         flag and play group.
  \return The buffer's error code.
*/
// 0x8331FFF0
int GameManagerPlayerImpl::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeSint32(mPlayerRef);
    buf.EncodeSint32(GetSlotId());
    buf.EncodeSint32(GetVoipSlotId());
    buf.EncodeString(GetName());
    buf.EncodeSint64(GetUserId());
    buf.EncodeChar((char)GetPlayerState());

    unsigned __int64 xuid;
    mUser->GetXuid(&xuid);
    buf.EncodeUint64(xuid);

    buf.EncodeSint8((signed char)mPlayerType);

    // The address the link uses when there is one, else the one the player was described with.

    const Address *remoteAddr = (mPeerLink != NULL) ? mPeerLink->GetRemoteAddress() : mPeerAddress;
    buf.EncodeChar((char)remoteAddr->GetType());
    remoteAddr->ToBuffer(buf);

    buf.EncodeBool(IsVoipHWEnabled());

    buf.EncodeSint64(mPlayGroupRef);

    return buf.GetErrorCode();
}
// 0x83320200
int GameManagerPlayerImpl::FromBuffer(const DecodingBuffer &buf)
{
    char name[128];
    __int64 id;
    char state;
    // The player ref came first; the caller decoded it (Init).
    buf.DecodeSint32(mSlotId);
    buf.DecodeSint32(mVoipSlotId);

    buf.DecodeString(name, sizeof(name));
    buf.DecodeSint64(id);

    buf.DecodeChar(state);
    SetPlayerState((GameManagerPlayerState)state);

    // The user, by name and user id.
    mUser = static_cast<PlasmaUserManagerImpl *>(HubSingle::Instance()->GetPlasmaUserManager())->CreateUser(PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER, name, id);

    mUser->SetSceNpIdByLookup();

    unsigned __int64 xuid;
    buf.DecodeUint64(xuid);
    mUser->SetXuid(xuid);

    signed char playerType;
    buf.DecodeSint8(playerType);
    mPlayerType = (GamePlayerType)playerType;

    CreatePeerAddress(buf);

    buf.DecodeBool(mVoipHWEnabled);

    buf.DecodeSint64(mPlayGroupRef);

    return buf.GetErrorCode();
}
/// Decodes the player's address (an address type, then the address); the link's demangled address carries over.
// 0x83320378
void GameManagerPlayerImpl::CreatePeerAddress(const DecodingBuffer &buf)
{
    // A new address replaces the old one.
    if (mPeerAddress != NULL)
    {
        delete mPeerAddress;
        mPeerAddress = NULL;
    }

    char typeChar;
    buf.DecodeChar(typeChar);
    AddressType type = (AddressType)typeChar;
    if (type == AddressXnaddr)
        mPeerAddress = CreateXnaddrAddress(buf);
    else if (type == AddressInternetPair)
        mPeerAddress = CreateInternetAddressPair(buf);
    else
    {
        FESL_VERIFY(false && "Uknown address type");
    }
    if (mPeerLink != NULL && mPeerLink->GetRemoteAddress() != NULL)
        mPeerAddress->SetDemangledAddress(mPeerLink->GetRemoteAddress()->GetDemangledAddress());
}
// 0x83320550
void GameManagerPlayerImpl::AddPlayerToRecentPlayers()
{
    // Adds the player to the Xbox 360 recent players list through the game's session, by XUID; nobody
    // waits for the result.
    unsigned __int64 xuid;
    GetUser()->GetXuid(&xuid);
    Functor1<int> cb;
    mGame->GetXb360Session()->AddPlayer(cb, &xuid);

    // (Lines 596-609 of the original are compiled out on Xenon.)












}

/**
  \brief Writes the player's TrueSkill result to the game's Xbox 360 session: the skill view with the
         player's team and relative score.
*/

// 0x83320610
void GameManagerPlayerImpl::Xb360WriteTrueSkillStat(int teamId, int relativeScore)
{
    XUSER_PROPERTY props[2];

    props[0].dwPropertyId = X_PROPERTY_SESSION_TEAM;
    props[0].value.type = XUSER_DATA_TYPE_INT32;
    props[0].value.nData = teamId;
    props[1].dwPropertyId = X_PROPERTY_RELATIVE_SCORE;
    props[1].value.type = XUSER_DATA_TYPE_INT32;
    props[1].value.nData = relativeScore;

    XSESSION_VIEW_PROPERTIES viewProps;
    viewProps.dwViewId = X_STATS_VIEW_SKILL;
    viewProps.dwNumProperties = 2;
    viewProps.pProperties = props;

    unsigned __int64 xuid;
    GetUser()->GetXuid(&xuid);
    XSessionWriteStats(mGame->GetXb360SessionHandle(), xuid, 1, &viewProps, NULL);

}
// 0x83320738
const XNADDR *GameManagerPlayerImpl::GetXb360XnAddr() const
{
    // From the player's own address, else from the link's remote address; NULL without an XNADDR.
    const XNADDR *result = NULL;
    if (mPeerAddress != NULL && mPeerAddress->GetType() == AddressXnaddr)
    {

        result = static_cast<XnaddrAddress *>(mPeerAddress)->GetXnaddr();
    }
    else
    if (mPeerLink != NULL && mPeerLink->GetRemoteAddress() != NULL && mPeerLink->GetRemoteAddress()->GetType() == AddressXnaddr)
    {

        result = ((XnaddrAddress *)mPeerLink->GetRemoteAddress())->GetXnaddr();
    }

    return result;
}







GameManagerHostedPlayer::~GameManagerHostedPlayer() {}  // 0x83320840
// 0x83320870
GameManagerHostedPlayerImpl::GameManagerHostedPlayerImpl()
{
    Clear();
}
// 0x833208C8
GameManagerHostedPlayerImpl::~GameManagerHostedPlayerImpl()
{
    if (mAttributeMap != NULL)
    {
        delete mAttributeMap;
        mAttributeMap = NULL;
    }

    Clear();
}
// 0x83320990
void GameManagerHostedPlayerImpl::Clear()
{
    mGame = NULL;
    mPlayer = NULL;
    mHostMigrationOrder = 0;
    mHostMigrationOrderChanged = false;
    mAttributeMap = NULL;
    memset(mTicket, 0, sizeof(mTicket));
    mJoinQueryCount = 0;
    mJoinQueryTimeout = 0;
}

// 0x83320A18
void GameManagerHostedPlayerImpl::Init(GameManagerHostedGameImpl *game, GameManagerPlayerImpl *player, const char *ticket)
{
    mGame = game;
    mPlayer = player;

    // Attributes within the title's player attribute limits; every hosted player's link state still unknown.
    GameManagerParameters *gmParams = ServiceHubImpl::Instance()->GetTitleParameters()->GetGameManagerParams();
    int attribCount, attribKeyMaxSize, attribValueMaxSize;
    gmParams->GetPlayerAttributeLimits(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mAttributeMap = StringMapAttributeMapBase::Create(attribCount, attribKeyMaxSize, attribValueMaxSize);

    mConnectionMap.reserve(mGame->GetMaxPlayerCount());

    HeapLinkedList<GameManagerHostedPlayerImpl> *list = mGame->GetHostedPlayerList();
    void *pos = list->GetHeadPos();
    while (pos != NULL)
    {
        GameManagerHostedPlayerImpl *connPlayer = list->GetNext(pos);
        mConnectionMap[connPlayer->GetPlayerRef()] = GAMEMANAGER_CONNECTION_STATE_UKNOWN;
    }

    mHostMigrationOrder = player->GetPlayerRef();

    Utilities::StringCopy(mTicket, sizeof(mTicket), ticket);
}





/// Kicks the player out of the game, telling it the reason.
// 0x83320BB8
void GameManagerHostedPlayerImpl::Kick(int reason)
{
    mGame->RemovePlayerFromGame(mPlayer, reason, true);
}
// 0x83320BF8
void GameManagerHostedPlayerImpl::TransferHost()
{
    mGame->TransferHost(GetPlayer(), true);
}

/// The player reported its link to another player up.




// 0x83320C48
void GameManagerHostedPlayerImpl::HandleConnectionEstablished(GameManagerPlayerImpl *player)
{
    mConnectionMap[player->GetPlayerRef()] = GAMEMANAGER_CONNECTION_STATE_CONNECTED;
}
// 0x83320CB0
void GameManagerHostedPlayerImpl::HandleConnectionLost(GameManagerPlayerImpl *player)
{
    mConnectionMap[player->GetPlayerRef()] = GAMEMANAGER_CONNECTION_STATE_DISCONNECTED;
}
// 0x83320D18
GameManagerConnectionState GameManagerHostedPlayerImpl::GetConnectionState(int ref) const
{
    ConnectionMapType::const_iterator itr = mConnectionMap.find(ref);
    return (itr != mConnectionMap.end()) ? itr->second : GAMEMANAGER_CONNECTION_STATE_NULL;
}

/// Whether Update has something to send: changed attributes or a changed host migration order.








// 0x83320DA0
bool GameManagerHostedPlayerImpl::IsUpdateRequired() const
{
    return mAttributeMap->IsModified() || mHostMigrationOrderChanged;
}
/// Sends a joined player's changed attributes and host migration order to the theater (UpdatePlayerData, as a
/// response on the theater transactor), then clears the change flags.
// 0x83320E18
void GameManagerHostedPlayerImpl::Update(TheaterService *theaterService, TransactorImpl *theaterTransactor, Transaction *ft)
{
    if (mPlayer->GetPlayerState() != GAMEMANAGER_PLAYER_STATE_JOINED)
        return;

    if (IsUpdateRequired())
    {
        // The theater gets a copy of the attributes (the map keeps changing).
        StringMapAttributeMapBase *copyMap = StringMapAttributeMapBase::Create(mAttributeMap, true);

        theaterService->UpdatePlayerData(ft, mGame->GetLobbyRef(), mGame->GetGameRef(), GetPlayerRef(), copyMap, mHostMigrationOrder);
        theaterTransactor->Respond(ft);
        delete copyMap;
    }

    mAttributeMap->ClearModifiedFlags();
    mHostMigrationOrderChanged = false;
}
// 0x83320FB0
int GameManagerHostedPlayerImpl::SetAttribute(const char *key, const char *value)
{
    return mAttributeMap->SetString(key, value);
}
// 0x83321008
const char *GameManagerHostedPlayerImpl::GetAttribute(const char *key) const
{
    return mAttributeMap->GetString(key);
}
// 0x83321058
void GameManagerHostedPlayerImpl::SetHostMigrationOrder(int order)
{
    mHostMigrationOrder = order;
    mHostMigrationOrderChanged = true;
}

} // namespace Fesl
