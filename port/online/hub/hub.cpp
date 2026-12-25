// port/online/hub/hub.cpp - the PC's Plasma service hub over the port's online client (hub.h, docs/online/README.md).

#include "hub.h"
#include "hub_internal.h"
#include "settings.h"
#include "game/browser.h"
#include "game/chat.h"
#include "game/name.h"
#include "game/turns.h"

#include "netattributes.h"
#include "netmessages.h"
#include "netversion.h"
#include "Util/ByteStream.h"
#include "debug/manager.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/pace.h"

#include <xtl.h>

#include <stdio.h>
#include <string.h>

namespace Sk8Online {

namespace {

/// The one lobby's reference.
const int kLobbyRef = 1;
/// The player reference that names no player: messages "from" it are the reset server's (InboundMessageQueue::Flush).
const int kHostRef = 0;
/// The game's send buffer (OutboundMessageQueue's sSendWriteBuffer): the largest packet of native messages.
const unsigned int kPacketSize = 1199;
/// How long the game may say nothing to the server before the hub says it is still there.
const unsigned long long kBusyInterval = 500;
/// The leave reason of a connection the server closed over its name (sk1net::protocol::leave::KICKED_FOR_NICKNAME).
const uint32_t kKickedForName = 7;
/// The default server, when neither online-config.json nor SK8_ONLINE_SERVER names one.
#if defined(SK8_ONLINE_DEFAULT_SERVER)
const char *const kDefaultServer = SK8_ONLINE_DEFAULT_SERVER;
#else
const char *const kDefaultServer = "127.0.0.1:30181";
#endif

Hub *gHub;
int gEnabled = -1;

}

void TestPlay();

namespace {

unsigned long long Now()
{
    return GetTickCount64();
}

void CopyText(char *out, size_t size, const char *text)
{
    if (size == 0)
        return;
    strncpy(out, text != NULL ? text : "", size - 1);
    out[size - 1] = '\0';
}

/// The server address: SK8_ONLINE_SERVER, else online-config.json's "server" (settings.h), else the build's default.
std::string ServerAddress()
{
    char value[256] = { 0 };
    DWORD n = GetEnvironmentVariableA("SK8_ONLINE_SERVER", value, sizeof(value));
    if (n > 0 && n < sizeof(value))
        return value;
    const std::string server = OnlineSetting(kSettingServer);
    return server.empty() ? std::string(kDefaultServer) : server;
}

/// The game's answer to a join the server refused (Fesl::GAMEMANAGER_ENTRY_FAILURE_*), which picks the error shown.
int EntryFailure(uint32_t reason)
{
    switch (reason)
    {
        case SK1NET_JOIN_FULL:
            return Fesl::GAMEMANAGER_ENTRY_FAILURE_FULL;
        case SK1NET_JOIN_PLAYING:
            return Fesl::GAMEMANAGER_ENTRY_FAILURE_CLOSED;
        case SK1NET_JOIN_PRIVATE:
            return Fesl::GAMEMANAGER_ENTRY_FAILURE_PRIVATE;
        default:
            return Fesl::GAMEMANAGER_ENTRY_FAILURE_RESERVED;
    }
}

/// Packs one native message as the game's OutboundMessageQueue does.
unsigned int Pack(const Sk8::Net::Ptr<Sk8::Net::Message> &message, char *buffer, unsigned int size)
{
    Sk8::ByteStream bs;
    bs.Attach(buffer, size);
    bs << message;
    return bs.HadError() ? 0 : bs.GetPos();
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------
// The users
// ---------------------------------------------------------------------------------------------------------------

PcUser::PcUser(__int64 id, const char *name, int reference, bool local)
    : mId(id), mName(name != NULL ? name : ""), mReference(reference), mLocal(local)
{
}

unsigned int PcUser::GetTitleId() const
{
    return 0x45410813;   // skate.
}

bool PcUser::IsType(Fesl::PlasmaUserSource source) const
{
    return mLocal ? source == Fesl::PLASMA_USER_SOURCE_LOCAL : source == Fesl::PLASMA_USER_SOURCE_GAME_MANAGER_PLAYER;
}

bool PcUser::GetXuid(unsigned __int64 *xuid) const
{
    if (xuid != NULL)
        *xuid = GetXuid();
    return true;
}

unsigned __int64 PcUser::GetXuid() const
{
    // The user id: the game prints XUIDs with %d as it does user ids (see the server's ids), so no high bits.
    return static_cast<unsigned __int64>(mId);
}

Fesl::PlasmaUser *PcUserManager::GetById(__int64 id)
{
    return mHub.UserById(id);
}

Fesl::PlasmaUser *PcUserManager::GetByName(const char *name)
{
    return mHub.UserByName(name);
}

Fesl::PlasmaUser *PcUserManager::GetByXuid(const unsigned __int64 *xuid)
{
    if (xuid == NULL)
        return NULL;
    return mHub.UserById(static_cast<__int64>(*xuid));
}

Fesl::PlasmaUser *PcUserManager::GetByRef(int ref)
{
    return mHub.UserByRef(ref);
}

Fesl::PlasmaUser *PcUserManager::GetLocalUser()
{
    return mHub.LocalUser();
}

const Fesl::PlasmaUser *PcUserManager::GetLocalMasterUser() const
{
    return mHub.LocalUser();
}

// ---------------------------------------------------------------------------------------------------------------
// The game and its players
// ---------------------------------------------------------------------------------------------------------------

PcPlayer::PcPlayer(Hub &hub, PcUser *user, int reference, int slot, bool participant, bool local)
    : mHub(hub), mUser(user), mReference(reference), mSlot(slot), mParticipant(participant), mLocal(local)
{
}

Fesl::GamePlayerType PcPlayer::GetPlayerType() const
{
    return mParticipant ? Fesl::GAME_PLAYER_TYPE_PARTICIPANT : Fesl::GAME_PLAYER_TYPE_OBSERVER;
}

bool PcPlayer::IsHost() const
{
    PcGame *game = mHub.Game();
    return game != NULL && game->GetHostPlayer() == this;
}

int PcPlayer::SendTo(const void *data, unsigned int size, bool, bool)
{
    mHub.SendNativeTo(GetUserId(), data, size);
    return 0;
}

const Fesl::GameManagerConnectionInfo *PcPlayer::GetConnectionInfo() const
{
    PcGame *game = mHub.Game();
    return game != NULL ? game->GetConnectionInfo() : NULL;
}

unsigned int PcConnectionInfo::GetPing() const
{
    return mHub.RoundTrip();
}

PcGame::PcGame(Hub &hub, unsigned int id)
    : mHub(hub), mId(id), mNextReference(1), mConnectionInfo(hub)
{
    char name[32];
    _snprintf(name, sizeof(name), "Game %u", id);
    name[sizeof(name) - 1] = '\0';
    mName = name;
}

PcGame::~PcGame()
{
}

int PcGame::GetLobbyRef() const
{
    return kLobbyRef;
}

bool PcGame::IsRanked() const
{
    return Sk8::Net::GetAttributeValueBool(Sk8::Net::Attribute_IsRanked);
}

Fesl::GameManagerPlayer *PcGame::GetHostPlayer() const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT)
            return mPlayers[i].get();
    }
    return NULL;
}

Fesl::GameManagerPlayer *PcGame::GetLocalPlayer() const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->IsLocalPlayer())
            return mPlayers[i].get();
    }
    return NULL;
}

