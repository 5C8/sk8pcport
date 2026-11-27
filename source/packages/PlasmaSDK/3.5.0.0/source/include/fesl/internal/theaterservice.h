// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TheaterService, the interface of the Theater (game listing and matchmaking) service, and the
/// Theater transaction results; also holds the Fesl types and enums that have no other home header.

#ifndef FESL_INTERNAL_THEATERSERVICE_H
#define FESL_INTERNAL_THEATERSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attributemapimpl.h"
#include "heapstore.h"
#include "eastl/fixed_list.h"
#include "fesl/callback.h"
#include "fesl/connection.h"
#include "fesl/contentservice.h"
#include "fesl/feslgeneral.h"
#include "fesl/ps3types.h"
#include "fesl/service.h"
#include "fesl/theatertypes.h"
#include "fesl/transaction.h"
#include "fesl/subscriptionservice.h"
#include "serviceimpl.h"
#include <winsockx.h>

namespace Fesl {

class Address;
class AttributeMap;
class PlasmaUser;
class ServiceHubImpl;
class TheaterCreateGameParams;

/// Result of an account GameSpy pre-authorization: ticket and challenge.
class AccountGameSpyPreAuthResult
{
    Transaction *mTransaction;
    char mTicket[256];
    char mChallenge[256];

public:
    AccountGameSpyPreAuthResult(Transaction *);

    const char *GetTicket() const;

    const char *GetChallenge() const;
};

/// Result of a PS3 account login: login key and user id.
class AccountPS3LoginResult
{
protected:
    Transaction *mTransaction;
    char mLkey[128];
    __int64 mUserId;

public:
    AccountPS3LoginResult(Transaction *);

    const char *GetLkey() const;

    __int64 GetUserId() const;
};

/// Result of an Xbox LIVE account update: whether the user has to log in again.
class AccountXBL360UpdateAccountResult
{
    bool mRelogin;

public:
    AccountXBL360UpdateAccountResult(Transaction *);

    bool IsLoginRequired() const;
};

/// A typed binary attachment of a message: type name, data and size.
struct Attachment
{
    char mType[64];
    char *mData;
    unsigned int mDataSize;
};

/// Connection error categories reported by the connect state machine.
enum ConnErrorType
{
    ConnError_None = 0,
    ConnError_Custom = 1,
    ConnError_ConnFail = 2,
    ConnError_LANConnFail = 3,
    ConnError_ConnLost = 4,
    ConnError_PrepareForCreateAccount = 5,
    ConnError_CreateAccount = 6,
    ConnError_LoginAccount = 7,
    ConnError_CreateSubAccount = 8,
    ConnError_LoginSubAccount = 9,
    ConnError_DisableSubAccount = 10,
};

/// States of the connect state machine (login, account creation, Xbox 360 login...).
enum ConnStateId
{
    CONNSID_Null = -1,
    CONNSID_Init = 0,
    CONNSID_Preconnect = 1,
    CONNSID_PreconnectLAN = 2,
    CONNSID_DirtyConnect = 3,
    CONNSID_DirtyConnectLAN = 4,
    CONNSID_ConnectToLAN = 5,
    CONNSID_ConnectToFesl = 6,
    CONNSID_PromptLogin = 7,
    CONNSID_PrepareForCreateAccount = 8,
    CONNSID_PromptCreateUser = 9,
    CONNSID_PromptSuggestedAccountNames = 10,
    CONNSID_PromptLoginSubAccount = 11,
    CONNSID_PromptSuggestedSubAccountNames = 12,
    CONNSID_MakeAuxiliaryConnections = 13,
    CONNSID_ConnectToSubsystems = 14,
    CONNSID_NonAuthIdle = 15,
    CONNSID_Idle = 16,
    CONNSID_DisconnectFromFesl = 17,
    XB360CONNSID_ShowSigninUI = 18,
    PS3CONNSID_NetConfigUI = 19,
};

/// State of a connection subsystem.
enum ConnSubSystemState
{
    SUBSYSTEM_STATE_NULL = 0,
    SUBSYSTEM_STATE_PREINIT = 1,
    SUBSYSTEM_STATE_INIT = 2,
    SUBSYSTEM_STATE_CONNECTED = 3,
    SUBSYSTEM_STATE_ERROR_CONTINUE = 4,
    SUBSYSTEM_STATE_ERROR = 5,
};

/// Errors of the encoder/decoder of transaction data.
enum EncodableErrors
{
    ENCODABLE_ERR_NONE = 0,
    ENCODABLE_ERR_OUT_OF_MEMORY = -1000,
    ENCODABLE_ERR_POS = -1002,
    ENCODABLE_ERR_BUFFER_OVERRUN = -1003,
    ENCODABLE_ERR_NO_DATA = -1004,
    ENCODABLE_ERR_DATA_CORRUPT = -1005,
};

/// A packet sent on a game manager peer connection: data, size, system/unsafe flags.
struct GameManagerConnectionPacket
{
    bool system;
    const void *data;
    unsigned int dataSize;
    bool unsafe;
    int ref;
};

/// Achievement manager group types (award group, level sequence).
enum GroupType
{
    ACHIEVEMENT_MANAGER_GROUP_TYPE_AWARD = 0,
    ACHIEVEMENT_MANAGER_GROUP_TYPE_SEQUENCE = 1,
};

/// HTTP file service: the status of an HTTP action.
enum HTTPActionStatus
{
    HTTP_ACTION_DELETE = 0,
    HTTP_ACTION_NON_BLOCK = 1,
    HTTP_ACTION_BLOCK = 2,
};

/// A bit array allocated from the Plasma heap.
class HeapBitArray
{
    unsigned char *mBits;
    int mLength;

public:
    HeapBitArray(int);

