// port/online/hub/hub_internal.h - the PC hub's objects (hub.h). Compiled with the game's headers (sk8_online).
#ifndef SK8ONLINE_HUB_INTERNAL_H
#define SK8ONLINE_HUB_INTERNAL_H

#include "sk1net.h"

#include "fesl/accountservice.h"
#include "fesl/associationmanager/associationlist.h"
#include "fesl/associationmanager/associationmanager.h"
#include "fesl/associationmanager/associationmanagerlistener.h"
#include "fesl/attributemap.h"
#include "fesl/blobservice.h"
#include "fesl/communicator/communicator.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/connection.h"
#include "fesl/date.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamebrowser/gamebrowsergame.h"
#include "fesl/gamebrowser/gamebrowsergamelist.h"
#include "fesl/gamebrowser/gamebrowserlistener.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"
#include "fesl/gamebrowser/gamebrowserplayer.h"
#include "fesl/gamebrowser/playnowoptions.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/gamemanager/gamemanagerlistener.h"
#include "fesl/gamemanager/gamemanagerplayer.h"
#include "fesl/gamesummaryservice.h"
#include "fesl/httpfileservice.h"
#include "fesl/rankingservice.h"
#include "fesl/recordservice.h"
#include "fesl/servicehub.h"
#include "fesl/transaction.h"
#include "fesl/transactor.h"

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Sk8Online {

class Hub;

/// A user of the service: the local player or another player of the game.
class PcUser : public Fesl::PlasmaUser
{
public:
    PcUser(__int64 id, const char *name, int reference, bool local);

    // CommPresenceUser
    virtual void SetReceivingPresence(const bool) {}
    virtual bool IsReceivingPresence() const { return false; }
    virtual Fesl::MessengerPresenceStatus GetPresenceStatus() const { return Fesl::MESSENGER_PRESENCE_GAME; }
    virtual const char *GetProductStatusText() const { return ""; }
    virtual const char *GetTitleString() const { return ""; }
    virtual const char *GetRichPresence() const { return ""; }
    virtual unsigned int GetTitleId() const;
    virtual bool IsPlayingSameTitle() const { return true; }
    virtual bool IsVoiceEnabled() const { return false; }
    virtual bool IsJoinable() const { return false; }
    virtual bool HasSuspendedTextMessages() const { return false; }
    virtual bool HasSuspendedMessages() const { return false; }

    // PlasmaUser
    virtual const char *GetUsername() const { return mName.c_str(); }
    virtual __int64 GetUserId() const { return mId; }
    virtual int GetReference() const { return mReference; }
    virtual bool IsType(Fesl::PlasmaUserSource source) const;
    virtual bool GetXuid(unsigned __int64 *xuid) const;
    virtual unsigned __int64 GetXuid() const;
    virtual bool GetSceNpId(SceNpId *) const { return false; }

    void SetName(const char *name) { mName = name; }

private:
    __int64 mId;
    std::string mName;
    int mReference;
    bool mLocal;
};

class PcUserManager : public Fesl::PlasmaUserManager
{
public:
    explicit PcUserManager(Hub &hub) : mHub(hub) {}

    virtual void AddListener(Fesl::PlasmaUserManagerListener *) {}
    virtual void RemoveListener(Fesl::PlasmaUserManagerListener *) {}
    virtual void SetDataRetrievalRule(Fesl::PlasmaUserSource, Fesl::PlasmaDataSubscription, bool) {}
    virtual void ResetDataRetrievalRules() {}
    virtual Fesl::PlasmaUser *GetById(__int64 id);
    virtual Fesl::PlasmaUser *GetByName(const char *name);
    virtual Fesl::PlasmaUser *GetByXuid(const unsigned __int64 *xuid);
    virtual Fesl::PlasmaUser *GetByRef(int ref);
    virtual Fesl::PlasmaUser *GetLocalUser();
    virtual const Fesl::PlasmaUser *GetLocalMasterUser() const;
    virtual void LookupUserByUserId(__int64) {}
    virtual void LookupUsersByUserId(const __int64 *, unsigned int) {}
    virtual void LookupUserByUserName(const char *) {}
    virtual void LookupUsersByUserName(const char **, unsigned int) {}
    virtual void LookupUserByXuid(const unsigned __int64 *) {}
    virtual void LookupUsersByXuid(const unsigned __int64 *, unsigned int) {}
    virtual void DropLookedUpUser(Fesl::PlasmaUser *) {}
    virtual void DropLookedUpUsers(Fesl::PlasmaUser **, unsigned int) {}

private:
    Hub &mHub;
};

/// A player of the joined game.
class PcPlayer : public Fesl::GameManagerPlayer
{
public:
    PcPlayer(Hub &hub, PcUser *user, int reference, int slot, bool participant, bool local);

    virtual Fesl::GameManagerHostedPlayer *GetHostedPlayer() const { return NULL; }
    virtual Fesl::PlasmaUser *GetUser() const { return mUser; }
    virtual const char *GetName() const { return mUser->GetUsername(); }
    virtual __int64 GetUserId() const { return mUser->GetUserId(); }
    virtual int GetPlayerRef() const { return mReference; }
    virtual int GetSlotId() const { return mSlot; }
    virtual Fesl::GamePlayerType GetPlayerType() const;
    virtual __int64 GetPlayGroupReference() const { return 0; }
    virtual bool IsHost() const;
    virtual bool IsLocalPlayer() const { return mLocal; }
    virtual int SendTo(const Fesl::EncodingBuffer &, bool, bool) { return 0; }
    virtual int SendTo(const void *data, unsigned int size, bool reliable, bool flush);
    virtual bool HasDirectConnection() const { return false; }
    virtual const Fesl::GameManagerConnectionInfo *GetConnectionInfo() const;
    virtual void Mute(bool) {}
    virtual void EnableVoiceSending(bool) {}
    virtual bool IsVoiceSendingEnabled() const { return false; }
    virtual Fesl::GameManagerSpeakerStatus GetSpeakingStatus() const { return Fesl::GAMEMANAGER_SPEAKER_STATUS_DISABLED; }
    virtual void Xb360WriteTrueSkillStat(int, int) {}
    virtual const XNADDR *GetXb360XnAddr() const { return NULL; }

private:
    Hub &mHub;
    PcUser *mUser;
    int mReference;
    int mSlot;
    bool mParticipant;
    bool mLocal;
};

/// The connection figures of a player or the game (the ping is the client's round trip to the server).
class PcConnectionInfo : public Fesl::GameManagerConnectionInfo
{
public:
    explicit PcConnectionInfo(Hub &hub) : mHub(hub) {}

    virtual unsigned int GetPing() const;
    virtual unsigned int GetAvgLatency() const { return GetPing(); }
    virtual unsigned int GetBytesReceived() const { return 0; }
    virtual unsigned int GetBytesSent() const { return 0; }
    virtual unsigned int GetBytesPerSecond() const { return 0; }
    virtual unsigned int GetNumPacketsSent() const { return 0; }
    virtual unsigned int GetNumPacketsReceived() const { return 0; }
    virtual unsigned int GetNumPacketsLost() const { return 0; }
    virtual const Fesl::InternetAddress *GetRemoteAddress() const { return NULL; }
    virtual const Fesl::InternetAddress *GetLocalAddress() const { return NULL; }

private:
    Hub &mHub;
};

/// The joined game: a client-server game whose host is the reset server.
class PcGame : public Fesl::GameManagerGame
{
public:
    PcGame(Hub &hub, unsigned int id);
    virtual ~PcGame();

    virtual int GetLobbyRef() const;
    virtual int GetGameRef() const { return static_cast<int>(mId); }
    virtual bool IsLAN() const { return false; }
    virtual bool IsPeerToPeer() const { return false; }
    virtual Fesl::GameManagerNetworkType GetNetworkType() const { return Fesl::GAMEMANAGER_CLIENT_SERVER; }
    virtual bool IsHostMigrationEnabled() const { return true; }
    virtual bool IsRanked() const;
    virtual bool IsJoinInProgressEnabled() const { return true; }
    virtual bool IsJoinViaPresenceAvailable() const { return false; }
    virtual bool IsSendInviteAvailable() const { return false; }
    virtual bool IsGameInProgress() const { return false; }
    virtual bool IsMigrating() const { return false; }
    virtual Fesl::GameManagerPlayer *GetHostPlayer() const;
    virtual Fesl::GameManagerPlayer *GetLocalPlayer() const;
    virtual Fesl::GameManagerPlayer *GetPlayerByIndex(unsigned int index) const;
    virtual Fesl::GameManagerPlayer *GetPlayerByUser(Fesl::PlasmaUser *user) const;
    virtual Fesl::GameManagerPlayer *GetPlayerByUser(__int64 id) const;
    virtual Fesl::GameManagerPlayer *GetPlayerByName(const char *name) const;
    virtual Fesl::GameManagerPlayer *GetPlayerByRef(int reference) const;
    virtual Fesl::GameManagerPlayer *GetPlayerBySlotId(int slot) const;
    virtual unsigned int GetPlayerTypeCount(Fesl::GamePlayerType type) const;
    virtual unsigned int GetPlayerTypeCapacity(Fesl::GamePlayerType type) const;
    virtual unsigned int GetPlayerCount() const { return static_cast<unsigned int>(mPlayers.size()); }
    virtual unsigned int GetMaxPlayerCount() const;
    virtual bool IsHosting() const { return false; }
    virtual void *GetXb360SessionHandle() const { return NULL; }
    virtual int Broadcast(const Fesl::EncodingBuffer &, bool, bool) { return 0; }
    virtual int Broadcast(const void *, unsigned int, bool, bool) { return 0; }
    virtual int SendToHost(const Fesl::EncodingBuffer &, bool, bool) { return 0; }
    virtual int SendToHost(const void *data, unsigned int size, bool reliable, bool flush);
    virtual const Fesl::GameManagerConnectionInfo *GetConnectionInfo() const { return &mConnectionInfo; }
    virtual Fesl::GameManagerVoipType GetVoipType() const { return Fesl::GAMEMANAGER_VOIP_TYPE_DISABLED; }
    virtual bool IsLocalVoipHWAvailable() const { return false; }
    virtual void SetSendingVoiceEnabled(bool) {}
    virtual bool IsSendingVoiceEnabled() const { return false; }
    virtual void LeaveGame();
    virtual const char *GetGameBrowserGameName() const { return mName.c_str(); }

    unsigned int Id() const { return mId; }
    PcPlayer *Add(PcUser *user, int slot, bool participant, bool local);
    void Remove(__int64 id);
    PcPlayer *Find(__int64 id) const;
    /// The player's place in the game's player list (join order), -1 when not in the game.
    int IndexOf(__int64 id) const;
    void SetAttributes(const char *const *attributes);
    const char *Attribute(int index) const { return mAttributes[index].c_str(); }

private:
    Hub &mHub;
    unsigned int mId;
    std::string mName;
    std::vector<std::unique_ptr<PcPlayer> > mPlayers;
    std::string mAttributes[SK1NET_ATTRIBUTES];
    int mNextReference;
    PcConnectionInfo mConnectionInfo;
};

class PcGameManager : public Fesl::GameManager
{
public:
    explicit PcGameManager(Hub &hub) : mHub(hub) {}

    virtual void AddListener(Fesl::GameManagerListener *listener);
    virtual void RemoveListener(Fesl::GameManagerListener *listener);
    virtual int GetLastInternalError() const { return 0; }
    virtual unsigned short GetListenPort() const { return 0; }
    virtual Fesl::GameManagerDemanglerType GetDemanglerType() const { return Fesl::GAMEMANAGER_DEMANGLER_TYPE_NONE; }
    virtual void JoinGame(int lobby, int game, const Fesl::AttributeMap *attributes, Fesl::GamePlayerType type);
    virtual void JoinGame(const char *name, const Fesl::AttributeMap *attributes, Fesl::GamePlayerType type);
    virtual void JoinGame(__int64 userId, const Fesl::AttributeMap *attributes, Fesl::GamePlayerType type);
    virtual void JoinGame(const unsigned __int64 &xuid, const Fesl::AttributeMap *attributes, Fesl::GamePlayerType type);
    virtual void CancelJoinGame() {}
    virtual void CreateGame(const Fesl::GameManagerCreateGameParams *);
    virtual void CreateGameEx(const Fesl::GameManagerCreateGameParamsEx *);
    virtual bool IsJoining() const;
    virtual Fesl::GameManagerGame *GetGame() const;
    virtual Fesl::GameManagerHostedGame *GetHostedGame() const { return NULL; }
    virtual Fesl::GameManagerQueuedGame *GetQueuedGameByIndex(int) const { return NULL; }
    virtual Fesl::GameManagerQueuedGame *GetQueuedGameByRef(int, int) const { return NULL; }
    virtual int GetQueuedGameCount() const { return 0; }
    virtual int GetMaxNumberOfIncomingPackets() const { return 0; }
    virtual int GetMaxNumberOfOutgoingPackets() const { return 0; }
    virtual void SetRunTimePS3MicrophoneAGCLevel(int) {}
    virtual int GetRunTimePS3MicrophoneAGCLevel() const { return 0; }
    virtual void SetRunTimePS3MicrophoneBackgroundNoiseLevel(float) {}
    virtual float GetRunTimePS3MicrophoneBackgroundNoiseLevel() const { return 0.0f; }
    virtual void SetRunTimePS3MicrophoneReverbMS(int) {}
    virtual int GetRunTimePS3MicrophoneReverbMS() const { return 0; }

    std::vector<Fesl::GameManagerListener *> Listeners() const { return mListeners; }

private:
    void FailJoin();

    Hub &mHub;
    std::vector<Fesl::GameManagerListener *> mListeners;
};

class PcGameBrowserGame : public Fesl::GameBrowserGame
{
public:
    PcGameBrowserGame(Hub &hub, const Sk1NetGame &game);
    virtual ~PcGameBrowserGame();

    virtual void Refresh() {}
    virtual const char *GetName() const { return mName.c_str(); }
    virtual int GetLobbyRef() const;
    virtual int GetGameRef() const { return static_cast<int>(mId); }
    virtual const Fesl::Guid *GetPersistentId() const { return NULL; }
    virtual const char *GetCreator() const { return ""; }
    virtual const char *GetGameProtocolVersion() const;
    virtual unsigned int GetPlayerTypeCapacity(Fesl::GamePlayerType type) const;
    virtual unsigned int GetPlayerTypeCount(Fesl::GamePlayerType type) const;
    virtual unsigned int GetJoiningPlayerCount() const { return 0; }
    virtual unsigned int GetQueuedPlayerCount() const { return 0; }
    virtual bool IsPasswordRequired() const { return false; }
    virtual bool IsFavorite() const { return false; }
    virtual int GetFavoritePlayerCount() const { return 0; }
    virtual __int64 GetHostPlayerUserId() const { return 0; }
    virtual int GetPing() const;
    virtual void MeasurePing() {}
    virtual Fesl::TheaterJoinMode GetJoinMode() const { return Fesl::THEATER_JOIN_OPEN; }
    virtual const char *GetAttribute(const char *name) const;
    virtual const Fesl::AttributeMap *GetAttributes() const { return mAttributeMap; }
    virtual void LookupPlayersAndDetails();
    virtual bool HasPlayersAndDetails() const { return true; }
    virtual void DropPlayersAndDetails() {}
    virtual const char *GetDetailedAttribute(const char *name) const { return GetAttribute(name); }
    virtual const Fesl::AttributeMap *GetDetailedAttributes() const { return mAttributeMap; }
    virtual int GetPlayerListCount() const { return 0; }
    virtual Fesl::GameBrowserPlayer *GetPlayerByIndex(unsigned int) const { return NULL; }
    virtual Fesl::GameBrowserPlayer *GetPlayerByRef(int) const { return NULL; }
    virtual void SortPlayerList(int (*)(Fesl::GameBrowserPlayer *, Fesl::GameBrowserPlayer *)) {}
    virtual void SortPlayerList(int, const Fesl::PlayerSortField *) {}
    virtual void ReportAbuse(Fesl::TheaterAbuseType, const char *) {}
    virtual float GetPlayNowFit() const { return 0.0f; }

private:
    Hub &mHub;
    unsigned int mId;
    std::string mName;
    std::string mAttributes[SK1NET_ATTRIBUTES];
    Fesl::AttributeMap *mAttributeMap;
    unsigned int mParticipants;
    unsigned int mObservers;
    unsigned int mMaxParticipants;
};

class PcGameList : public Fesl::GameBrowserGameList
{
public:
    virtual int GetGameCount() const { return static_cast<int>(mGames.size()); }
    virtual Fesl::GameBrowserGame *GetGameByIndex(int index) const;
    virtual Fesl::GameBrowserGame *GetGameByRef(int reference) const;
    virtual void SortGameList(int (*)(Fesl::GameBrowserGame *, Fesl::GameBrowserGame *)) {}
    virtual void SortGameList(int, const Fesl::GameSortField *) {}

    void Clear() { mGames.clear(); }
    void Add(std::unique_ptr<PcGameBrowserGame> game) { mGames.push_back(std::move(game)); }

private:
    std::vector<std::unique_ptr<PcGameBrowserGame> > mGames;
};

/// The one lobby: every game of the server.
class PcLobby : public Fesl::GameBrowserLobby
{
public:
    explicit PcLobby(Hub &hub) : mHub(hub) {}

    virtual const char *GetName() const { return "PC"; }
    virtual bool IsInternetLobby() const { return true; }
    virtual int GetLobbyRef() const;
    virtual int GetFilteredGameCount() const { return mGames.GetGameCount(); }
    virtual int GetFavoriteGameCount() const { return 0; }
    virtual int GetFavoritePlayerCount() const { return 0; }
    virtual int GetMaxNumberOfGames() const { return SK1NET_MAX_PLAYERS * 64; }
    virtual int GetServerGameCount() const { return mGames.GetGameCount(); }
    virtual void UpdateActivePlayerCount() {}
    virtual int GetActivePlayerCount() const { return 0; }
    virtual void DropGameList() { mGames.Clear(); }
    virtual void UpdateGameList(bool favoritesOnly, bool notFull, bool notPrivate, bool notClosed, int minPlayers, const Fesl::AttributeMap *attributes, const char *favPlayers, const char *favGames, __int64 *favPlayerUIDs, unsigned int favPlayerCount, const char **favPersistentIDs, unsigned int favGameCount, int maxGames, int startingGameId);
    virtual Fesl::GameBrowserGameList *GetGameList() { return &mGames; }

    PcGameList &Games() { return mGames; }

private:
    Hub &mHub;
    PcGameList mGames;
};

/// A ping site: the server, at its round trip. Play Now's location preference needs two labels at least (Plasma's
/// PlayNowStringPreferenceImpl), so the browser has a second site, always the slower, which no console picks.
class PcPingSite : public Fesl::GameBrowserPingSite
{
public:
    PcPingSite(Hub &hub, const char *name, int extraLatency) : mHub(hub), mName(name), mExtraLatency(extraLatency) {}

    virtual const char *GetName() const { return mName; }
    virtual Fesl::GameBrowserPingSiteType GetType() const { return Fesl::PINGSITE_TYPE_IP; }
    virtual const char *GetAddressString() const { return ""; }
    virtual int GetLatency() const;
    virtual void SetLatency(int) {}

private:
    Hub &mHub;
    const char *mName;
    int mExtraLatency;
};

class PcGameBrowser : public Fesl::GameBrowser
{
public:
    explicit PcGameBrowser(Hub &hub) : mHub(hub), mLobby(hub), mPingSite(hub, "pc", 0), mSpareSite(hub, "pc-spare", 1000) {}

    virtual void AddListener(Fesl::GameBrowserListener *listener);
    virtual void RemoveListener(Fesl::GameBrowserListener *listener);
    virtual int GetLastInternalError() const { return 0; }
    virtual void DropLobbyList() {}
    virtual void UpdateTotalActivePlayerCount() {}
    virtual int GetTotalActivePlayerCount() const { return 0; }
    virtual void UpdateLobbyList(bool, bool, bool, bool, unsigned int, const Fesl::AttributeMap *, const char *, const char *, __int64 *, unsigned int, const char **, unsigned int);
    virtual int GetLobbyCount() const { return 1; }
    virtual Fesl::GameBrowserLobby *GetLobbyByIndex(int index) const;
    virtual Fesl::GameBrowserLobby *GetLobbyByRef(int lr) const;
    virtual void LookupGame(int lr, int gr);
    virtual void LookupGame(const char *name);
    virtual void LookupGame(__int64 id);
    virtual void LookupGame(const unsigned __int64 &xuid);
    virtual void DropLookedUpGames() {}
    virtual Fesl::GameBrowserGame *GetGameByRef(int lr, int gr) const;
    virtual void RefreshPingSiteLatencies() {}
    virtual unsigned int GetPingSiteCount() const { return 2; }
    virtual Fesl::GameBrowserPingSite *GetPingSiteByIndex(unsigned int index) const;
    virtual Fesl::GameBrowserFirewallType GetFirewallType() const { return Fesl::FIREWALL_TYPE_OPEN; }
    virtual void StartPlayNow(Fesl::PlayNowOptions *options);
    virtual void CancelPlayNow();
    virtual Fesl::GameBrowserGameList *GetPlayNowResultList() { return NULL; }
    virtual void DropPlayNowResultList() {}

    std::vector<Fesl::GameBrowserListener *> Listeners() const { return mListeners; }
    PcLobby &Lobby() { return mLobby; }

private:
    void LookupFailed();

    Hub &mHub;
    std::vector<Fesl::GameBrowserListener *> mListeners;
    PcLobby mLobby;
    PcPingSite mPingSite;
    PcPingSite mSpareSite;
};

class PcCommunicator : public Fesl::Communicator
{
public:
    virtual void AddListener(Fesl::CommListener *) {}
    virtual void RemoveListener(Fesl::CommListener *) {}
    virtual void FindUsers(const char *, bool, int) {}
    virtual void Broadcast(Fesl::PlasmaUser *[], int, Fesl::MessengerMessageType, const char *, const char *, int) {}
    virtual Fesl::CommFriendList *GetFriendList() { return NULL; }
    virtual Fesl::CommBlockList *GetBlockList() { return NULL; }
    virtual void SetMaxRecentPlayersCount(int) {}
    virtual int GetMaxRecentPlayersCount() const { return 0; }
    virtual Fesl::CommRecentPlayersList *GetRecentPlayersList() { return NULL; }
    virtual Fesl::CommLocalUser *GetLocalUser() { return NULL; }
    virtual void SetMaxMessageCount(int) {}
    virtual int GetMaxMessageCount() const { return 0; }
    virtual Fesl::CommMessageList *GetAllTextMessages() { return NULL; }
    virtual Fesl::CommMessageList *GetSystemTextMessages() { return NULL; }
    virtual int GetLastInternalError() { return 0; }
};

/// The recent players list: kept for the session only.
class PcAssociationList : public Fesl::AssociationList
{
public:
    PcAssociationList() : mType(NULL) {}

    virtual const Fesl::Owner *GetOwner() const { return NULL; }
    virtual const Fesl::AssociationListType *GetType() const { return mType; }
    virtual void Add(const Fesl::Owner *associates, unsigned int count);
    virtual void Delete(const Fesl::Owner *associates, unsigned int count);
    virtual void DeleteAll();
    virtual void Refresh() {}
    virtual bool IsAssociate(const Fesl::Owner *associate) const;
    virtual int GetMaxSize() const { return 50; }
    virtual unsigned int GetCount() const { return static_cast<unsigned int>(mOwners.size()); }
    virtual const Fesl::Owner *GetByIndex(unsigned int index) const;
    virtual void SetSortCompareFunction(SortCompareFunction) {}
    virtual SortCompareFunction GetSortCompareFunction() const { return NULL; }
    virtual void Sort() {}

    void SetType(const Fesl::AssociationListType *type) { mType = type; }

    std::function<void(int kind)> mChanged;

private:
    const Fesl::AssociationListType *mType;
    std::vector<Fesl::Owner> mOwners;
};

class PcAssociationManager : public Fesl::AssociationManager
{
public:
    explicit PcAssociationManager(Hub &hub);

    virtual void AddListener(Fesl::AssociationManagerListener *listener);
    virtual void RemoveListener(Fesl::AssociationManagerListener *listener);
    virtual int GetLastInternalError() const { return 0; }
    virtual void SubscribeList(const Fesl::AssociationListType *type);
    virtual void LookupList(const Fesl::AssociationListType *type, const Fesl::Owner *owner) { SubscribeList(type); }
    virtual void DropList(const Fesl::AssociationList *) {}
    virtual unsigned int GetAssociationListCount() const { return mSubscribed ? 1 : 0; }
    virtual Fesl::AssociationList *GetAssociationListByIndex(unsigned int index) const;
    virtual Fesl::AssociationList *GetAssociationListByType(const Fesl::AssociationListType *, const Fesl::Owner *) const;

private:
    Hub &mHub;
    std::vector<Fesl::AssociationManagerListener *> mListeners;
    mutable PcAssociationList mList;
    bool mSubscribed;
};

/// Runs the game's transactions: the recipe uploads go to the server, every other one fails at once (the PC has no
/// leaderboards, records, accounts or downloads), as a transaction the server never answered would.
class PcTransactor : public Fesl::Transactor
{
public:
    explicit PcTransactor(Hub &hub) : mHub(hub), mNextId(1) {}

    virtual void Block(Fesl::Transaction *request, Fesl::Transaction *response, unsigned long timeoutMillis);
    virtual void Nonblock(Fesl::Transaction *request, void (*cb)(Fesl::Transaction *, void *), void *userData, unsigned long timeoutMillis);
    virtual int Nonblock(Fesl::Transaction *request);
    virtual int Respond(Fesl::Transaction *) { return 0; }
    virtual void SetAsyncCallback(const Fesl::TransactionKind &, void (*)(Fesl::Transaction *, void *), void *) {}
    virtual void Cancel(int tid);

    /// What the service filling the transaction asked for; the next Nonblock takes it.
    struct Request
    {
        std::string name;
        bool recipe;
        bool thumbnail;
        std::vector<unsigned char> content;
        Request() : recipe(false), thumbnail(false) {}
    };
    void Fill(const char *name) { mFilled = Request(); mFilled.name = name; }
    Request &Filled() { return mFilled; }

    /// The recipe the server stored (RECIPE_STORED), or its failure (0).
    void RecipeStored(unsigned __int64 blob);
    void Idle();
    void Disconnected();

    using Transactor::Nonblock;

protected:
    virtual void Nonblock(Fesl::Transaction *, Fesl::Functor2<Fesl::Transaction *, void *> &, void *, unsigned long);
    virtual void SetAsyncCallback(const Fesl::TransactionKind &, Fesl::Functor2<Fesl::Transaction *, void *> &, void *) {}

private:
    struct Pending
    {
        int id;
        Request request;
        void (*cb)(Fesl::Transaction *, void *);
        Fesl::Functor2<Fesl::Transaction *, void *> functor;
        bool hasFunctor;
        void *userData;
        bool waiting;
        bool done;
        int error;
        __int64 blob;
    };
    void Queue(Fesl::Transaction *request, void (*cb)(Fesl::Transaction *, void *), const Fesl::Functor2<Fesl::Transaction *, void *> *functor, void *userData);

    Hub &mHub;
    int mNextId;
    Request mFilled;
    std::vector<Pending> mPending;
};

/// The services the game's transactions run on: each fill names its request for the transactor.
class PcBlobService : public Fesl::BlobService
{
public:
    explicit PcBlobService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void AddBlob(Fesl::Transaction *, Fesl::Owner *, Fesl::BlobType type, const void *content, unsigned int size, const Fesl::BlobInfoObject *);
    virtual void RemoveBlob(Fesl::Transaction *, __int64) { mTransactor.Fill("RemoveBlob"); }
    virtual void UpdateBlobInfo(Fesl::Transaction *, __int64, bool, const char **, unsigned int, const Fesl::BlobInfoObject *) { mTransactor.Fill("UpdateBlobInfo"); }
    virtual void UpdateBlobContent(Fesl::Transaction *, __int64, const void *, unsigned int, const char *) { mTransactor.Fill("UpdateBlobContent"); }
    virtual void UpdateBlobRating(Fesl::Transaction *, __int64, int, __int64) { mTransactor.Fill("UpdateBlobRating"); }
    virtual void GetBlobInfo(Fesl::Transaction *, __int64) { mTransactor.Fill("GetBlobInfo"); }
    virtual void GetBlobContent(Fesl::Transaction *, __int64) { mTransactor.Fill("GetBlobContent"); }
    virtual void ListBlobInfo(Fesl::Transaction *, int, int, int, int, int, int, Fesl::BlobQueryObject *) { mTransactor.Fill("ListBlobInfo"); }
    virtual void TopNBlobDownloads(Fesl::Transaction *, int, int, int, Fesl::StatPeriodType, int, int, Fesl::BlobQueryObject *) { mTransactor.Fill("TopNBlobDownloads"); }
    virtual void TopNBlobRatings(Fesl::Transaction *, int, int, int, Fesl::StatPeriodType, int, int, Fesl::BlobQueryObject *) { mTransactor.Fill("TopNBlobRatings"); }
    virtual void ListNewestBlobInfo(Fesl::Transaction *, Fesl::BlobType, int) { mTransactor.Fill("ListNewestBlobInfo"); }

private:
    PcTransactor &mTransactor;
};

class PcRankingService : public Fesl::RankingService
{
public:
    explicit PcRankingService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void UpdateStats(Fesl::Transaction *, Fesl::OwnerStatUpdateSet *, unsigned int) { mTransactor.Fill("UpdateStats"); }
    virtual void GetStats(Fesl::Transaction *, Fesl::Owner *, const char **, unsigned int, Fesl::StatPeriodType, int) { mTransactor.Fill("GetStats"); }
    virtual void GetStatsForOwners(Fesl::Transaction *, Fesl::Owner *, unsigned int, const char **, unsigned int, Fesl::StatPeriodType) { mTransactor.Fill("GetStatsForOwners"); }
    virtual void GetRankedStats(Fesl::Transaction *, const Fesl::Owner *, const char **, unsigned int, Fesl::StatPeriodType, int) { mTransactor.Fill("GetRankedStats"); }
    virtual void GetRankedStats(Fesl::Transaction *, const Fesl::Owner *, const Fesl::RankedStatKey *, unsigned int, Fesl::StatPeriodType, int) { mTransactor.Fill("GetRankedStats"); }
    virtual void GetRankedStatsForOwners(Fesl::Transaction *, const Fesl::Owner *, unsigned int, const char **, unsigned int, Fesl::StatPeriodType) { mTransactor.Fill("GetRankedStatsForOwners"); }
    virtual void GetRankedStatsForOwners(Fesl::Transaction *, const Fesl::Owner *, unsigned int, const Fesl::RankedStatKey *, unsigned int, Fesl::StatPeriodType) { mTransactor.Fill("GetRankedStatsForOwners"); }
    virtual void GetTopN(Fesl::Transaction *, const char *, int, int, int, Fesl::StatPeriodType, int, Fesl::StatRankOrder) { mTransactor.Fill("GetTopN"); }
    virtual void GetTopNAndStats(Fesl::Transaction *, const char *, int, int, int, Fesl::StatPeriodType, int, const char **, unsigned int, Fesl::StatRankOrder) { mTransactor.Fill("GetTopNAndStats"); }
    virtual void GetTopNAndMe(Fesl::Transaction *, const char *, int, int, Fesl::StatPeriodType, int, Fesl::StatRankOrder) { mTransactor.Fill("GetTopNAndMe"); }
    virtual void GetDateRange(Fesl::Transaction *, const char *, Fesl::StatPeriodType) { mTransactor.Fill("GetDateRange"); }

private:
    PcTransactor &mTransactor;
};

class PcRecordService : public Fesl::RecordService
{
public:
    explicit PcRecordService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void AddRecord(Fesl::Transaction *, Fesl::Owner *, const char *, Fesl::NameValuePair<char const *> *, unsigned int, unsigned long) { mTransactor.Fill("AddRecord"); }
    virtual void GetRecord(Fesl::Transaction *, Fesl::Owner *, const char *) { mTransactor.Fill("GetRecord"); }
    virtual void UpdateRecord(Fesl::Transaction *, Fesl::Owner *, const char *, Fesl::NameValuePair<char const *> *, unsigned int, unsigned long, const char **, unsigned int) { mTransactor.Fill("UpdateRecord"); }
    virtual void AddRecordAsMap(Fesl::Transaction *, Fesl::Owner *, const char *, const Fesl::AttributeMap *, unsigned long) { mTransactor.Fill("AddRecordAsMap"); }
    virtual void GetRecordAsMap(Fesl::Transaction *, Fesl::Owner *, const char *) { mTransactor.Fill("GetRecordAsMap"); }
    virtual void UpdateRecordAsMap(Fesl::Transaction *, Fesl::Owner *, const char *, const Fesl::AttributeMap *, unsigned long, const char **, unsigned int) { mTransactor.Fill("UpdateRecordAsMap"); }

private:
    PcTransactor &mTransactor;
};

class PcAccountService : public Fesl::AccountService
{
public:
    explicit PcAccountService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void SendAccountName(Fesl::Transaction *, const char *) { mTransactor.Fill("SendAccountName"); }
    virtual void SendPassword(Fesl::Transaction *, const char *) { mTransactor.Fill("SendPassword"); }
    virtual void GetTermsOfService(Fesl::Transaction *, const char *) { mTransactor.Fill("GetTermsOfService"); }
    virtual void RegisterGame(Fesl::Transaction *, const char *, const char *, const char *, const char *, const char *, const char *) { mTransactor.Fill("RegisterGame"); }
    virtual void UpdatePassword(Fesl::Transaction *, const char *, const char *, bool) { mTransactor.Fill("UpdatePassword"); }
    virtual void GetAccount(Fesl::Transaction *) { mTransactor.Fill("GetAccount"); }
    virtual void UpdateAccount(Fesl::Transaction *, const char *, const char *, const char *, bool, bool) { mTransactor.Fill("UpdateAccount"); }
    virtual void GameSpyPreAuth(Fesl::Transaction *) { mTransactor.Fill("GameSpyPreAuth"); }
    virtual void GetCreditCardTypes(Fesl::Transaction *, const char *) { mTransactor.Fill("GetCreditCardTypes"); }
    virtual void UpdateCreditCardInfo(Fesl::Transaction *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, const char *, int, const char *, int, int, int, int, const char *) { mTransactor.Fill("UpdateCreditCardInfo"); }
    virtual void GetCreditCardInfo(Fesl::Transaction *) { mTransactor.Fill("GetCreditCardInfo"); }
    virtual void LookupUserInfo(Fesl::Transaction *, const __int64 *, unsigned int, const char **, unsigned int, const unsigned __int64 *, unsigned int) { mTransactor.Fill("LookupUserInfo"); }
    virtual void SearchOwners(Fesl::Transaction *, const char *, int, bool, int) { mTransactor.Fill("SearchOwners"); }
    virtual void GetTelemetryToken(Fesl::Transaction *) { mTransactor.Fill("GetTelemetryToken"); }

private:
    PcTransactor &mTransactor;
};

class PcGameSummaryService : public Fesl::GameSummaryService
{
public:
    explicit PcGameSummaryService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void GetSessionId(Fesl::Transaction *, int) { mTransactor.Fill("GetSessionId"); }
    virtual void StartReport(Fesl::Transaction *, const Fesl::Guid *, Fesl::GameSummaryReportType) { mTransactor.Fill("StartReport"); }
    virtual void AddGameSummary(Fesl::Transaction *, const Fesl::Guid *, const Fesl::GameSummaryHeader *, const Fesl::GameSummaryAttributes *) { mTransactor.Fill("AddGameSummary"); }
    virtual void AddTeamInfo(Fesl::Transaction *, const Fesl::Guid *, const Fesl::GameSummaryTeamHeader *, const Fesl::GameSummaryAttributes *) { mTransactor.Fill("AddTeamInfo"); }
    virtual void AddPlayerInfo(Fesl::Transaction *, const Fesl::Guid *, const Fesl::GameSummaryPlayerHeader *, const Fesl::GameSummaryAttributes *) { mTransactor.Fill("AddPlayerInfo"); }
    virtual void AddGameEvents(Fesl::Transaction *, const Fesl::Guid *, Fesl::GameSummaryEventHeader *, const Fesl::GameSummaryAttributes *, unsigned int) { mTransactor.Fill("AddGameEvents"); }
    virtual void AddGameData(Fesl::Transaction *, const Fesl::Guid *, Fesl::GameSummaryDataHeader *, unsigned int) { mTransactor.Fill("AddGameData"); }
    virtual void AddStats(Fesl::Transaction *, const Fesl::Guid *, const Fesl::Owner *, const Fesl::SingleStatUpdate *, unsigned int) { mTransactor.Fill("AddStats"); }
    virtual void EndReport(Fesl::Transaction *, const Fesl::Guid *) { mTransactor.Fill("EndReport"); }
    virtual void GetGameHistory(Fesl::Transaction *, int, Fesl::GameSummaryHistoryFilter, Fesl::GameSummaryHistoryFilter, const char *, const char *, Fesl::GameSummaryHistoryPlayerFilter *, unsigned int, Fesl::GameSummaryHistoryTeamFilter *, unsigned int, const Fesl::NameValuePair<char const *> *, unsigned int) { mTransactor.Fill("GetGameHistory"); }
    virtual void GetGameSummary(Fesl::Transaction *, const Fesl::Guid *) { mTransactor.Fill("GetGameSummary"); }
    virtual void GetPlayerInfo(Fesl::Transaction *, const Fesl::Guid *, __int64, bool) { mTransactor.Fill("GetPlayerInfo"); }
    virtual void GetTeamInfo(Fesl::Transaction *, const Fesl::Guid *, const char *) { mTransactor.Fill("GetTeamInfo"); }
    virtual void GetGameEvents(Fesl::Transaction *, const Fesl::Guid *, int) { mTransactor.Fill("GetGameEvents"); }
    virtual void GetGameData(Fesl::Transaction *, const Fesl::Guid *, const char *) { mTransactor.Fill("GetGameData"); }

private:
    PcTransactor &mTransactor;
};

class PcHttpFileService : public Fesl::HTTPFileService
{
public:
    explicit PcHttpFileService(PcTransactor &transactor) : mTransactor(transactor) {}

    virtual Fesl::Transactor *GetTransactor() { return &mTransactor; }
    virtual const Fesl::TransactionKind *GetTransactionKind(const Fesl::Transaction *) { return NULL; }
    virtual void GetFile(Fesl::Transaction *, const char *, Fesl::HTTPFileGetType, void *, unsigned int) { mTransactor.Fill("GetFile"); }
    virtual void GetFileStream(Fesl::Transaction *, const char *, void *, unsigned int) { mTransactor.Fill("GetFileStream"); }

private:
    PcTransactor &mTransactor;
};

/// The connection to the port's server.
class PcConnection : public Fesl::Connection
{
public:
    explicit PcConnection(Hub &hub) : mHub(hub) {}

    virtual void AddListener(Fesl::ConnectionListener *listener);
    virtual void RemoveListener(Fesl::ConnectionListener *listener);
    virtual Fesl::ConnectionStatus GetStatus() const;
    virtual Fesl::LANConnectionStatus GetLANStatus() const { return Fesl::LAN_CONNECTION_NONE; }
    virtual void SwitchActiveUserIndex(int) {}
    virtual int GetActiveUserIndex() const { return 0; }
    virtual void Connect(const Fesl::ConnectionParameters *);
    virtual void ConnectLAN(const char *) {}
    virtual void Authenticate() {}
    virtual void RepromptDisplay() {}
    virtual void BackDisplay() {}
    virtual void CancelLoginToEA();
    virtual void ProfileSelectedHandlingFinished() {}
    virtual void CreateAccount(const Fesl::CreateAccountParameters *) {}
    virtual void PrepareForCreateAccount() {}
    virtual void LoginAccount(const char *, const char *, bool) {}
    virtual void LoginAccount(const char *) {}
    virtual void CreateSubAccount(const Fesl::CreateSubAccountParameters *) {}
    virtual void LoginSubAccount(const char *) {}
    virtual void DisableSubAccount(const char *) {}
    virtual void Disconnect(Fesl::GoodbyeReason, const char *);
    virtual void PS3SysutilEvent(unsigned __int64, unsigned __int64) {}
    virtual const char *GetLkey() const { return ""; }
    virtual const char *GetMasterAccountLkey() const { return ""; }
    virtual const Fesl::FeslDateTime *GetServerTimeUTC();
    virtual const Fesl::FeslDateTime *GetServerTimeLocalTZ() { return GetServerTimeUTC(); }
    virtual __int64 GetTimeDifference() const { return 0; }
    virtual const char *GetLocale() const { return "en_US"; }

    std::vector<Fesl::ConnectionListener *> Listeners() const { return mListeners; }

private:
    Hub &mHub;
    std::vector<Fesl::ConnectionListener *> mListeners;
    Fesl::FeslDateTime mServerTime;
};

/// The services and managers the game gets from Fesl::HubSingle::Instance().
class PcServiceHub : public Fesl::ServiceHub
{
public:
    PcServiceHub(Hub &hub, Fesl::ServiceHub *sdkHub) : mHub(hub), mSdkHub(sdkHub) {}

    virtual Fesl::AccountService *GetAccountService();
    virtual Fesl::PresenceService *GetPresenceService() { return NULL; }
    virtual Fesl::FeedbackService *GetFeedbackService() { return NULL; }
    virtual Fesl::SubscriptionService *GetSubscriptionService() { return NULL; }
    virtual Fesl::BlobService *GetBlobService();
    virtual Fesl::GameSummaryService *GetGameSummaryService();
    virtual Fesl::HTTPFileService *GetHTTPFileService();
    virtual Fesl::ChunkService *GetChunkService() { return NULL; }
    virtual Fesl::RankingService *GetRankingService();
    virtual Fesl::RecordService *GetRecordService();
    virtual Fesl::FindPlayerService *GetFindPlayerService() { return NULL; }
    virtual Fesl::ContentService *GetContentService() { return NULL; }
    virtual Fesl::ProfanityFilterService *GetProfanityFilterService() { return NULL; }
    virtual Fesl::ExtensibleMessageService *GetExtensibleMessageService() { return NULL; }
    virtual Fesl::GameBrowser *GetGameBrowser();
    virtual Fesl::GameManager *GetGameManager();
    virtual Fesl::PlayGroupManager *GetPlayGroupManager() { return NULL; }
    virtual Fesl::Communicator *GetCommunicator();
    virtual Fesl::AchievementManager *GetAchievementManager() { return mSdkHub->GetAchievementManager(); }
    virtual Fesl::TelemetryManager *GetTelemetryManager() { return mSdkHub->GetTelemetryManager(); }
    virtual Fesl::AssociationManager *GetAssociationManager();
    virtual Fesl::PlasmaUserManager *GetPlasmaUserManager();
    virtual Fesl::ClubManager *GetClubManager() { return NULL; }
    virtual const Fesl::DomainPartition *GetDefaultDomainPartition() const { return mSdkHub->GetDefaultDomainPartition(); }
    virtual const Fesl::TitleParameters *GetTitleParameters() const { return mSdkHub->GetTitleParameters(); }

private:
    Hub &mHub;
    Fesl::ServiceHub *mSdkHub;
};

/// The whole of the PC's online service: the client and every object handed to the game.
class Hub
{
public:
    explicit Hub(Fesl::ServiceHub *sdkHub);
    ~Hub();

    PcServiceHub &ServiceHub() { return mServiceHub; }
    PcConnection &Connection() { return mConnection; }
    PcUserManager &Users() { return mUsers; }
    PcGameBrowser &Browser() { return mBrowser; }
    PcGameManager &Manager() { return mManager; }
    PcCommunicator &Communicator() { return mCommunicator; }
    PcAssociationManager &Associations() { return mAssociations; }
    PcTransactor &Transactor() { return mTransactor; }
    PcBlobService &Blobs() { return mBlobs; }
    PcRankingService &Ranking() { return mRanking; }
    PcRecordService &Records() { return mRecords; }
    PcAccountService &Accounts() { return mAccounts; }
    PcGameSummaryService &GameSummaries() { return mGameSummaries; }
    PcHttpFileService &HttpFiles() { return mHttpFiles; }

    void Idle();

    // The connection.
    Fesl::ConnectionStatus Status() const { return mStatus; }
    void Connect();
    void Disconnect(bool tell);
    __int64 ServerTime() const;
    unsigned int RoundTrip() const { return mRoundTrip; }
    Sk1NetClient *Client() { return mClient; }

    // The users.
    PcUser *LocalUser() { return mLocalUser.get(); }
    PcUser *UserById(__int64 id);
    PcUser *UserByName(const char *name);
    PcUser *UserByRef(int ref);
    PcUser *UserFor(__int64 id, const char *name);

    // The game.
    PcGame *Game() { return mGame.get(); }
    bool Joining() const { return mJoining; }
    void Join(unsigned int game, bool participant);
    void Leave();
    void SendNative(const void *data, unsigned int size);
    void SendNativeTo(__int64 peer, const void *data, unsigned int size);
    void PlayNow(Fesl::PlayNowOptions *options);
    void CancelPlayNow();
    // Asks the server for the player's new name (outside a game; SK1NET_EVENT_RENAMED answers). False when not signed in.
    bool Rename(const std::string &name);
    void ListGames(const Fesl::AttributeMap *attributes, bool notFull);
    // The lobby browser (game/browser.cpp): asks for the public games (SK1NET_EVENT_LOBBIES), and whether one of them takes
    // the player now (SK1NET_EVENT_LOBBY_JOIN).
    void ListLobbies();
    void JoinLobby(unsigned int game);
    void StoreRecipe(const void *data, unsigned int size);

    // The host's Challenge Options (PC, game/options.cpp): Infinite Rounds, a Spot Battle's, as the room has it
    // (SK1NET_EVENT_CHALLENGE_OPTION; the host's own change shows at once). SetInfiniteRounds: the host's change, for
    // every member. EndChallenge: the host ends the Spot Battle in play (SK1NET_EVENT_CHALLENGE_ENDED to every member).
    bool InfiniteRounds() const { return mInfiniteRounds; }
    /// The server refused the last sign-in as another version's (port/online/server-version.txt).
    bool VersionRefused() const { return mVersionRefused; }
    void SetInfiniteRounds(bool on);
    void EndChallenge();

    /// Runs a call at the next Idle (as Plasma calls its listeners from its own idle, never from the request).
    void Later(std::function<void()> call) { mLater.push_back(std::move(call)); }

private:
    void Handle(const Sk1NetEvent &event);
    void Deliver(const void *data, unsigned int size, int from);
    void DeliverFromHost(const void *message);
    void GameJoined(const Sk1NetEvent &event);
    void GameLeft(int reason);
    void Connected(const Sk1NetEvent &event);
    void ConnectionEnded(const Sk1NetEvent &event);
    void ChallengeOption(const Sk1NetEvent &event);

    PcServiceHub mServiceHub;
    PcConnection mConnection;
    PcUserManager mUsers;
    PcGameBrowser mBrowser;
    PcGameManager mManager;
    PcCommunicator mCommunicator;
    PcAssociationManager mAssociations;
    PcTransactor mTransactor;
    PcBlobService mBlobs;
    PcRankingService mRanking;
    PcRecordService mRecords;
    PcAccountService mAccounts;
    PcGameSummaryService mGameSummaries;
    PcHttpFileService mHttpFiles;

    Sk1NetClient *mClient;
    Fesl::ConnectionStatus mStatus;
    bool mWasReady;
    __int64 mServerTime;
    unsigned long long mServerTimeAt;
    unsigned long long mReadyAt;
    unsigned int mRoundTrip;
    unsigned long long mLastSent;

    std::unique_ptr<PcUser> mLocalUser;
    std::map<__int64, std::unique_ptr<PcUser> > mUserCache;
    int mNextUserRef;

    std::unique_ptr<PcGame> mGame;
    std::vector<std::unique_ptr<PcGame> > mRetired;
    bool mJoining;
    bool mLeaving;
    bool mPlayNow;
    bool mInfiniteRounds;       // the room's Challenge Options: Infinite Rounds
    bool mVersionRefused;
    // A quick match's game version while its search runs, and whether the lobby made for it after no match is asked.

    std::vector<std::function<void()> > mLater;
};

Hub *TheHub();

} // namespace Sk8Online

#endif // SK8ONLINE_HUB_INTERNAL_H