Fesl::GameManagerPlayer *PcGame::GetPlayerByIndex(unsigned int index) const
{
    return index < mPlayers.size() ? mPlayers[index].get() : NULL;
}

Fesl::GameManagerPlayer *PcGame::GetPlayerByUser(Fesl::PlasmaUser *user) const
{
    return user != NULL ? Find(user->GetUserId()) : NULL;
}

Fesl::GameManagerPlayer *PcGame::GetPlayerByUser(__int64 id) const
{
    return Find(id);
}

Fesl::GameManagerPlayer *PcGame::GetPlayerByName(const char *name) const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (name != NULL && strcmp(mPlayers[i]->GetName(), name) == 0)
            return mPlayers[i].get();
    }
    return NULL;
}

Fesl::GameManagerPlayer *PcGame::GetPlayerByRef(int reference) const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetPlayerRef() == reference)
            return mPlayers[i].get();
    }
    return NULL;
}

Fesl::GameManagerPlayer *PcGame::GetPlayerBySlotId(int slot) const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetSlotId() == slot)
            return mPlayers[i].get();
    }
    return NULL;
}

unsigned int PcGame::GetPlayerTypeCount(Fesl::GamePlayerType type) const
{
    unsigned int count = 0;
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetPlayerType() == type)
            ++count;
    }
    return count;
}

unsigned int PcGame::GetPlayerTypeCapacity(Fesl::GamePlayerType type) const
{
    return type == Fesl::GAME_PLAYER_TYPE_PARTICIPANT ? GetMaxPlayerCount() : 0;
}

unsigned int PcGame::GetMaxPlayerCount() const
{
    const int max = atoi(mAttributes[Sk8::Net::Attribute_MaxPlayers].c_str());
    return max > 0 && max <= SK1NET_MAX_PLAYERS ? static_cast<unsigned int>(max) : SK1NET_MAX_PLAYERS;
}

int PcGame::SendToHost(const void *data, unsigned int size, bool, bool)
{
    mHub.SendNative(data, size);
    return 0;
}

void PcGame::LeaveGame()
{
    mHub.Leave();
}

PcPlayer *PcGame::Add(PcUser *user, int slot, bool participant, bool local)
{
    PcPlayer *existing = Find(user->GetUserId());
    if (existing != NULL)
        return existing;
    mPlayers.push_back(std::unique_ptr<PcPlayer>(new PcPlayer(mHub, user, mNextReference++, slot, participant, local)));
    return mPlayers.back().get();
}

void PcGame::Remove(__int64 id)
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetUserId() == id)
        {
            mPlayers.erase(mPlayers.begin() + i);
            return;
        }
    }
}

PcPlayer *PcGame::Find(__int64 id) const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetUserId() == id)
            return mPlayers[i].get();
    }
    return NULL;
}

int PcGame::IndexOf(__int64 id) const
{
    for (size_t i = 0; i < mPlayers.size(); ++i)
    {
        if (mPlayers[i]->GetUserId() == id)
            return static_cast<int>(i);
    }
    return -1;
}

void PcGame::SetAttributes(const char *const *attributes)
{
    for (int i = 0; i < SK1NET_ATTRIBUTES; ++i)
        mAttributes[i] = attributes[i] != NULL ? attributes[i] : "";
}

void PcGameManager::AddListener(Fesl::GameManagerListener *listener)
{
    mListeners.push_back(listener);
}

void PcGameManager::RemoveListener(Fesl::GameManagerListener *listener)
{
    for (size_t i = 0; i < mListeners.size(); ++i)
    {
        if (mListeners[i] == listener)
        {
            mListeners.erase(mListeners.begin() + i);
            return;
        }
    }
}

void PcGameManager::JoinGame(int, int game, const Fesl::AttributeMap *, Fesl::GamePlayerType type)
{
    mHub.Join(static_cast<unsigned int>(game), type == Fesl::GAME_PLAYER_TYPE_PARTICIPANT);
}

// Joining by name, user or XUID needs the friends and invites the PC does not have: no such game.
void PcGameManager::JoinGame(const char *, const Fesl::AttributeMap *, Fesl::GamePlayerType)
{
    FailJoin();
}

void PcGameManager::JoinGame(__int64, const Fesl::AttributeMap *, Fesl::GamePlayerType)
{
    FailJoin();
}

void PcGameManager::JoinGame(const unsigned __int64 &, const Fesl::AttributeMap *, Fesl::GamePlayerType)
{
    FailJoin();
}

void PcGameManager::CreateGame(const Fesl::GameManagerCreateGameParams *)
{
    FailJoin();
}

void PcGameManager::CreateGameEx(const Fesl::GameManagerCreateGameParamsEx *)
{
    FailJoin();
}

void PcGameManager::FailJoin()
{
    Hub *hub = &mHub;
    mHub.Later([hub]() {
        std::vector<Fesl::GameManagerListener *> listeners = hub->Manager().Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnGameJoined(NULL, Fesl::GAMEMANAGER_ERR_GAME_NOT_FOUND, 0, NULL);
    });
}

bool PcGameManager::IsJoining() const
{
    return mHub.Joining();
}

Fesl::GameManagerGame *PcGameManager::GetGame() const
{
    return mHub.Game();
}

// ---------------------------------------------------------------------------------------------------------------
// The game browser
// ---------------------------------------------------------------------------------------------------------------

PcGameBrowserGame::PcGameBrowserGame(Hub &hub, const Sk1NetGame &game)
    : mHub(hub), mId(game.game), mAttributeMap(NULL), mParticipants(game.participants), mObservers(game.observers),
      mMaxParticipants(game.max_participants)
{
    char name[32];
    _snprintf(name, sizeof(name), "Game %u", game.game);
    name[sizeof(name) - 1] = '\0';
    mName = name;
    mAttributeMap = Fesl::AttributeMap::Create(SK1NET_ATTRIBUTES, Sk8::Net::MAX_ATTRIBUTE_NAME_SIZE, Sk8::Net::MAX_ATTRIBUTE_VALUE_SIZE);
    for (int i = 0; i < SK1NET_ATTRIBUTES; ++i)
    {
        mAttributes[i] = game.attributes[i] != NULL ? game.attributes[i] : "";
        if (mAttributeMap != NULL)
            mAttributeMap->SetString(Sk8::Net::GetAttributeName(static_cast<Sk8::Net::AttributeType>(i)), mAttributes[i].c_str());
    }
}

PcGameBrowserGame::~PcGameBrowserGame()
{
    if (mAttributeMap != NULL)
        Fesl::AttributeMap::Destroy(mAttributeMap);
}

int PcGameBrowserGame::GetLobbyRef() const
{
    return kLobbyRef;
}

const char *PcGameBrowserGame::GetGameProtocolVersion() const
{
    return Sk8::Net::GetProtocolVersion();
}

unsigned int PcGameBrowserGame::GetPlayerTypeCapacity(Fesl::GamePlayerType type) const
{
    return type == Fesl::GAME_PLAYER_TYPE_PARTICIPANT ? mMaxParticipants : 0;
}

unsigned int PcGameBrowserGame::GetPlayerTypeCount(Fesl::GamePlayerType type) const
{
    return type == Fesl::GAME_PLAYER_TYPE_PARTICIPANT ? mParticipants : mObservers;
}

int PcGameBrowserGame::GetPing() const
{
    return static_cast<int>(mHub.RoundTrip());
}