    HeapBitArray();

    virtual ~HeapBitArray();

    void Allocate(int);

    void Free();

    int NumElements() const;

    void Clear();

    void Set(int, bool);

    bool IsSet(int) const;

    unsigned char *Bits() const;
};

/// LAN game discovery: broadcast packet header and packet, connection status, a repeated send request.
struct LANBroadcastPacketHeader
{
    char clientString[8];
    unsigned int sender;
    unsigned int destination;
    unsigned int sequence;
    unsigned short protocol;
    unsigned char fragmentIndex;
    unsigned char fragmentCount;
};

struct LANBroadcastPacket : public LANBroadcastPacketHeader
{
    static const unsigned int MAX_LAN_BROADCAST_PAYLOAD = 512;
    char data[512];
};

struct LANSendRequest
{
    unsigned long sendFrequencyMs;
    unsigned long nextSendTimeMs;
    unsigned int currentSendCount;
    unsigned int maxSendCount;
    unsigned int sendPacketSize;
    LANBroadcastPacket sendPacket;
};

/// Account creation parameters of the PS3 build.
class PS3CreateAccountParameters : public CreateAccountParameters
{
public:
    PS3CreateAccountParameters(bool, bool);
};

/// PS3 NP id lookups (PS3 build; types kept by the PDB).
class PS3NpLookupUtility : public HeapStore
{
    typedef Functor1<SceNpId const *> LookupFn;
public:
    struct LookupRequest
    {
        int lookupHandle;
        int npLookupCtx;
        Functor1<SceNpId const *> cb;
        SceNpOnlineId npOnlineId;
        SceNpId npId;

        LookupRequest();
    };

    typedef plasma_eastl::fixed_list<PS3NpLookupUtility::LookupRequest,48,1> LookupQueue;
private:
    static PS3NpLookupUtility *msInstance;
    int mNpLookupTitleContext;
    int mNpLookupThreadPrio;
    static const unsigned int MAX_LOOKUP_REQUESTS = 48;
    int mLastLookupHandle;
    plasma_eastl::fixed_list<PS3NpLookupUtility::LookupRequest,48,1> mLookupQueue;
    unsigned int mMaxActiveLookups;
    PS3NpLookupUtility::LookupRequest *mActiveLookups;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void *operator new[](unsigned int);

    static PS3NpLookupUtility *Instance();

    static void Create(const SceNpTitleId *, unsigned int, int);

    static void Destroy();

    int LookupNpId(const SceNpOnlineId *, Functor1<SceNpId const *> &);

    void CancelNpIdLookup(int);

    void Idle();

protected:
    PS3NpLookupUtility(const SceNpTitleId *, const SceNpId *, unsigned int, int);

    ~PS3NpLookupUtility();

private:
    int GetAvailableActiveLookupSlot() const;

    void ActivateNpIdLookup(int, const PS3NpLookupUtility::LookupRequest *);
};

/// Result of the profanity filter for a string.
enum ProfanityFilterStatus
{
    PROFANITY_NOT_FILTERED = 0,
    PROFANITY_FILTERED = 1,
};

/// Results of the subscription pricing selection lookups by bundle and by code.
class SubscriptionGetPricingSelectionByBundleResult : public SubscriptionPricingSelectionsResult
{
public:
    SubscriptionGetPricingSelectionByBundleResult(Transaction *);
};

class SubscriptionGetPricingSelectionByCodeResult : public SubscriptionPricingSelectionsResult
{
public:
    SubscriptionGetPricingSelectionByCodeResult(Transaction *);
};

/// Result of the Theater connect transaction: protocol version and server time.
class TheaterConnectResult
{
    Transaction *mTransaction;
    char mProtocolVer[64];
    int mTime;

public:
    TheaterConnectResult(Transaction *);

    const char *GetProtocolVersion() const;

    int GetTime() const;
};

/// Base of the Theater results about one game: lobby and game id, and the transaction.
class TheaterGameResult
{
    int mLobbyId;
    int mGameId;
protected:
    Transaction *mTransaction;

public:
    TheaterGameResult(Transaction *ft);

    // 0x832C8678
    const int GetLobbyId() const
    {
        return mLobbyId;
    }

    // 0x832C86A8
    const int GetGameId() const
    {
        return mGameId;
    }
};

/// Result of a Theater create-game request: max players, secret, persistent id, encryption key.
class TheaterCreateGameResult : public TheaterGameResult
{
    int mMaxPlayers;
    Guid mPersistentId;
    char mSecret[128];
    TheaterJoinMode mJoinMode;
    char mEKEY[17];

public:
    TheaterCreateGameResult(Transaction *ft);