const char *PcGameBrowserGame::GetAttribute(const char *name) const
{
    if (name == NULL)
        return NULL;
    const Sk8::Net::AttributeType type = Sk8::Net::GetAttribute(name);
    return type < Sk8::Net::Attribute_Count ? mAttributes[type].c_str() : NULL;
}

void PcGameBrowserGame::LookupPlayersAndDetails()
{
    Hub *hub = &mHub;
    PcGameBrowserGame *self = this;
    mHub.Later([hub, self]() {
        std::vector<Fesl::GameBrowserListener *> listeners = hub->Browser().Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnLookupPlayersAndDetailsComplete(self, Fesl::ERR_OK);
    });
}

Fesl::GameBrowserGame *PcGameList::GetGameByIndex(int index) const
{
    return index >= 0 && index < static_cast<int>(mGames.size()) ? mGames[index].get() : NULL;
}

Fesl::GameBrowserGame *PcGameList::GetGameByRef(int reference) const
{
    for (size_t i = 0; i < mGames.size(); ++i)
    {
        if (mGames[i]->GetGameRef() == reference)
            return mGames[i].get();
    }
    return NULL;
}

int PcLobby::GetLobbyRef() const
{
    return kLobbyRef;
}

void PcLobby::UpdateGameList(bool, bool notFull, bool, bool, int, const Fesl::AttributeMap *attributes, const char *, const char *, __int64 *, unsigned int, const char **, unsigned int, int, int)
{
    mHub.ListGames(attributes, notFull);
}

int PcPingSite::GetLatency() const
{
    return static_cast<int>(mHub.RoundTrip()) + mExtraLatency;
}

void PcGameBrowser::AddListener(Fesl::GameBrowserListener *listener)
{
    mListeners.push_back(listener);
}

void PcGameBrowser::RemoveListener(Fesl::GameBrowserListener *listener)
{
    for (size_t i = 0; i < mListeners.size(); ++i)
    {
        if (mListeners[i] == listener)
        {
            mListeners.erase(mListeners.begin() + i);
            return;
        }
    }
}

void PcGameBrowser::UpdateLobbyList(bool, bool, bool, bool, unsigned int, const Fesl::AttributeMap *, const char *, const char *, __int64 *, unsigned int, const char **, unsigned int)
{
    Hub *hub = &mHub;
    mHub.Later([hub]() {
        std::vector<Fesl::GameBrowserListener *> listeners = hub->Browser().Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnLobbyList(Fesl::ERR_OK);
    });
}

Fesl::GameBrowserLobby *PcGameBrowser::GetLobbyByIndex(int index) const
{
    return index == 0 ? const_cast<PcLobby *>(&mLobby) : NULL;
}

Fesl::GameBrowserLobby *PcGameBrowser::GetLobbyByRef(int lr) const
{
    return lr == kLobbyRef ? const_cast<PcLobby *>(&mLobby) : NULL;
}

// A game is looked up by its player (friends, Skate TV of a friend): the PC has no friends to look up.
void PcGameBrowser::LookupGame(int, int)
{
    LookupFailed();
}

void PcGameBrowser::LookupGame(const char *)
{
    LookupFailed();
}

void PcGameBrowser::LookupGame(__int64)
{
    LookupFailed();
}

void PcGameBrowser::LookupGame(const unsigned __int64 &)
{
    LookupFailed();
}

void PcGameBrowser::LookupFailed()
{
    Hub *hub = &mHub;
    mHub.Later([hub]() {
        std::vector<Fesl::GameBrowserListener *> listeners = hub->Browser().Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnLookupGameComplete(NULL, NULL, Fesl::GAMEBROWSER_ERR_GAME_NOT_FOUND);
    });
}

Fesl::GameBrowserGame *PcGameBrowser::GetGameByRef(int lr, int gr) const
{
    if (lr != kLobbyRef)
        return NULL;
    return const_cast<PcLobby &>(mLobby).Games().GetGameByRef(gr);
}

Fesl::GameBrowserPingSite *PcGameBrowser::GetPingSiteByIndex(unsigned int index) const
{
    if (index == 0)
        return const_cast<PcPingSite *>(&mPingSite);
    return index == 1 ? const_cast<PcPingSite *>(&mSpareSite) : NULL;
}

void PcGameBrowser::StartPlayNow(Fesl::PlayNowOptions *options)
{
    mHub.PlayNow(options);
}

void PcGameBrowser::CancelPlayNow()
{
    mHub.CancelPlayNow();
}

// ---------------------------------------------------------------------------------------------------------------
// The recent players
// ---------------------------------------------------------------------------------------------------------------

void PcAssociationList::Add(const Fesl::Owner *associates, unsigned int count)
{
    for (unsigned int i = 0; i < count && associates != NULL; ++i)
    {
        if (!IsAssociate(&associates[i]))
            mOwners.push_back(associates[i]);
    }
    while (mOwners.size() > static_cast<size_t>(GetMaxSize()))
        mOwners.erase(mOwners.begin());
    if (mChanged)
        mChanged(1);
}

void PcAssociationList::Delete(const Fesl::Owner *associates, unsigned int count)
{
    for (unsigned int i = 0; i < count && associates != NULL; ++i)
    {
        for (size_t j = 0; j < mOwners.size(); ++j)
        {
            if (mOwners[j].GetId() == associates[i].GetId())
            {
                mOwners.erase(mOwners.begin() + j);
                break;
            }
        }
    }
    if (mChanged)
        mChanged(2);
}

void PcAssociationList::DeleteAll()
{
    mOwners.clear();
    if (mChanged)
        mChanged(2);
}

bool PcAssociationList::IsAssociate(const Fesl::Owner *associate) const
{
    for (size_t i = 0; i < mOwners.size(); ++i)
    {
        if (associate != NULL && mOwners[i].GetId() == associate->GetId())
            return true;
    }
    return false;
}

const Fesl::Owner *PcAssociationList::GetByIndex(unsigned int index) const
{
    return index < mOwners.size() ? &mOwners[index] : NULL;
}

PcAssociationManager::PcAssociationManager(Hub &hub) : mHub(hub), mSubscribed(false)
{
    PcAssociationManager *self = this;
    mList.mChanged = [self](int kind) {
        Hub *hub = &self->mHub;
        hub->Later([self, kind]() {
            std::vector<Fesl::AssociationManagerListener *> listeners = self->mListeners;
            for (size_t i = 0; i < listeners.size(); ++i)
            {
                if (kind == 1)
                    listeners[i]->OnAssociationsAdded(&self->mList, NULL, Fesl::ERR_OK);
                else
                    listeners[i]->OnAssociationsDeleted(&self->mList, NULL, Fesl::ERR_OK);
            }
        });
    };
}

void PcAssociationManager::AddListener(Fesl::AssociationManagerListener *listener)
{
    mListeners.push_back(listener);
}

void PcAssociationManager::RemoveListener(Fesl::AssociationManagerListener *listener)
{
    for (size_t i = 0; i < mListeners.size(); ++i)
    {
        if (mListeners[i] == listener)
        {
            mListeners.erase(mListeners.begin() + i);
            return;
        }
    }
}

void PcAssociationManager::SubscribeList(const Fesl::AssociationListType *type)
{
    mSubscribed = true;
    mList.SetType(type);
    PcAssociationManager *self = this;
    mHub.Later([self]() {
        std::vector<Fesl::AssociationManagerListener *> listeners = self->mListeners;
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnListLoaded(&self->mList, Fesl::ERR_OK);
    });
}