    int GetMaxPlayers() const;

    // 0x83334E90
    const char *GetSecret() const
    {
        return mSecret;
    }

    // 0x83334EC0
    const Guid *GetPersistentId() const
    {
        return &mPersistentId;
    }

    TheaterJoinMode GetJoinMode() const;

    // 0x83334EF0
    const char *GetEncryptionKey() const
    {
        return mEKEY;
    }
};

/// Reasons of a Theater disconnect notice.
enum TheaterDisconnectType
{
    THEATER_DISCONNECT_UNKNOWN = 0,
    THEATER_DISCONNECT_BANNED = 1,
};

/// Notice that the Theater server disconnects the client, with type and reason.
class TheaterDisconnectNoticeResult
{
    int mType;
    char mReason[256];

public:
    TheaterDisconnectNoticeResult(Transaction *);

    TheaterDisconnectType GetType() const;

    const char *GetReason() const;
};

/// Request to the host to admit a player into its game: player, user, group and address.
class TheaterEnterGameHostRequestResult : public TheaterGameResult
{
    int mPlayerId;
    __int64 mUserId;
    char mName[128];
    char mTicket[128];
    Address *mAddress;
    unsigned __int64 mXUID;
    TransactionAttributeMap mRequestAttributes;
    unsigned int mGroupSize;
    unsigned __int64 mEntryXUID;
    __int64 mEntryUserId;
    char mEntryUsername[128];
    GamePlayerType mPlayerType;
    __int64 mPlayGroupRef;

public:
    TheaterEnterGameHostRequestResult(Transaction *ft);

    ~TheaterEnterGameHostRequestResult();

    // 0x83335168
    const char *GetName() const
    {
        return mName;
    }

    // 0x83334FE8
    __int64 GetUserId() const
    {
        return mUserId;
    }

    // 0x83335018
    int GetPlayerId() const
    {
        return mPlayerId;
    }

    // 0x83335048
    __int64 GetPlayGroupRef() const
    {
        return mPlayGroupRef;
    }

    // 0x83335078
    const char *GetTicket() const
    {
        return mTicket;
    }

    // 0x83335A60
    const Address *GetAddress() const
    {
        return mAddress;
    }

    // 0x83335A90
    const unsigned __int64 *GetXUID() const
    {
        return &mXUID;
    }

    // 0x833350A8
    const AttributeMap *GetRequestAttributes() const
    {
        return &mRequestAttributes;
    }

    // 0x833350D8
    unsigned int GetGroupSize() const
    {
        return mGroupSize;
    }

    __int64 GetGroupUserIdByIndex(int index) const;

    __int64 GetEntryUserId() const;

    const char *GetEntryUsername() const;

    const unsigned __int64 *GetEntryXUID() const;

    // 0x83335108
    const GamePlayerType GetPlayerType() const
    {
        return mPlayerType;
    }
};

/// Base of the Theater results that carry the host's address (IP, port, internal address, session).
class TheaterGameAddressResult : public TheaterGameResult
{
    int mPort;
    int mInternalPort;
    char mAddr[32];
    char mInternalAddr[32];
    char mXuid[32];
    char mPlatform[32];
    XNKID mXb360SessionId;
    Address *mAddress;
    __int64 mHostUserId;

public:
    TheaterGameAddressResult(Transaction *ft);

    virtual ~TheaterGameAddressResult();

    // 0x83273688
    const char *GetIP() const
    {
        return mAddr;
    }

    // 0x832736B8
    int GetPort() const
    {
        return mPort;
    }

    // 0x832736E8
    const char *GetInternalIP() const
    {
        return mInternalAddr;
    }

    // 0x83273718
    int GetInternalPort() const
    {
        return mInternalPort;
    }

    const char *GetXuid() const;

    // 0x833338F0
    __int64 GetHostUserId() const
    {
        return mHostUserId;
    }

    // 0x83273748
    const char *GetPlatform() const
    {
        return mPlatform;
    }

    // 0x83273778
    const XNKID *GetXb360SessionId() const
    {
        return &mXb360SessionId;
    }

    // 0x83333920
    Address *GetAddress() const
    {
        return mAddress;
    }

    void GetXb360LANSessionInfo(XNKID *kid, XNKEY *key);
};

/// Notice to a player that it may enter a game: player id, ticket, reason, encryption key.
class TheaterEnterGameNoticeResult : public TheaterGameAddressResult
{
    int mPlayerId;
    Guid mPersistentId;
    char mTicket[128];
    int mReason;
    char mEKEY[17];

public:
    TheaterEnterGameNoticeResult(Transaction *ft);

    // 0x83333950
    int GetPlayerId() const
    {
        return mPlayerId;
    }

    // 0x83333980
    const char *GetTicket() const
    {
        return mTicket;
    }

    // 0x833339B0
    int GetReason() const
    {
        return mReason;
    }

    const Guid *GetPersistentId() const;

    // 0x833339E0
    const char *GetEncryptionKey() const
    {
        return mEKEY;
    }
};

/// Result of an enter-game request: reason and queue position/length.
class TheaterEnterGameResult : public TheaterGameResult
{
    int mReason;
    int mQueuePos;
    int mQueueLen;

public:
    TheaterEnterGameResult(Transaction *ft);

    // 0x83333860
    int GetReason() const
    {
        return mReason;
    }

    // 0x83333890
    int GetQueuePosition() const
    {
        return mQueuePos;
    }

    // 0x833338C0
    int GetQueueLength() const
    {
        return mQueueLen;
    }
};

/// Detailed attributes and persistent id of a game.
class TheaterGameDetailsResult : public TheaterGameResult
{
    Guid mPersistentId;
    TransactionAttributeMap mDetailedAttributeMap;

public:
    TheaterGameDetailsResult(Transaction *ft);

    // 0x832C9890
    const Guid *GetPersistentId() const
    {
        return &mPersistentId;
    }

    // 0x832C98C0
    const AttributeMap *GetDetailedAttributes() const
    {
        return &mDetailedAttributeMap;
    }
};

/// Reasons of a game-removed notice.
enum TheaterGameRemovedType
{
    THEATER_GAME_REMOVED_UNKNOWN = 0,
    THEATER_GAME_REMOVED_EVENT = 1,
    THEATER_GAME_REMOVED_DISCONNECT = 2,
};

/// Notice that a game was removed, with type and reason.
class TheaterGameRemovedResult : public TheaterGameResult
{
    int mType;
    char mReason[256];

public:
    TheaterGameRemovedResult(Transaction *);

    TheaterGameRemovedType GetType() const;

    const char *GetReason() const;
};

/// Notice that a game was reset: reservations, ticket, max players and attributes.
class TheaterGameResetResult : public TheaterGameResult
{
    int mReservationCount;
    __int64 *mReservations;
    char mResetTicket[128];
    unsigned int mMaxPlayers;
    TransactionAttributeMap mAttributeMap;

public:
    TheaterGameResetResult(Transaction *ft);

    ~TheaterGameResetResult();

    // 0x83335330
    unsigned int GetReservationCount() const
    {
        return mReservationCount;
    }

    // 0x83335360
    const __int64 *GetReservations() const
    {
        return mReservations;
    }

    // 0x83335390
    const char *GetResetTicket() const
    {
        return mResetTicket;
    }

    // 0x833353C0
    unsigned int GetMaxPlayerCount() const
    {
        return mMaxPlayers;
    }

    // 0x833353F0
    const AttributeMap *GetAttributes() const
    {
        return &mAttributeMap;
    }
};

/// Result of the active player count request for a lobby.
class TheaterGetActivePlayerCountInLobbyResult
{
    int mCount;
    int mLobbyId;

public:
    // 0x832C85B0
    TheaterGetActivePlayerCountInLobbyResult(Transaction *ft)
    {
        mCount = ft->GetInt("COUNT", 0);
        mLobbyId = ft->GetInt("LID", 0);
    }

    // 0x832C8618
    int GetLobbyId() const
    {
        return mLobbyId;
    }

    // 0x832C8648
    int GetCount() const
    {
        return mCount;
    }
};

/// The data of one game in a game list: name, type, players per type, host, address, attributes.
class TheaterGetGameDataResult : public TheaterGameResult
{
    unsigned int mPlayerTypeCapacity[2];
    unsigned int mPlayerTypeCount[2];
    unsigned int mJoiningPlayers;
    unsigned int mQueuedPlayers;
    int mPort;
    int mFavPlayerCount;
    bool mIsFavorite;
    bool mIsPasswordRequired;
    char mName[128];
    char mHostPlayerName[128];
    __int64 mHostPlayerUserId;
    char mVersion[64];
    char mGameProtocolVersion[64];
    char mAddr[32];
    char mXuid[32];
    char mPlatform[32];
    TheaterJoinMode mJoinMode;
    TheaterGameType mGameType;
    TransactionAttributeMap mAttributeMap;

public:
    TheaterGetGameDataResult(Transaction *ft);

    // 0x832C9510
    TheaterJoinMode GetJoinMode() const
    {
        return mJoinMode;
    }

    // 0x832C9540
    const char *GetName() const
    {
        return mName;
    }

    // 0x832C9570
    TheaterGameType GetGameType() const
    {
        return mGameType;
    }

    // 0x832C95A0
    const char *GetVersion() const
    {
        return mVersion;
    }

    // 0x832C95D0
    const char *GetGameProtocolVersion() const
    {
        return mGameProtocolVersion;
    }

    // 0x832C9600
    unsigned int GetPlayerTypeCapacity(GamePlayerType playerType) const
    {
        return mPlayerTypeCapacity[playerType];
    }

    // 0x832C9640
    unsigned int GetPlayerTypeCount(GamePlayerType playerType) const
    {
        return mPlayerTypeCount[playerType];
    }

    // 0x832C9680
    unsigned int GetJoiningPlayers() const
    {
        return mJoiningPlayers;
    }

    // 0x832C96B0
    unsigned int GetQueuedPlayers() const
    {
        return mQueuedPlayers;
    }

    // 0x832C96E0
    const char *GetHostPlayerName() const
    {
        return mHostPlayerName;
    }