Fesl::AssociationList *PcAssociationManager::GetAssociationListByIndex(unsigned int index) const
{
    return mSubscribed && index == 0 ? &mList : NULL;
}

Fesl::AssociationList *PcAssociationManager::GetAssociationListByType(const Fesl::AssociationListType *, const Fesl::Owner *) const
{
    return mSubscribed ? &mList : NULL;
}

// ---------------------------------------------------------------------------------------------------------------
// The connection and the service hub
// ---------------------------------------------------------------------------------------------------------------

void PcConnection::AddListener(Fesl::ConnectionListener *listener)
{
    mListeners.push_back(listener);
}

void PcConnection::RemoveListener(Fesl::ConnectionListener *listener)
{
    for (size_t i = 0; i < mListeners.size(); ++i)
    {
        if (mListeners[i] == listener)
        {
            mListeners.erase(mListeners.begin() + i);
            return;
        }
    }
}

Fesl::ConnectionStatus PcConnection::GetStatus() const
{
    return mHub.Status();
}

void PcConnection::Connect(const Fesl::ConnectionParameters *)
{
    mHub.Connect();
}

void PcConnection::CancelLoginToEA()
{
    mHub.Disconnect(true);
}

void PcConnection::Disconnect(Fesl::GoodbyeReason, const char *)
{
    mHub.Disconnect(true);
}

const Fesl::FeslDateTime *PcConnection::GetServerTimeUTC()
{
    if (mHub.Status() != Fesl::CONNECTION_READY)
        return NULL;
    mServerTime.SetDate(mHub.ServerTime());
    return &mServerTime;
}

Fesl::AccountService *PcServiceHub::GetAccountService() { return &mHub.Accounts(); }
Fesl::BlobService *PcServiceHub::GetBlobService() { return &mHub.Blobs(); }
Fesl::GameSummaryService *PcServiceHub::GetGameSummaryService() { return &mHub.GameSummaries(); }
Fesl::HTTPFileService *PcServiceHub::GetHTTPFileService() { return &mHub.HttpFiles(); }
Fesl::RankingService *PcServiceHub::GetRankingService() { return &mHub.Ranking(); }
Fesl::RecordService *PcServiceHub::GetRecordService() { return &mHub.Records(); }
Fesl::GameBrowser *PcServiceHub::GetGameBrowser() { return &mHub.Browser(); }
Fesl::GameManager *PcServiceHub::GetGameManager() { return &mHub.Manager(); }
Fesl::Communicator *PcServiceHub::GetCommunicator() { return &mHub.Communicator(); }
Fesl::AssociationManager *PcServiceHub::GetAssociationManager() { return &mHub.Associations(); }
Fesl::PlasmaUserManager *PcServiceHub::GetPlasmaUserManager() { return &mHub.Users(); }

// ---------------------------------------------------------------------------------------------------------------
// The hub
// ---------------------------------------------------------------------------------------------------------------

Hub::Hub(Fesl::ServiceHub *sdkHub)
    : mServiceHub(*this, sdkHub), mConnection(*this), mUsers(*this), mBrowser(*this), mManager(*this), mAssociations(*this),
      mTransactor(*this), mBlobs(mTransactor), mRanking(mTransactor), mRecords(mTransactor), mAccounts(mTransactor),
      mGameSummaries(mTransactor), mHttpFiles(mTransactor), mClient(NULL), mStatus(Fesl::CONNECTION_NONE), mWasReady(false),
      mServerTime(0), mServerTimeAt(0), mReadyAt(0), mRoundTrip(0), mLastSent(0), mNextUserRef(1), mJoining(false), mLeaving(false),
      mPlayNow(false), mInfiniteRounds(false), mVersionRefused(false)
{
}

Hub::~Hub()
{
    if (mClient != NULL)
        sk1net_destroy(mClient);
}

void Hub::Connect()
{
    if (mClient != NULL)
        return;
    mVersionRefused = false;
    const std::string server = ServerAddress();
    const std::string nickname = OnlineName();
    if (nickname.empty())
    {
        sk8pc::Logf("[online] not signing in: no online name\n");
        Hub *hub = this;
        Later([hub]() {
            std::vector<Fesl::ConnectionListener *> listeners = hub->mConnection.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnConnectionFail(Fesl::CONN_ERR_CONNECT_FAILED);
        });
        return;
    }
    char build[16];
    sk1net_build_id(build, sizeof(build));
    sk8pc::Logf("[online] signing in to %s as %s (version %s, build %s)\n", server.c_str(), nickname.c_str(), sk1net_version(), build);
    mClient = sk1net_connect(server.c_str(), nickname.c_str(), Sk8::GetGameVersionString());
    mStatus = Fesl::CONNECTION_CONNECTING;
    mWasReady = false;
    mLastSent = Now();
}

void Hub::Disconnect(bool tell)
{
    if (mClient == NULL)
        return;
    sk1net_destroy(mClient);
    mClient = NULL;
    mStatus = Fesl::CONNECTION_NONE;
    mTransactor.Disconnected();
    if (mGame)
    {
        mRetired.push_back(std::move(mGame));
        mJoining = false;
        mLeaving = false;
    }
    sk8pc::Logf("[online] signed out\n");
    if (tell)
    {
        Hub *hub = this;
        Later([hub]() {
            std::vector<Fesl::ConnectionListener *> listeners = hub->mConnection.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnConnectionDisconnect();
        });
    }
}

__int64 Hub::ServerTime() const
{
    return mServerTime + static_cast<__int64>((Now() - mServerTimeAt) / 1000);
}

PcUser *Hub::UserById(__int64 id)
{
    if (mLocalUser && mLocalUser->GetUserId() == id)
        return mLocalUser.get();
    std::map<__int64, std::unique_ptr<PcUser> >::iterator it = mUserCache.find(id);
    return it != mUserCache.end() ? it->second.get() : NULL;
}

PcUser *Hub::UserByName(const char *name)
{
    if (name == NULL)
        return NULL;
    if (mLocalUser && strcmp(mLocalUser->GetUsername(), name) == 0)
        return mLocalUser.get();
    for (std::map<__int64, std::unique_ptr<PcUser> >::iterator it = mUserCache.begin(); it != mUserCache.end(); ++it)
    {
        if (strcmp(it->second->GetUsername(), name) == 0)
            return it->second.get();
    }
    return NULL;
}

PcUser *Hub::UserByRef(int ref)
{
    if (mLocalUser && mLocalUser->GetReference() == ref)
        return mLocalUser.get();
    for (std::map<__int64, std::unique_ptr<PcUser> >::iterator it = mUserCache.begin(); it != mUserCache.end(); ++it)
    {
        if (it->second->GetReference() == ref)
            return it->second.get();
    }
    return NULL;
}

PcUser *Hub::UserFor(__int64 id, const char *name)
{
    PcUser *user = UserById(id);
    if (user != NULL)
    {
        if (user != mLocalUser.get() && name != NULL)
            user->SetName(name);
        return user;
    }
    std::unique_ptr<PcUser> created(new PcUser(id, name, mNextUserRef++, false));
    user = created.get();
    mUserCache[id] = std::move(created);
    return user;
}

void Hub::Join(unsigned int game, bool participant)
{
    if (mClient == NULL)
        return;
    mJoining = true;
    sk1net_join_game(mClient, game, participant ? 1 : 0);
}

void Hub::Leave()
{
    if (mClient == NULL || !mGame)
        return;
    mLeaving = true;
    sk1net_leave_game(mClient);
}