    // 0x832C9710
    __int64 GetHostPlayerUserId() const
    {
        return mHostPlayerUserId;
    }

    // 0x832C9740
    const char *GetIP() const
    {
        return mAddr;
    }

    // 0x832C9770
    int GetPort() const
    {
        return mPort;
    }

    // 0x832C97A0
    bool IsPasswordRequired() const
    {
        return mIsPasswordRequired;
    }

    // 0x832C97D0
    bool IsFavorite() const
    {
        return mIsFavorite;
    }

    // 0x832C9800
    int GetFavoritePlayerCount() const
    {
        return mFavPlayerCount;
    }

    // 0x832C9830
    const char *GetPlatform() const
    {
        return mPlatform;
    }

    const char *GetXuid() const;

    // 0x832C9860
    const AttributeMap *GetAttributes() const
    {
        return &mAttributeMap;
    }
};

/// Result of a game list request: game count and the lobby's counts.
class TheaterGetGameListResult
{
    int mGameDataCount;
    int mLobbyId;
    int mMaxGames;
    int mGameCount;

public:
    // 0x832C84B0
    TheaterGetGameListResult(Transaction *ft)
    {
        mGameDataCount = ft->GetInt("NUM-GAMES", 0);
        mLobbyId = ft->GetInt("LID", 0);
        mMaxGames = ft->GetInt("LOBBY-MAX-GAMES", 0);
        mGameCount = ft->GetInt("LOBBY-NUM-GAMES", 0);
    }

    // 0x832C8550
    int GetGameDataCount() const
    {
        return mGameDataCount;
    }

    // 0x832C8580
    int GetLobbyId() const
    {
        return mLobbyId;
    }

    int GetMaxGames() const;

    int GetGameCount() const;
};

/// Result of a lobby list request: lobby count.
class TheaterGetLobbyListResult
{
    int mLobbyCount;

public:
    // 0x832C82F0
    TheaterGetLobbyListResult(Transaction *ft)
    {
        mLobbyCount = ft->GetInt("NUM-LOBBIES", 0);
    }

    // 0x832C8340
    int GetLobbyCount() const
    {
        return mLobbyCount;
    }
};

/// Result of a region list request: region count.
class TheaterGetRegionListResult
{
    Transaction *mTransaction;
    int mRegionCount;

public:
    TheaterGetRegionListResult(Transaction *);

    int GetRegionCount() const;
};

/// Notice asking the host to acknowledge that it is still alive.
class TheaterHostAcknowledgeNoticeResult : public TheaterGameResult
{
public:
    TheaterHostAcknowledgeNoticeResult(Transaction *);
};

/// Notice that a host transfer finished: the new game and whether the old host stays.
class TheaterHostTransferFinishNoticeResult : public TheaterGameAddressResult
{
    int mNewGameRef;
    bool mHostAlive;

public:
    // 0x83333E58
    TheaterHostTransferFinishNoticeResult(Transaction *ft)
        : TheaterGameAddressResult(ft)
    {
        mNewGameRef = ft->GetInt("NGID", 0);
        mHostAlive = ft->GetBool("HKEEP", true);
    }

    // 0x83333EE0
    int GetNewGameRef()
    {
        return mNewGameRef;
    }

    // 0x833354B0
    bool IsHostAlive() const
    {
        return mHostAlive;
    }
};

/// Notice that a host transfer starts: new host player, persistent id and secret.
class TheaterHostTransferStartNoticeResult : public TheaterGameResult
{
    int mNewHostPlayerId;
    Guid mPersistentId;
    char mSecret[128];

public:
    TheaterHostTransferStartNoticeResult(Transaction *ft);

    // 0x83335420
    int GetNewHostPlayerId() const
    {
        return mNewHostPlayerId;
    }

    // 0x83335450
    const char *GetSecret() const
    {
        return mSecret;
    }

    // 0x83335480
    const Guid *GetPersistentId() const
    {
        return &mPersistentId;
    }
};

/// Result of a leave-game request.
class TheaterLeaveGameResult : public TheaterGameResult
{
public:
    TheaterLeaveGameResult(Transaction *);
};

/// The data of one lobby in a lobby list: name, locale, game counts and favorites.
class TheaterLobbyDataResult
{
    int mLobbyId;
    int mGamesPassed;
    int mFavGames;
    int mFavPlayers;
    int mMaxGames;
    int mGameCount;
    char mName[128];
    char mLocale[8];

public:
    // 0x832C83A0
    TheaterLobbyDataResult(Transaction *ft)
    {
        mLobbyId = ft->GetInt("LID", 0);
        ft->GetString("NAME", mName, sizeof(mName));
        mGamesPassed = ft->GetInt("PASSING", 0);
        mFavGames = ft->GetInt("FAVORITE-GAMES", 0);
        mFavPlayers = ft->GetInt("FAVORITE-PLAYERS", 0);
        ft->GetString("LOCALE", mLocale, sizeof(mLocale));
        mMaxGames = ft->GetInt("MAX-GAMES", 0);
        mGameCount = ft->GetInt("NUM-GAMES", 0);
    }

    // 0x832C9D08
    int GetLobbyId() const
    {
        return mLobbyId;
    }

    // 0x832C9D38
    const char *GetName() const
    {
        return mName;
    }

    // 0x832C9D68
    int GetGamesPassed() const
    {
        return mGamesPassed;
    }

    // 0x832C9D98
    int GetFavoriteGames() const
    {
        return mFavGames;
    }

    // 0x832C9DC8
    int GetFavoritePlayers() const
    {
        return mFavPlayers;
    }

    // 0x832C9DF8
    const char *GetLocale() const
    {
        return mLocale;
    }

    // 0x832C9E28
    int GetMaxGames() const
    {
        return mMaxGames;
    }

    // 0x832C9E58
    int GetGameCount() const
    {
        return mGameCount;
    }
};

/// Result of the Theater login transaction: the user name.
class TheaterLoginResult
{
    Transaction *mTransaction;
    char mName[128];

public:
    TheaterLoginResult(Transaction *);

    const char *GetName() const;
};

/// The data of one player of a game: ids, name and attributes.
class TheaterPlayerDataResult : public TheaterGameResult
{
    int mPlayerId;
    char mName[128];
    __int64 mUserId;
    TransactionAttributeMap mPlayerAttributeMap;

public:
    TheaterPlayerDataResult(Transaction *ft);

    // 0x832C87E8
    int GetPlayerId() const
    {
        return mPlayerId;
    }

    // 0x832CA2E8
    const char *GetName() const
    {
        return mName;
    }

    // 0x832CA318
    __int64 GetUserId() const
    {
        return mUserId;
    }

    // 0x832CA348
    const AttributeMap *GetPlayerAttributes() const
    {
        return &mPlayerAttributeMap;
    }
};

/// Notice that a player entered a game.
class TheaterPlayerEnteredResult
{
    int mPlayerId;

public:
    // 0x83334F20
    TheaterPlayerEnteredResult(Transaction *ft)
    {
        mPlayerId = ft->GetInt("PID", 0);
    }

    // 0x83334F70
    int GetPlayerId() const
    {
        return mPlayerId;
    }
};

/// Notice that a player entered the queue of a game: player, user, group and attributes.
class TheaterQueueEnterResult
{
    int mLID;
    int mGID;
    int mPID;
    __int64 mUID;
    __int64 mPlayGroupRef;
    unsigned int mGroupUIDCount;
    __int64 *mGroupUIDs;
    char mName[128];
    TransactionAttributeMap mRequestAttributes;

public:
    TheaterQueueEnterResult(Transaction *ft);

    ~TheaterQueueEnterResult();

    int GetLobbyRef() const;

    int GetGameRef() const;

    // 0x83336308
    int GetPlayerRef() const
    {
        return mPID;
    }

    // 0x83336338
    __int64 GetUserId() const
    {
        return mUID;
    }

    // 0x83336368
    const char *GetName() const
    {
        return mName;
    }

    // 0x83336398
    unsigned int GetGroupUserIdCount() const
    {
        return mGroupUIDCount;
    }

    // 0x833363C8
    __int64 GetPlayGroupRef() const
    {
        return mPlayGroupRef;
    }

    __int64 GetGroupUserIdAtIndex(unsigned int);

    // 0x833363F8
    const AttributeMap *GetRequestAttributes() const
    {
        return &mRequestAttributes;
    }
};

/// Notice of a player's queue position and the queue length.
class TheaterQueueInfoNotice : public TheaterGameResult
{
    int mQueuePos;
    int mQueueLen;

public:
    // 0x83334198
    TheaterQueueInfoNotice(Transaction *ft)
        : TheaterGameResult(ft)
    {
        mQueuePos = ft->GetInt("QPOS", 0);
        mQueueLen = ft->GetInt("QLEN", 0);
    }

    // 0x83334210
    int GetQueuePosition() const
    {
        return mQueuePos;
    }

    // 0x83334240
    int GetQueueLength() const
    {
        return mQueueLen;
    }
};

/// Notice that a player left the queue of a game.
class TheaterQueueLeaveResult
{
    int mLID;
    int mGID;
    int mPID;

public:
    // 0x83336428
    TheaterQueueLeaveResult(Transaction *ft)
    {
        mLID = ft->GetInt("LID", 0);
        mGID = ft->GetInt("GID", 0);
        mPID = ft->GetInt("PID", 0);
    }

    int GetLobbyRef() const;

    int GetGameRef() const;

    // 0x833364B0
    int GetPlayerRef() const
    {
        return mPID;
    }
};

/// The data of one region in a region list: name, locale, game and player counts.
class TheaterRegionDataResult
{
    int mRegionId;
    int mGameCount;
    int mPlayerCount;
    char mName[128];
    char mLocale[8];

public:
    TheaterRegionDataResult(Transaction *);

    int GetRegionId() const;

    const char *GetName() const;

    const char *GetLocale() const;

    int GetGameCount() const;

    int GetPlayerCount() const;
};

/// Notice that a player was removed from a game.
class TheaterRemovePlayerResult : public TheaterGameResult
{
    int mPlayerId;

public:
    TheaterRemovePlayerResult(Transaction *ft);