void Hub::StoreRecipe(const void *data, unsigned int size)
{
    if (mClient != NULL)
        sk1net_store_recipe(mClient, data, size);
}

void Hub::ListGames(const Fesl::AttributeMap *attributes, bool notFull)
{
    if (mClient == NULL)
        return;
    // The game's lists filter by one attribute at most (InputEvent_EnumGames).
    char key[64] = { 0 };
    char value[64] = { 0 };
    int hasFilter = 0;
    unsigned int attribute = 0;
    if (attributes != NULL)
    {
        void *position = attributes->GetFirstKeyPos();
        if (attributes->GetNextKey(position, key, sizeof(key)) && attributes->GetString(key, value, sizeof(value)))
        {
            const Sk8::Net::AttributeType type = Sk8::Net::GetAttribute(key);
            if (type < Sk8::Net::Attribute_Count)
            {
                hasFilter = 1;
                attribute = static_cast<unsigned int>(type);
            }
        }
    }
    sk1net_list_games(mClient, hasFilter, attribute, value, notFull ? 0 : 1);
}

void Hub::PlayNow(Fesl::PlayNowOptions *options)
{
    if (mClient == NULL || options == NULL)
    {
        Hub *hub = this;
        Later([hub]() {
            std::vector<Fesl::GameBrowserListener *> listeners = hub->mBrowser.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnPlayNowCancelled(0, Fesl::PLAYNOW_CANCEL_NO_SERVER, NULL);
        });
        return;
    }

    // PlayNowManager::SetupOptions: a search of existing games finds a server; a creation resets a server for this
    // player alone; any other reset is a search for a free server for a pool of players.
    uint32_t kind = SK1NET_SEARCH_FIND_SERVER;
    if (options->GetSessionType() == Fesl::PlayNowOptions::SESSION_TYPE_FIND_SERVER)
        kind = SK1NET_SEARCH_FIND_EXISTING_GAME;
    else if (options->GetPoolMaxPlayers() <= 1)
        kind = SK1NET_SEARCH_CREATE_GAME;

    // Ranked games have no leaderboards here: every search is for unranked games.
    std::vector<std::string> texts;
    texts.reserve(512);
    std::vector<Sk1NetFilter> filters;
    options->ResetFilterIterator();
    for (Fesl::PlayNowFilter *filter = options->GetNextFilter(); filter != NULL; filter = options->GetNextFilter())
    {
        const Sk8::Net::AttributeType type = Sk8::Net::GetAttribute(filter->GetMatchingGameAttrib());
        filter->ResetValueIterator();
        const char *value = filter->GetNextValue();
        if (type < Sk8::Net::Attribute_Count && value != NULL)
        {
            texts.push_back(type == Sk8::Net::Attribute_IsRanked ? "false" : value);
            Sk1NetFilter out = { static_cast<uint32_t>(type), NULL };
            filters.push_back(out);
        }
    }

    struct Preference
    {
        uint32_t attribute;
        uint32_t weight;
        size_t value;
        std::vector<size_t> labels;
        std::vector<float> fits;
    };
    std::vector<Preference> preferences;
    options->ResetStringPreferenceIterator();
    for (Fesl::PlayNowStringPreference *preference = options->GetNextStringPreference(); preference != NULL; preference = options->GetNextStringPreference())
    {
        const Sk8::Net::AttributeType type = Sk8::Net::GetAttribute(preference->GetMatchingGameAttrib());
        preference->ResetValueIterator();
        const char *value = preference->GetNextValue();
        if (type >= Sk8::Net::Attribute_Count || value == NULL)
            continue;
        Preference out;
        out.attribute = static_cast<uint32_t>(type);
        out.weight = preference->GetWeight();
        out.value = texts.size();
        texts.push_back(value);
        preference->ResetLabelIterator();
        for (const char *label = preference->GetNextLabel(); label != NULL; label = preference->GetNextLabel())
        {
            out.labels.push_back(texts.size());
            texts.push_back(label);
            out.fits.push_back(preference->GetFit(value, label));
        }
        preferences.push_back(out);
    }

    std::vector<Sk1NetNumber> numbers;
    options->ResetIntegerPreferenceIterator();
    for (Fesl::PlayNowIntegerPreference *preference = options->GetNextIntegerPreference(); preference != NULL; preference = options->GetNextIntegerPreference())
    {
        const Sk8::Net::AttributeType type = Sk8::Net::GetAttribute(preference->GetMatchingGameAttrib());
        if (type < Sk8::Net::Attribute_Count)
        {
            Sk1NetNumber out = { static_cast<uint32_t>(type), preference->GetValue() };
            numbers.push_back(out);
        }
    }

    // The texts no longer move: point at them.
    size_t next = 0;
    for (size_t i = 0; i < filters.size(); ++i)
        filters[i].value = texts[next++].c_str();
    std::vector<std::vector<const char *> > labelPointers(preferences.size());
    std::vector<Sk1NetPreference> outPreferences;
    for (size_t i = 0; i < preferences.size(); ++i)
    {
        for (size_t j = 0; j < preferences[i].labels.size(); ++j)
            labelPointers[i].push_back(texts[preferences[i].labels[j]].c_str());
        Sk1NetPreference out;
        out.attribute = preferences[i].attribute;
        out.value = texts[preferences[i].value].c_str();
        out.weight = preferences[i].weight;
        out.labels = labelPointers[i].empty() ? NULL : &labelPointers[i][0];
        out.fits = preferences[i].fits.empty() ? NULL : &preferences[i].fits[0];
        out.label_count = static_cast<uint32_t>(preferences[i].labels.size());
        outPreferences.push_back(out);
    }

    sk1net_play_now(mClient, kind, filters.empty() ? NULL : &filters[0], static_cast<uint32_t>(filters.size()),
                    outPreferences.empty() ? NULL : &outPreferences[0], static_cast<uint32_t>(outPreferences.size()),
                    numbers.empty() ? NULL : &numbers[0], static_cast<uint32_t>(numbers.size()), options->GetPoolMaxPlayers());
    mPlayNow = true;

    Hub *hub = this;
    Later([hub]() {
        std::vector<Fesl::GameBrowserListener *> listeners = hub->mBrowser.Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnPlayNowStarted(0);
    });
}

void Hub::ListLobbies()
{
    if (mClient != NULL)
        sk1net_list_lobbies(mClient);
}

void Hub::JoinLobby(unsigned int game)
{
    if (mClient != NULL)
        sk1net_join_lobby(mClient, game);
}

bool Hub::Rename(const std::string &name)
{
    if (mClient == NULL || mStatus != Fesl::CONNECTION_READY)
        return false;
    sk1net_rename(mClient, name.c_str());
    return true;
}

void Hub::SetInfiniteRounds(bool on)
{
    if (mClient == NULL || !mGame)
        return;
    sk8pc::Logf("[online] asking for infinite rounds %s\n", on ? "on" : "off");
    sk1net_challenge_option(mClient, SK1NET_OPTION_INFINITE_ROUNDS, on ? 1u : 0u);
    // The server tells every member, this game too; a change it does not take comes back as the room's value.
    mInfiniteRounds = on;
}

void Hub::EndChallenge()
{
    if (mClient == NULL || !mGame)
        return;
    sk8pc::Logf("[online] ending the challenge for everyone\n");
    sk1net_end_challenge(mClient);
}