    // 0x833352A0
    int GetPlayerId() const
    {
        return mPlayerId;
    }
};

/// Notice that player reservations of a game were cancelled.
class TheaterReservationCancelledResult
{
    int mLID;
    int mGID;
    int *mReservations;
    unsigned int mReservationCount;
    Transaction *mft;

public:
    TheaterReservationCancelledResult(Transaction *ft);

    ~TheaterReservationCancelledResult();

    int GetLobbyRef() const;

    int GetGameRef() const;

    // 0x833355C0
    unsigned int GetReservationCount() const
    {
        return mReservationCount;
    }

    // 0x833355F0
    int GetReservationAtIndex(unsigned int index)
    {
        return mReservations[index];
    }
};

/// Notice of the player reservations of a game, and the cancelled ones.
class TheaterReservationNotifyResult
{
    int mLID;
    int mGID;
    int *mReservations;
    unsigned int mReservationCount;
    int *mCancelledReservations;
    unsigned int mCancelledReservationCount;
    Transaction *mft;

public:
    TheaterReservationNotifyResult(Transaction *ft);

    ~TheaterReservationNotifyResult();

    int GetLobbyRef() const;

    int GetGameRef() const;

    // 0x833354E0
    unsigned int GetReservationCount() const
    {
        return mReservationCount;
    }

    // 0x83335510
    int GetReservationAtIndex(unsigned int index)
    {
        return mReservations[index];
    }

    // 0x83335550
    unsigned int GetCancelledReservationCount() const
    {
        return mCancelledReservationCount;
    }

    // 0x83335580
    int GetCancelledReservationAtIndex(unsigned int index)
    {
        return mCancelledReservations[index];
    }
};

/// What a ReservePlayers request does with the reservations (hold, release, release all).
enum TheaterReserveAction
{
    THEATER_ACTION_HOLD = 0,
    THEATER_ACTION_RELEASE = 1,
    THEATER_ACTION_RELEASE_ALL = 2,
    THEATER_ACTION_COUNT = 3,
};

// The kinds of the Theater transactions (defined in theaterservice.cpp).
extern TransactionKind THEATER_TXN_CONNECT;
extern TransactionKind THEATER_TXN_LOGIN;
extern TransactionKind THEATER_TXN_GET_REGION_LIST;
extern TransactionKind THEATER_TXN_REGION_DATA;
extern TransactionKind THEATER_TXN_GET_LOBBY_LIST;
extern TransactionKind THEATER_TXN_LOBBY_DATA;
extern TransactionKind THEATER_TXN_GET_GAME_LIST;
extern TransactionKind THEATER_TXN_GET_GAME_DATA;
extern TransactionKind THEATER_TXN_GAME_DETAILS;
extern TransactionKind THEATER_TXN_PLAYER_DATA;
extern TransactionKind THEATER_TXN_CREATE_GAME;
extern TransactionKind THEATER_TXN_UPDATE_GAME_DATA;
extern TransactionKind THEATER_TXN_UPDATE_GAME_DETAILS;
extern TransactionKind THEATER_TXN_UPDATE_PLAYER_DATA;
extern TransactionKind THEATER_TXN_UPDATE_BRACKET;
extern TransactionKind THEATER_TXN_ENTER_GAME_REQUEST;
extern TransactionKind THEATER_TXN_ENTER_GAME_NOTICE;
extern TransactionKind THEATER_TXN_LEAVE_GAME;
extern TransactionKind THEATER_TXN_ENTER_GAME_HOST_REQUEST;
extern TransactionKind THEATER_TXN_ENTER_GAME_HOST_RESPONSE;
extern TransactionKind THEATER_TXN_QUEUE_INFO_NOTICE;
extern TransactionKind THEATER_TXN_PLAYER_ENTERED;
extern TransactionKind THEATER_TXN_PLAYER_EXITED;
extern TransactionKind THEATER_TXN_REMOVE_GAME;
extern TransactionKind THEATER_TXN_PING;
extern TransactionKind THEATER_TXN_SEND_HOST_MESSAGE;
extern TransactionKind THEATER_TXN_RECV_HOST_MESSAGE;
extern TransactionKind THEATER_TXN_KICK_PLAYER;
extern TransactionKind THEATER_TXN_GAME_REMOVED;
extern TransactionKind THEATER_TXN_KICK_GAME;
extern TransactionKind THEATER_TXN_REPORT_ABUSE;
extern TransactionKind THEATER_TXN_DISCONNECT;
extern TransactionKind THEATER_TXN_RESERVATION;
extern TransactionKind THEATER_TXN_KEEP;
extern TransactionKind THEATER_TXN_HGAM;
extern TransactionKind THEATER_TXN_GAME_RESET;
extern TransactionKind THEATER_TXN_GAME_RECLAIM;
extern TransactionKind THEATER_TXN_GET_PLAYER_COUNT;
extern TransactionKind THEATER_TXN_HOST_LOST;
extern TransactionKind THEATER_TXN_HOST_ACKNOWLEDGE;
extern TransactionKind THEATER_TXN_HOST_TRANSFER_REQUEST;
extern TransactionKind THEATER_TXN_HOST_TRANSFER_START_NOTICE;
extern TransactionKind THEATER_TXN_HOST_TRANSFER_RESPONSE;
extern TransactionKind THEATER_TXN_HOST_TRANSFER_FINISH_NOTICE;
extern TransactionKind THEATER_TXN_RESERVATION_NOTIFY;
extern TransactionKind THEATER_TXN_RESERVATION_CANCELLED;
extern TransactionKind THEATER_TXN_QUEUE_ENTER;
extern TransactionKind THEATER_TXN_QUEUE_LEAVE;
extern TransactionKind THEATER_TXN_DEQUEUE_PLAYER;
extern TransactionKind THEATER_TXN_QUEUE_KICK;
extern TransactionKind THEATER_TXN_QUEUE_UPDATE;

/// The Plasma Theater service interface (game listing and matchmaking), implemented by TheaterServiceImpl.
class TheaterService : public Service
{
public:
    virtual ~TheaterService();

    virtual void Connect(Transaction *, const char *, const char *, const char *, const char *, const char *) = 0;

    virtual void Login(Transaction *, const char *, const char *, const char *, const char *, const char *) = 0;

    virtual void GetRegionList(Transaction *) = 0;

    virtual void GetLobbyList(Transaction *, bool, bool, bool, bool, unsigned int, const AttributeMap *, const char *, const char *, const char *, const char *) = 0;

    virtual void GetGameList(Transaction *, int, TheaterGameType, bool, bool, bool, bool, unsigned int, const AttributeMap *, const char *, const char *, int, int, const char *, const char *) = 0;

    // Each overload set stays in this order: the compiler puts the overloads together in the
    // vtable, last-declared first (GetGameData: xuid, user id, user name, lobby/game id).
    virtual void GetGameData(Transaction *, int, int) = 0;

    virtual void GetGameData(Transaction *, const char *, TheaterGameType) = 0;

    virtual void GetGameData(Transaction *, __int64, TheaterGameType) = 0;

    virtual void GetGameData(Transaction *, const unsigned __int64 &, TheaterGameType) = 0;

    virtual void CreateGame(Transaction *, const TheaterCreateGameParams *, int) = 0;

    virtual void UpdateGameData(Transaction *, int, int, const char *, const AttributeMap *, TheaterJoinMode, const char *) = 0;

    virtual void UpdateGameData(Transaction *, int, int, TheaterJoinMode, unsigned int *const, unsigned int *const) = 0;

    virtual void UpdateGameDetails(Transaction *, int, int, const AttributeMap *) = 0;

    virtual void UpdatePlayerData(Transaction *, int, int, int, const AttributeMap *, int) = 0;

    virtual void UpdateBracket(Transaction *, int, int, bool) = 0;

    virtual void EnterGameRequest(Transaction *, int, int, int, int, const AttributeMap *, __int64 *const, unsigned int, GamePlayerType, __int64) = 0;

    virtual void EnterGameRequest(Transaction *, const char *, int, int, TheaterGameType, const AttributeMap *, __int64 *const, unsigned int, GamePlayerType, __int64) = 0;

    virtual void EnterGameRequest(Transaction *, __int64, int, int, TheaterGameType, const AttributeMap *, __int64 *const, unsigned int, GamePlayerType, __int64) = 0;

    virtual void EnterGameRequest(Transaction *, const unsigned __int64 &, int, int, TheaterGameType, const AttributeMap *, __int64 *const, unsigned int, GamePlayerType, __int64) = 0;

    virtual void LeaveGame(Transaction *, int, int) = 0;

    virtual void EnterGameHostResponse(Transaction *, int, int, bool, int, int) = 0;

    virtual void PlayerEntered(Transaction *, int, int, int, const NameValuePair<char const *> *const, unsigned int) = 0;

    virtual void PlayerExited(Transaction *, int, int, int) = 0;

    virtual void RemoveGame(Transaction *, int, int) = 0;

    virtual void RemoveGame(Transaction *, TheaterGameType) = 0;

    virtual void Ping(Transaction *) = 0;

    virtual void ReportAbuse(Transaction *, int, int, int, TheaterAbuseType, const char *) = 0;

    virtual void ReservePlayers(Transaction *, int, int, const __int64 *const, unsigned int, TheaterReserveAction, int) = 0;

    virtual void GetActivePlayerCountInLobby(Transaction *, int) = 0;

    virtual void SignalHostLost(Transaction *, int, int, int) = 0;

    virtual void RespondToHostAcknowledge(Transaction *, int, int) = 0;

    virtual void TransferHost(Transaction *, int, int, int, bool) = 0;

    virtual void RespondToHostTransferRequest(Transaction *, int, int, int, int, const XNKID *) = 0;

    virtual void QueueKick(Transaction *, int, int, int, int) = 0;

    virtual void DequeuePlayerForEntry(Transaction *, int, int, int) = 0;

    virtual void QueueUpdate(Transaction *, int, int, const int *const, unsigned int) = 0;
};

/// Maps an Xbox LIVE language code to a locale string.
struct XblLanguageMap
{
    unsigned int xbLanguageCode;
    const char *xbLocale;
};

Service *CreateTheaterService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_INTERNAL_THEATERSERVICE_H