void Hub::ChallengeOption(const Sk1NetEvent &event)
{
    if (!mGame || event.value32[0] != SK1NET_OPTION_INFINITE_ROUNDS)
        return;
    const bool on = event.value32[1] != 0;
    const bool announced = event.value32[2] != 0;
    sk8pc::Logf("[online] infinite rounds %s%s\n", on ? "on" : "off", announced ? " (the host changed it)" : "");
    mInfiniteRounds = on;
    if (announced)
        ChatNotice(on ? "The host has enabled infinite rounds." : "The host has disabled infinite rounds.");
}

void Hub::CancelPlayNow()
{
    if (!mPlayNow)
        return;
    mPlayNow = false;
    if (mClient != NULL)
        sk1net_cancel_play_now(mClient);
    Hub *hub = this;
    Later([hub]() {
        std::vector<Fesl::GameBrowserListener *> listeners = hub->mBrowser.Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnPlayNowCancelled(0, Fesl::PLAYNOW_CANCEL_USER, NULL);
    });
}

/// The native messages the game sends its reset server, each as the client's message of it.
void Hub::SendNative(const void *data, unsigned int size)
{
    if (mClient == NULL || data == NULL || size == 0)
        return;
    Sk8::ByteStream bs;
    bs.Attach(static_cast<char *>(const_cast<void *>(data)), size);
    while (bs.GetPos() != bs.GetSize())
    {
        Sk8::Net::Ptr<Sk8::Net::Message> message;
        bs >> message;
        if (bs.HadError() || !message)
            break;
        mLastSent = Now();
        switch (message->GetType())
        {
            case Sk8::Net::MT_GameLoadDone:
                sk1net_load_done(mClient);
                break;
            case Sk8::Net::MT_GameLoadRequest:
                sk1net_load_request(mClient, Sk8::Net::CastPtr<Sk8::Net::Message_GameLoadRequest>(message)->mRequestNumber);
                break;
            case Sk8::Net::MT_GameRecipeRequest:
                sk1net_recipe_request(mClient, static_cast<uint64_t>(Sk8::Net::CastPtr<Sk8::Net::Message_GameRecipeRequest>(message)->mPeerId));
                break;
            case Sk8::Net::MT_GameRequest:
            {
                Sk8::Net::CastPtr<Sk8::Net::Message_GameRequest> request(message);
                sk1net_game_request(mClient, request->mRequest, request->mValue);
                break;
            }
            case Sk8::Net::MT_GameRequestChange:
            {
                Sk8::Net::CastPtr<Sk8::Net::Message_GameRequestChange> change(message);
                sk1net_request_change(mClient, static_cast<uint32_t>(change->mChallengeType), change->mChallengeKey);
                break;
            }
            case Sk8::Net::MT_GameResetAttributes:
            {
                Sk8::Net::CastPtr<Sk8::Net::Message_GameResetAttributes> reset(message);
                const char *attributes[SK1NET_ATTRIBUTES];
                for (int i = 0; i < SK1NET_ATTRIBUTES; ++i)
                {
                    reset->mAttributes[i][sizeof(reset->mAttributes[i]) - 1] = '\0';
                    attributes[i] = reset->mAttributes[i];
                }
                sk1net_reset_attributes(mClient, attributes);
                break;
            }
            case Sk8::Net::MT_GameComplete:
                sk1net_complete(mClient);
                break;
            case Sk8::Net::MT_GameResults:
            {
                Sk8::Net::CastPtr<Sk8::Net::Message_GameResults> results(message);
                sk1net_results(mClient, results->mEventTime, results->mScore, results->mFinishReason, results->mRanking);
                break;
            }
            case Sk8::Net::MT_Broadcast:
            {
                Sk8::Net::CastPtr<Sk8::Net::Message_Broadcast> relay(message);
                char packet[kPacketSize];
                const unsigned int length = relay->mMessage ? Pack(relay->mMessage, packet, sizeof(packet)) : 0;
                if (length != 0)
                    sk1net_broadcast(mClient, packet, length);
                break;
            }
            case Sk8::Net::MT_GameSync:
                // The lockstep's commands: the PC's online games send replay frames instead (game/).
                break;
            default:
                sk8pc::Logf("[online] the reset server takes no %s message: dropped\n", message->GetName());
                break;
        }
    }
}

/// A native message for one other player: the host's kick (Net::KickPlayer) is the only one the game sends.
void Hub::SendNativeTo(__int64 peer, const void *data, unsigned int size)
{
    if (mClient == NULL || !mGame || data == NULL || size == 0)
        return;
    Sk8::ByteStream bs;
    bs.Attach(static_cast<char *>(const_cast<void *>(data)), size);
    while (bs.GetPos() != bs.GetSize())
    {
        Sk8::Net::Ptr<Sk8::Net::Message> message;
        bs >> message;
        if (bs.HadError() || !message)
            break;
        Sk8::Net::CastPtr<Sk8::Net::Message_GameRequest> request(message);
        const int index = mGame->IndexOf(peer);
        if (request && request->mRequest == Sk8::Net::Request_KickPlayer && index >= 0)
            sk1net_game_request(mClient, Sk8::Net::Request_KickPlayer, static_cast<uint32_t>(index));
        else
            sk8pc::Logf("[online] %s for one player: dropped\n", message->GetName());
    }
}

/// Hands a packet to the game manager's listeners as a received one (InboundMessageQueue::OnReceive).
void Hub::Deliver(const void *data, unsigned int size, int from)
{
    if (data == NULL || size == 0)
        return;
    std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
    for (size_t i = 0; i < listeners.size(); ++i)
        listeners[i]->OnReceive(from, static_cast<const char *>(data), size, false);
}

void Hub::DeliverFromHost(const void *message)
{
    const Sk8::Net::Ptr<Sk8::Net::Message> &ptr = *static_cast<const Sk8::Net::Ptr<Sk8::Net::Message> *>(message);
    char packet[kPacketSize + 1024];
    const unsigned int length = Pack(ptr, packet, sizeof(packet));
    if (length != 0)
        Deliver(packet, length, kHostRef);
}

void Hub::Connected(const Sk1NetEvent &event)
{
    mServerTime = static_cast<__int64>(event.value64[0]);
    mServerTimeAt = Now();
    mReadyAt = mServerTimeAt;
    mLocalUser.reset(new PcUser(static_cast<__int64>(event.user_id), OnlineName().c_str(), mNextUserRef++, true));
    mStatus = Fesl::CONNECTION_READY;
    mWasReady = true;
    sk8pc::Logf("[online] signed in as %s (%lld)\n", mLocalUser->GetUsername(), static_cast<long long>(event.user_id));
    std::vector<Fesl::ConnectionListener *> listeners = mConnection.Listeners();
    for (size_t i = 0; i < listeners.size(); ++i)
        listeners[i]->OnConnectionReady(NULL);
}

void Hub::ConnectionEnded(const Sk1NetEvent &event)
{
    const bool wasReady = mWasReady;
    TurnsReset();
    ChatReset();
    mInfiniteRounds = false;
    sk8pc::Logf("[online] connection ended (%u, reason %u%s%s)\n", event.value32[0], event.value32[1],
                event.attributes[0] != NULL && event.attributes[0][0] != '\0' ? ": " : "", event.attributes[0] != NULL ? event.attributes[0] : "");
    if (event.value32[0] == SK1NET_DISCONNECT_CLOSED && event.value32[1] == kKickedForName)
        NameRefusedAtSignIn();
    if (event.value32[0] == SK1NET_DISCONNECT_REFUSED && (event.value32[1] == SK1NET_REFUSED_PROTOCOL || event.value32[1] == SK1NET_REFUSED_BUILD))
    {
        sk8pc::Logf("[online] the server is of another version than this game (%s)\n", sk1net_version());
        mVersionRefused = true;
    }
    if (mGame)
    {
        std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
        for (size_t i = 0; i < listeners.size(); ++i)
            listeners[i]->OnGameDisconnected(static_cast<int>(event.value32[1]));
    }
    Disconnect(false);
    std::vector<Fesl::ConnectionListener *> listeners = mConnection.Listeners();
    for (size_t i = 0; i < listeners.size(); ++i)
    {
        if (wasReady)
            listeners[i]->OnConnectionLost(Fesl::CONN_ERR_DISCONNECTED);
        else
            listeners[i]->OnConnectionFail(Fesl::CONN_ERR_CONNECT_FAILED);
    }
}

void Hub::GameJoined(const Sk1NetEvent &event)
{
    mJoining = false;
    if (mGame)
        mRetired.push_back(std::move(mGame));
    ChatReset();
    // A room's Challenge Options start off; the server tells a joining player those the room has on.
    mInfiniteRounds = false;
    mGame.reset(new PcGame(*this, event.value32[0]));
    mGame->SetAttributes(event.attributes);
    for (uint32_t i = 0; i < event.player_count; ++i)
    {
        const Sk1NetPlayer &player = event.players[i];
        const bool local = mLocalUser && static_cast<__int64>(player.user_id) == mLocalUser->GetUserId();
        PcUser *user = local ? mLocalUser.get() : UserFor(static_cast<__int64>(player.user_id), player.name);
        mGame->Add(user, static_cast<int>(player.slot), player.participant != 0, local);
    }
    sk8pc::Logf("[online] joined game %u (%u players)\n", event.value32[0], event.player_count);
    PcGame *game = mGame.get();
    std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
    for (size_t i = 0; i < listeners.size(); ++i)
        listeners[i]->OnGameJoined(game, Fesl::ERR_OK, 0, NULL);
}

void Hub::GameLeft(int reason)
{
    if (!mGame)
        return;
    const bool own = mLeaving;
    mLeaving = false;
    mRetired.push_back(std::move(mGame));
    sk8pc::Logf("[online] left the game (reason %d)\n", reason);
    TurnsReset();
    ChatReset();
    mInfiniteRounds = false;
    std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
    for (size_t i = 0; i < listeners.size(); ++i)
    {
        if (own)
            listeners[i]->OnLeaveGameComplete();
        else
            listeners[i]->OnGameDisconnected(reason);
    }
}

void Hub::Handle(const Sk1NetEvent &event)
{
    using namespace Sk8::Net;
    switch (event.kind)
    {
        case SK1NET_EVENT_SIGNED_IN:
            Connected(event);
            break;
        case SK1NET_EVENT_CLOCK:
            mServerTime = static_cast<__int64>(event.value64[0]);
            mServerTimeAt = Now() - event.value32[0] / 2;
            mRoundTrip = event.value32[0];
            break;
        case SK1NET_EVENT_DISCONNECTED:
            ConnectionEnded(event);
            break;
        case SK1NET_EVENT_PLAY_NOW_RESULT:
        {
            if (!mPlayNow)
                break;
            const uint32_t result = event.value32[0];
            const int game = static_cast<int>(event.value32[1]);
            mPlayNow = false;
            std::vector<Fesl::GameBrowserListener *> listeners = mBrowser.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
            {
                if (result == 0)
                    listeners[i]->OnPlayNowJoinGame(kLobbyRef, game, NULL, 1.0f);
                else if (result == 2)
                    listeners[i]->OnPlayNowCancelled(0, Fesl::PLAYNOW_CANCEL_NO_SERVER, NULL);
                else if (result == 3)
                    listeners[i]->OnPlayNowCancelled(0, Fesl::PLAYNOW_CANCEL_USER, NULL);
                else
                    listeners[i]->OnPlayNowCancelled(0, Fesl::PLAYNOW_CANCEL_NO_MATCH, NULL);
            }
            break;
        }
        case SK1NET_EVENT_RECIPE_STORED:
            mTransactor.RecipeStored(event.value64[0]);
            break;
        case SK1NET_EVENT_GAME_JOINED:
            GameJoined(event);
            break;
        case SK1NET_EVENT_GAME_JOIN_FAILED:
        {
            mJoining = false;
            sk8pc::Logf("[online] the join failed (reason %u)\n", event.value32[0]);
            std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnGameJoined(NULL, Fesl::GAMEMANAGER_ERR_JOIN_DENIED, EntryFailure(event.value32[0]), NULL);
            break;
        }
        case SK1NET_EVENT_PLAYER_JOIN:
        {
            if (!mGame || event.player_count == 0)
                break;
            const Sk1NetPlayer &player = event.players[0];
            PcPlayer *added = mGame->Add(UserFor(static_cast<__int64>(player.user_id), player.name), static_cast<int>(player.slot), player.participant != 0, false);
            std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnPlayerJoin(added);
            break;
        }
        case SK1NET_EVENT_PLAYER_LEAVE:
        {
            if (!mGame)
                break;
            PcPlayer *player = mGame->Find(static_cast<__int64>(event.user_id));
            if (player == NULL || player->IsLocalPlayer())
                break;
            // The listeners see the player as the game's one last time; then it is gone (as Plasma does it).
            std::vector<Fesl::GameManagerListener *> listeners = mManager.Listeners();
            mGame->Remove(player->GetUserId());
            PcPlayer leaving(*this, UserById(static_cast<__int64>(event.user_id)), player->GetPlayerRef(), player->GetSlotId(), player->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_PARTICIPANT, false);
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnPlayerLeave(&leaving, static_cast<int>(event.value32[0]));
            break;
        }
        case SK1NET_EVENT_GAME_LEFT:
            GameLeft(static_cast<int>(event.value32[0]));
            break;
        case SK1NET_EVENT_GAMES:
        {
            PcLobby &lobby = mBrowser.Lobby();
            lobby.Games().Clear();
            for (uint32_t i = 0; i < event.game_count; ++i)
                lobby.Games().Add(std::unique_ptr<PcGameBrowserGame>(new PcGameBrowserGame(*this, event.games[i])));
            std::vector<Fesl::GameBrowserListener *> listeners = mBrowser.Listeners();
            for (size_t i = 0; i < listeners.size(); ++i)
                listeners[i]->OnGameList(&lobby, Fesl::ERR_OK);
            break;
        }
        case SK1NET_EVENT_TIMERS:
        {
            AutoPtr<Message_GameTimersData> message;
            message->mGameOpenTime = event.value32[0];
            message->mGameLockTime = event.value32[1];
            message->mMaxGameTime = event.value32[2];
            message->mHurryTime = event.value32[3];
            message->mResultsDisplayTime = event.value32[4];
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_ATTRIBUTES:
        {
            AutoPtr<Message_GameAttributes> message;
            for (int i = 0; i < SK1NET_ATTRIBUTES; ++i)
                CopyText(message->mAttributes[i], sizeof(message->mAttributes[i]), event.attributes[i]);
            message->mLockTime = event.value64[0];
            if (mGame)
                mGame->SetAttributes(event.attributes);
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_LOAD_REQUEST:
        {
            AutoPtr<Message_GameLoadRequest> message;
            message->mRequestNumber = event.value32[0];
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_RECIPE_HEAD:
        {
            AutoPtr<Message_GameRecipeHead> message;
            message->mPeerId = static_cast<__int64>(event.user_id);
            message->mSize = event.value32[0];
            message->mCRC = 0;
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_RECIPE_DATA:
        {
            AutoPtr<Message_GameRecipeData> message;
            message->mPeerId = static_cast<__int64>(event.user_id);
            message->mChunk = event.value32[0];
            message->mSize = event.data_size < sizeof(message->mData) ? event.data_size : sizeof(message->mData);
            memcpy(message->mData, event.data, message->mSize);
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_RESET:
        {
            // A new challenge, or lobby skate again: an end the host asked for was the last challenge's.
            TurnsChallengeReset();
            AutoPtr<Message_GameReset> message;
            for (int i = 0; i < SK1NET_MAX_PLAYERS; ++i)
                message->mPlayerPeerIDs[i] = event.reset_players[i] != 0 ? static_cast<__int64>(event.reset_players[i]) : -1;
            message->mResetType = static_cast<ResetType>(event.value32[0]);
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_CHANGE:
        {
            AutoPtr<Message_GameChange> message;
            message->mChallengeType = static_cast<ChallengeType>(event.value32[0]);
            message->mChallengeKey = event.value64[0];
            message->mChangeTime = event.value64[1];
            message->mChange = event.value32[1] != 0;
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_ALL_PLAYERS_COMPLETE:
        {
            AutoPtr<Message_GameAllPlayersComplete> message;
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_FINAL_RESULTS:
        {
            AutoPtr<Message_GameFinalResults> message;
            const uint32_t count = event.stat_count < SK1NET_MAX_PLAYERS ? event.stat_count : SK1NET_MAX_PLAYERS;
            for (uint32_t i = 0; i < count; ++i)
            {
                message->mPlayerStats[i].mID = static_cast<__int64>(event.stats[i].user_id);
                message->mPlayerStats[i].mRanking = static_cast<short>(event.stats[i].ranking);
                message->mPlayerStats[i].mTime = event.stats[i].time;
                message->mPlayerStats[i].mScore = event.stats[i].score;
                message->mPlayerStats[i].mFinishReason = event.stats[i].finish_reason;
                message->mPlayerStats[i].mProgressionPoints = event.stats[i].progression_points;
            }
            message->mPlayerCount = static_cast<int>(count);
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_EXIT_POST_CHALLENGE:
        {
            AutoPtr<Message_GameExitPostChallenge> message;
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_GAME_REQUEST:
        {
            AutoPtr<Message_GameRequest> message;
            message->mRequest = static_cast<unsigned char>(event.value32[0]);
            message->mValue = static_cast<unsigned char>(event.value32[1]);
            Ptr<Message> ptr(message);
            DeliverFromHost(&ptr);
            break;
        }
        case SK1NET_EVENT_RENAMED:
        {
            const bool accepted = event.value32[0] != 0;
            const char *name = event.attributes[0] != NULL ? event.attributes[0] : "";
            if (accepted)
            {
                if (mLocalUser)
                    mLocalUser->SetName(name);
                SetOnlineSetting(kSettingNickname, name);
            }
            sk8pc::Logf("[online] online name %s %s\n", accepted ? "now" : "refused: still", name);
            NameAnswered(accepted, name);
            break;
        }
        case SK1NET_EVENT_SCRIPTED:
            // Another player's piece of the running turn-based challenge's script stream.
            ScriptReceived(event.user_id, event.data, event.data_size);
            break;
        case SK1NET_EVENT_CHAT_ENABLED:
            ChatEnabled();
            break;
        case SK1NET_EVENT_CHAT:
            ChatReceived(event.user_id, event.attributes[0]);
            break;
        case SK1NET_EVENT_CHALLENGE_OPTION:
            ChallengeOption(event);
            break;
        case SK1NET_EVENT_CHALLENGE_ENDED:
            if (mGame)
            {
                sk8pc::Logf("[online] the host ended the challenge\n");
                ChatNotice("The host has ended the challenge.");
                HostEndedChallenge();
            }
            break;
        case SK1NET_EVENT_LOBBIES:
            LobbiesReceived(event);
            break;
        case SK1NET_EVENT_LOBBY_JOIN:
            LobbyJoinAnswered(event.value32[0], event.value32[1]);
            break;
        case SK1NET_EVENT_BROADCASTED:
        {
            // Another player's native message: as Message_Broadcasted unwraps it, from that player.
            PcPlayer *from = mGame ? mGame->Find(static_cast<__int64>(event.user_id)) : NULL;
            if (from != NULL)
                Deliver(event.data, event.data_size, from->GetPlayerRef());
            break;
        }
        default:
            break;
    }
}

void Hub::Idle()
{
    // A call made from a listener may queue another: run them in order until none is left.
    for (size_t i = 0; i < mLater.size(); ++i)
    {
        std::function<void()> call = std::move(mLater[i]);
        call();
    }
    mLater.clear();

    if (mClient != NULL)
    {
        Sk1NetEvent event;
        // A bounded batch: the game's listeners run on this thread, and a long burst waits for the next frame.
        for (int i = 0; i < 256 && mClient != NULL && sk1net_poll(mClient, &event); ++i)
            Handle(event);
    }
    ChatUpdate();
    NameUpdate();
    // The online pace: while this console is in an online game, its 60 Hz runs at 61.5 Hz.
    sk8pc::SetOnlinePace(mClient != NULL && mGame);

    // A game in which this player sends nothing for a while (menus, loads) is still a game it is in.
    if (mClient != NULL && mGame && Now() - mLastSent >= kBusyInterval)
    {
        sk1net_busy(mClient);
        mLastSent = Now();
    }

    mTransactor.Idle();
    mRetired.clear();

    if (mStatus == Fesl::CONNECTION_READY && Now() - mReadyAt >= 2000)
        TestPlay();
}

Hub *TheHub()
{
    return gHub;
}

bool Enabled()
{
    if (gEnabled < 0)
    {
        char value[8] = { 0 };
        DWORD n = GetEnvironmentVariableA("SK8_ONLINE", value, sizeof(value));
        gEnabled = (n > 0 && n < sizeof(value) && value[0] == '0') ? 0 : 1;
    }
    return gEnabled != 0;
}

int HubInit(Fesl::ServiceHub *sdkHub, const Fesl::TitleParameters *)
{
    if (gHub != NULL || sdkHub == NULL)
        return gHub != NULL ? 0 : -1;
    if (sk1net_header_words() != SK1NET_HEADER_WORDS)
    {
        sk8pc::Logf("[online] the client library's frames are %u words, the game's %u: online is off\n", sk1net_header_words(), SK1NET_HEADER_WORDS);
        gEnabled = 0;
        return -1;
    }
    gHub = new Hub(sdkHub);
    ChatInit();
    return 0;
}

void HubDestroy()
{
    delete gHub;
    gHub = NULL;
    sk8pc::SetOnlinePace(false);
}

void HubIdle()
{
    if (gHub != NULL)
        gHub->Idle();
}

Fesl::ServiceHub *HubInstance()
{
    return gHub != NULL ? &gHub->ServiceHub() : NULL;
}

Fesl::Connection *HubConnection()
{
    return gHub != NULL ? &gHub->Connection() : NULL;
}

} // namespace Sk8Online
