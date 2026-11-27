// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online layer's shared enumerations (achievements, challenges, attributes, events, errors,
/// limits) and the messages the peers of an online game send each other.

#ifndef NETMESSAGES_H
#define NETMESSAGES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netforwards.h"
#include "NetPtr.h"
#include "Command/Command.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/string.h"

struct ProtoHttpRefT;  // DirtySDK protohttp.h (HttpFileHandle::mRef)

namespace Sk8 {
namespace Net {

/// The game's achievements (AT_Count of them), as granted and removed through the online layer.
enum AchievementType
{
    AT_Fasionista = 0,
    AT_OnYourWay = 1,
    AT_TheGraduate = 2,
    AT_FootyEqualsFootage = 3,
    AT_AfternoonFreeskater = 4,
    AT_Fanboy = 5,
    AT_AccessSanVanelona = 6,
    AT_YearsBest = 7,
    AT_SkateroftheYear = 8,
    AT_XGamesGold = 9,
    AT_UrbanLegend = 10,
    AT_HalfwayThere = 11,
    AT_TrickedOut = 12,
    AT_KeepPlaying = 13,
    AT_MasterFlicker = 14,
    AT_AmateurRacer = 15,
    AT_AmateurTrickster = 16,
    AT_ProRacer = 17,
    AT_ProTrickster = 18,
    AT_IconRacer = 19,
    AT_IconTrickster = 20,
    AT_OnlineAddict = 21,
    AT_TryOnline = 22,
    AT_Voyeur = 23,
    AT_Exhibitionist = 24,
    AT_SkatesTopModel = 25,
    AT_SkateCelebrity = 26,
    AT_WarmingUp = 27,
    AT_EnFuego = 28,
    AT_EnduringIcon = 29,
    AT_Youreawinner = 30,
    AT_HostwiththeMost = 31,
    AT_KeystotheCity = 32,
    AT_Headhunter = 33,
    AT_FlowAndStyle = 34,
    AT_Rocketman = 35,
    AT_AmSkater = 36,
    AT_HookedUp = 37,
    AT_ProSkater = 38,
    AT_WithoutFootageitsFiction = 39,
    AT_KingoftheHighway = 40,
    AT_ContestPro = 41,
    AT_Photogenic = 42,
    AT_Uninsurable = 43,
    AT_Count = 44,
    AT_Invalid = 44,
};

/// The attributes an online game is published with (game version and mode, challenge type and key,
/// skills, ping site, privacy, size, observers, ranking).
enum AttributeType
{
    Attribute_GameVersion = 0,
    Attribute_GameMode = 1,
    Attribute_ChallengeType = 2,
    Attribute_ChallengeKey = 3,
    Attribute_SkillRace = 4,
    Attribute_SkillTrick = 5,
    Attribute_PingSite = 6,
    Attribute_IsPrivate = 7,
    Attribute_MaxPlayers = 8,
    Attribute_AcceptObservers = 9,
    Attribute_IsRanked = 10,
    Attribute_TopRanked = 11,
    Attribute_Count = 12,
    Attribute_Invalid = 12,
};

/// The skill a challenge ranks: none, racing or tricks.
enum ChallengeSkillType
{
    Skill_Ignore = 0,
    Skill_Race = 1,
    Skill_Trick = 2,
};

/// The online challenge types (game modes); Challenge_Invalid (= Challenge_Count) means none.
enum ChallengeType
{
    Challenge_SKATE = 0,
    Challenge_BestTrick = 1,
    Challenge_OwnTheSpot = 2,
    Challenge_Lap = 3,
    Challenge_Gate = 4,
    Challenge_Jam = 5,
    Challenge_SpotRace = 6,
    Challenge_DeathRace = 7,
    Challenge_LastManStanding = 8,
    Challenge_OnlineFreeSkate = 9,
    Challenge_Count = 10,
    Challenge_Invalid = 10,
    Challenge_Begin = 0,
    Challenge_None = -1,
};

/// Server configuration values the game reads by tag (environment, timeouts, play-now thresholds,
/// game counts, upload slots, content rating age).
enum ConfigTag
{
    Tag_Invalid = -1,
    Tag_ServerEnv = 0,
    Tag_PoolTimeout = 1,
    Tag_Threshold_1 = 2,
    Tag_MinPlayer_1 = 3,
    Tag_Threshold_2 = 4,
    Tag_MinPlayer_2 = 5,
    Tag_MaxGames_SkateTV = 6,
    Tag_VideoSlots = 7,
    Tag_ScreenSlots = 8,
    Tag_ReplaySlots = 9,
    Tag_ContentRatingAge = 10,
    Tag_Count = 11,
};

/// Why connecting to the online service failed.
enum ConnectionError
{
    CE_ConectionFailed = 1,
    CE_ServiceProvider_NotAvailable = 2,
    CE_ServiceProvider_NotValidProfile = 3,
    CE_ServiceProvider_Busy = 4,
    CE_ServiceProvider_UpdateRequired = 5,
    CE_NoNetworkCable = 6,
    CE_Unknown = 7,
};

/// The attributes uploaded content is stored with: slot, size and game version.
enum ContentAttribute
{
    CA_Slot = 0,
    CA_Size = 1,
    CA_GameVersion = 2,
    CA_Count = 3,
};

/// The kind of content an upload or download carries (screenshot, replay, video, recipe, ...).
enum ContentType
{
    CT_Unknown = 0,
    CT_ScreenShot = 1,
    CT_Replay = 2,
    CT_Video = 3,
    CT_Adidas = 4,
    CT_Recipe = 5,
    CT_Thumbnail = 6,
    CT_AdidasKeyUsed = 7,
    CT_Count = 8,
};

/// The result of looking up an online game.
enum GameLookupError
{
    GLE_NO_ERROR = 0,
    GLE_GAME_NOT_FOUND = 1,
    GLE_ERROR = 2,
};

/// The requests the game sends to the online layer (InputEvent::mType).
enum InputEventType
{
    IE_Invalid = 0,
    IE_CreateAccount = 1,
    IE_Connect = 2,
    IE_Disconnect = 3,
    IE_EnumGames = 4,
    IE_JoinGame = 5,
    IE_JoinGame_UserId = 6,
    IE_LeaveGame = 7,
    IE_SetVoiceEnable = 8,
    IE_StartGame = 9,
    IE_GetFriendList = 10,
    IE_GetSkatingWith = 11,
    IE_Stats_GetSkillForOwners = 12,
    IE_ShowPlayerReview = 13,
    IE_ShowFriendsRequest = 14,
    IE_ShowGamerCard = 15,
    IE_ShowMessageCompose = 16,
    IE_ShowGameInvite = 17,
    IE_PlayNow = 18,
    IE_CancelPlayNow = 19,
    IE_GetRecentSkatersList = 20,
    IE_AddRecentPlayersToList = 21,
    IE_RemoveRecentPlayersFromList = 22,
    IE_DeleteAllRecentPlayers = 23,
    IE_JoinGame_GameInvite = 24,
    IE_LookupGame = 25,
    IE_GrantAchievement = 26,
    IE_RemoveAchievement = 27,
    IE_LookupProgression = 28,
};

/// Why a player was removed from an online game.
enum KickReason
{
    KR_Unknown = -1,
    KR_KickedByGameHost = 4,
    KR_KickedForInactivity = 5,
    KR_KickedDirtyDisc = 6,
};

/// Sizes and counts of the online layer: players per game, name and attribute sizes, upload chunk
/// and batch sizes, stats and history limits.
enum Limits
{
    MAX_GAME_PLAYERS_SKATE = 4,
    MAX_GAME_PLAYERS = 6,
    MAX_GAME_PLAYERS_PS3 = 4,
    MAX_SPECTATORS = 12,
    MAX_NET_PLAYERS = 18,
    MAX_USERNAME_SIZE = 32,
    MAX_UPLOAD_CLIENTS = 32,
    MAX_UPLOAD_QUEUE = 16,
    MAX_UPLOAD_CHUNK_SIZE = 1024,
    MAX_UPLOAD_BATCH_SHIFT = 5,
    MAX_UPLOAD_BATCH_SIZE = 32,
    MAX_NUM_RECENT_SKATERS = 50,
    MAX_ATTRIBUTE_NAME_SIZE = 32,
    MAX_ATTRIBUTE_VALUE_SIZE = 64,
    MAX_NUMBER_OF_STATS = 4,
    MAX_STAT_KEY_SIZE = 64,
    MAX_STAT_TEXT_SIZE = 255,
    MAX_STATS_NUM_STATS = 64,
    MAX_STATS_NUM_USERS = 100,
    MAX_PLAY_HISTORY = 20,
};

/// The id of each message type (Message::GetType), the index of its factory in kFactory.
enum MessageType
{
    MT_Invalid = 0,
    MT_Broadcast = 1,
    MT_Broadcasted = 2,
    MT_GameLoadDone = 3,
    MT_GameSync = 4,
    MT_GameReset = 5,
    MT_GameRequest = 6,
    MT_GameAttributes = 7,
    MT_GameComplete = 8,
    MT_GameResults = 9,
    MT_GameAllPlayersComplete = 10,
    MT_GameFinalResults = 11,
    MT_GameTimersData = 12,
    MT_GameExitPostChallenge = 13,
    MT_GameLoadRequest = 14,
    MT_GameResetAttributes = 15,
    MT_GameRequestReset = 16,
    MT_GameRequestChange = 17,
    MT_GameChange = 18,
    MT_GameRemovePlayer = 19,
    MT_GameRecipeRequest = 20,
    MT_GameRecipeHead = 21,
    MT_GameRecipeData = 22,
    MT_GameQOSInfo = 23,
    MT_UploadMetaData = 24,
    MT_UploadStart = 25,
    MT_UploadBatch = 26,
    MT_UploadChunk = 27,
    MT_UploadResponse = 28,
    MT_UploadComplete = 29,
    MT_AdidasKeyRequest = 30,
    MT_AdidasKeyResult = 31,
    MT_Count = 32,
};

/// What a game reset goes back to: skating in the lobby or the challenge.
enum ResetType
{
    Reset_LobbySkate = 0,
    Reset_Challenge = 1,
};

/// The errors the online layer reports to the game (OE_Error events).
enum OutputErrorType
{
    OE_ERROR_COMMUNICATOR_NOT_EXIST = 0,
    OE_ERROR_COMMLOCALUSER_NOT_EXIST = 1,
    OE_ERROR_NO_GAME_OR_GAME_MANAGER = 2,
    OE_ERROR_TRANSACTION_ERROR = 3,
    OE_ERROR_TRANSACTION_USER_DATA_ERROR = 4,
    OE_ERROR_CONNECTION_FAILED = 5,
    OE_ERROR_SIGN_IN_ERROR = 6,
    OE_ERROR_ONLOBBYLIST = 7,
    OE_ERROR_ONGAMELIST = 8,
    OE_ERROR_ONGAMESTART = 9,
    OE_ERROR_RANKING_SERVER_ERROR = 10,
    OE_ERROR_PLAYNOW_FAILED = 11,
    OE_ERROR_ONLINE_FRIENDS_REQUEST_FAILED = 12,
};

/// The events the online layer reports to the game (OutputEvent::mType).
enum OutputEventType
{
    OE_Invalid = 0,
    OE_DisplayCreateAccount = 1,
    OE_Connected = 2,
    OE_Disconnected = 3,
    OE_Error = 4,
    OE_LobbyList = 5,
    OE_GameList = 6,
    OE_GameJoined = 7,
    OE_GameJoinFailed = 8,
    OE_GameQueued = 9,
    OE_GameQueuePositionUpdate = 10,
    OE_GameLeft = 11,
    OE_GameQueuedLeft = 12,
    OE_PlayerJoin = 13,
    OE_PlayerLeave = 14,
    OE_GameStart = 15,
    OE_FriendList = 16,
    OE_PlayersSkatingWith = 17,
    OE_OnUserPresenceUpdated = 18,
    OE_OnFriendAdded = 19,
    OE_OnFriendRemoved = 20,
    OE_OnTransactionCompleted = 21,
    OE_OnTransactionCanceled = 22,
    OE_PlayNowResult = 23,
    OE_PlayNowJoinGame = 24,
    OE_UpdatePlayersList = 25,
    OE_RecentSkatersListUpdated = 26,
    OE_GameDetail = 27,
    OE_AchievementGranted = 28,
    OE_AchievementRemoved = 29,
    OE_ProgressionLevelChange = 30,
    OE_ProgressionLookup = 31,
};

/// The outcome of a play-now (quick match) request.
enum PlayNowResult
{
    PNR_Invalid = 0,
    PNR_Canceled = 1,
    PNR_NoMatch = 2,
    PNR_NoServer = 3,
    PNR_Success = 4,
};

/// What a play-now request does: create a game, join an existing one or find a server.
enum PlayNowType
{
    PNT_Invalid = 0,
    PNT_CreateGame = 1,
    PNT_FindExistingGame = 2,
    PNT_FindServer = 3,
};

/// The city district shown in a user's online presence.
enum PresenceDistrict
{
    PD_NotAvailable = 0,
    PD_Financial = 1,
    PD_Urban = 2,
    PD_OldTown = 3,
    PD_Suburbs = 4,
    PD_XGames = 5,
    PD_PlanB = 6,
};

/// A skater's online progression level: amateur, pro or icon.
enum ProgressionLevel
{
    PL_Unknown = 0,
    PL_Amateur = 1,
    PL_Pro = 2,
    PL_Icon = 3,
    PL_Count = 4,
    PL_Invalid = 4,
};

/// The two online progression tracks: racing and tricks.
enum ProgressionType
{
    PT_Race = 0,
    PT_Trick = 1,
    PT_Count = 2,
    PT_Invalid = 2,
};

/// A user's progression level on one track, as looked up online.
struct ProgressionLookupResult
{
    __int64 userId;
    ProgressionType progressionType;
    ProgressionLevel progressionLevel;
};

/// The time period of ranking stats.
enum RankingStatsPeriodType
{
    RSPT_PERIOD_INDEFINITE = 1,
    RSPT_PERIOD_DAILY = 2,
    RSPT_PERIOD_WEEKLY = 4,
    RSPT_PERIOD_BIWEEKLY = 8,
    RSPT_PERIOD_MONTHLY = 16,
};

/// What a Message_GameRequest asks the game host for.
enum RequestType
{
    Request_Invalid = 0,
    Request_StartGame = 1,
    Request_CloseGameForJoin = 2,
    Request_OpenGameForJoin = 3,
    Request_GameAttributes = 4,
    Request_DebugReset = 5,
    Request_OpenPrivateGameToPublic = 6,
    Request_KickPlayer = 7,
    Request_Pause = 8,
    Request_DirtyDiscErrorKickMe = 9,
    Request_Heartbeat = 10,
    Request_EditReplay = 11,
    Request_Count = 12,
};

/// The state of the connection to the online service.
enum ServiceState
{
    SS_Disconnected = 0,
    SS_ConnectionStarted = 1,
    SS_Connecting = 2,
    SS_LogginIn = 3,
    SS_SubSystemConnect = 4,
    SS_Connected = 5,
};

/// Why signing in to (or creating) an online account failed.
enum SignInError
{
    SIE_AUTH_FAIL = 100,
    SIE_ACCT_NOT_FOUND = 101,
    SIE_ACCT_DISABLED = 102,
    SIE_ACCT_BANNED = 103,
    SIE_ACCT_DEACTIVATED = 250,
    SIE_FAILED_TO_CONNECT_TO_EASERVER = 251,
    SIE_CREATE_ACCOUNT_INVALID_BIRTHDATE = 252,
    SIE_CREATE_ACCOUNT_GENERIC_ERROR = 253,
    SIE_PS3_CONTNET_RESTRICTED = 254,
};

/// Which games the spectator mode lists.
enum SpectatorModeFilter
{
    SMF_Invalid = 0,
    SMF_TOPRANK = 1,
    SMF_MOST_POPULAR = 2,
    SMF_RANKED = 3,
    SMF_UNRANKED = 4,
    SMF_FREESKATE = 5,
    SMF_FRIEND = 6,
};

/// Content formats (JPEG, DXT1/DXT5 textures, VP6 video), used by the online tests.
enum TestType
{
    TT_Jpg = 0,
    TT_DXT1 = 1,
    TT_DXT1_360 = 2,
    TT_DXT5 = 3,
    TT_DXT5_360 = 4,
    TT_VP6 = 5,
};

/// The kinds of online service transactions (stats and ranking queries, play history, recent
/// skaters, content blobs).
enum TransactionType
{
    TT_Invalid = 0,
    TT_GetSkillForOwners = 1,
    TT_GetUserProfile = 2,
    TT_GetUserRankingSummary = 3,
    TT_GetOverallStatsForUsers = 4,
    TT_GetOverallStatsForTopNUsers = 5,
    TT_GetSkillOverallStatsForUsers = 6,
    TT_GetSkillOverallStatsForTopNUsers = 7,
    TT_GetChallengeStatsForUsers = 8,
    TT_GetChallengeStatsForTopNUsers = 9,
    TT_GetSKATEStatsForUsers = 10,
    TT_GetSKATEStatsForTopNUsers = 11,
    TT_GetOTSStatsForUsers = 12,
    TT_GetOTSStatsForTopNUsers = 13,
    TT_GetAchievementStats = 14,
    TT_SetStat = 15,
    TT_GetPlayHistory = 16,
    TT_GetRecentSkaterUserIds = 17,
    TT_UpdateRecentSkaterUserIds = 18,
    TT_PostContentBlob = 19,
    TT_PostThumbnailBlob = 20,
    TT_GetContentBlob = 21,
    TT_DeleteBlob = 22,
    TT_DeleteContentBlob = 23,
    TT_RateBlob = 24,
    TT_ListContentBlobs = 25,
    TT_ListNewestContentBlobs = 26,
    TT_GetTopNRatedBlobs = 27,
    TT_GetTopNDownloadedBlobs = 28,
    TT_FindUsedAdidasKey = 29,
    TT_GetTermsOfService = 30,
    TT_UpdateAccountInfo = 31,
    TT_GetAccountInfo = 32,
    TT_GetHTTPFileHeader = 33,
    TT_GetHTTPFile = 34,
    TT_GetAnnouncements = 35,
    TT_Count = 36,
};

/// How a player's challenge ended (NUM_FINISH_REASONS kinds).
enum eFinishReason
{
    FINISH_REASON_NOT_FINISHED = 0,
    FINISH_REASON_NORMAL_COMPLETION = 1,
    FINISH_REASON_TIME_UP = 2,
    FINISH_REASON_PLAYER_DISCONNECT = 3,
    FINISH_REASON_KNOCKED_OUT = 4,
    FINISH_REASON_INACTIVE = 5,
    NUM_FINISH_REASONS = 6,
};

} // namespace Net
} // namespace Sk8

namespace Sk8 {

class ByteStream;

namespace Net {

class IEventListener;   // net/netinterfaces.h
class ITransaction;     // net/netinterfaces.h

/// An achievement's names and its platform id and points.
struct AchievementInfo
{
    const char *name;
    const char *friendlyName;
    int platformId;
    int points;
};

/// A challenge type with its skill, name and the keys of its stats.
struct ChallengeInfo
{
    ChallengeType type;
    ChallengeSkillType skill;
    const char *name;
    char overallStatKey[64];
    char numStatKey[64];
    char topStatKey[64];
};

/// Predicate that finds a pending transaction (with its listener) by its Plasma transaction id.
struct FindTransactionByPlasmaTransId
{
private:
    int mId;

public:
    FindTransactionByPlasmaTransId(int id);

    bool operator()(const eastl::pair<Ptr<ITransaction>,IEventListener *> &entry) const;
};

/// A file read over HTTP: the ProtoHttp request, its URL, read position and size.
struct HttpFileHandle
{
    ProtoHttpRefT *mRef;
    char mUrl[256];
    unsigned int mPos;
    unsigned int mSize;
};

/// A message the peers of an online game send each other (reference counted through Ptr). Each
/// message class has a MessageType id (GetType), its name without the "Message_" prefix
/// (GetName), whether it must go over the reliable channel (Reliable), and writes and reads its
/// members to and from a ByteStream (Pack/Unpack). Message::Create makes a message from its id
/// through kFactory; the Create/Cast/PtrCast every message class declares make or convert to that
/// class (NULL when the message has another type).
class Message : public PtrBase
{
public:
    // 0x833B2F98
    virtual ~Message()
    {
    }

    virtual unsigned char GetType() const = 0;

    virtual const char *GetName() const = 0;

    virtual bool Reliable() const = 0;

    // 0x833B2FA8
    virtual void Pack(Sk8::ByteStream &bs) const
    {
    }

    // 0x833B2FB0
    virtual void Unpack(Sk8::ByteStream &bs)
    {
    }

    static Message *Create(unsigned char type);
};

/// Asks for an adidas promotion key.
class Message_AdidasKeyRequest : public Message
{
    typedef Net::Ptr<Message_AdidasKeyRequest> Ptr;
    typedef Net::AutoPtr<Message_AdidasKeyRequest> AutoPtr;
    typedef Net::CastPtr<Message_AdidasKeyRequest> CastPtr;

public:
    // 0x82C33F20
    static Message_AdidasKeyRequest *Create()
    {
        return Cast(Message::Create(MT_AdidasKeyRequest));
    }

    // 0x82C1DE30
    static Message_AdidasKeyRequest *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_AdidasKeyRequest)
            return NULL;
        return static_cast<Message_AdidasKeyRequest *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3C58
    virtual unsigned char GetType() const
    {
        return MT_AdidasKeyRequest;
    }

    // 0x833B3C60
    virtual const char *GetName() const
    {
        return "AdidasKeyRequest";
    }

    // 0x833B3C70
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3C18
    Message_AdidasKeyRequest()
    {
    }
};

/// The answer to Message_AdidasKeyRequest: the key, or why there is none.
class Message_AdidasKeyResult : public Message
{
    typedef Net::Ptr<Message_AdidasKeyResult> Ptr;
    typedef Net::AutoPtr<Message_AdidasKeyResult> AutoPtr;
    typedef Net::CastPtr<Message_AdidasKeyResult> CastPtr;
public:
    enum RequestResult
    {
        RR_Invalid = -1,
        RR_Success = 0,
        RR_NoMoreKeys = 1,
        RR_BlobServiceError = 2,
    };

    Message_AdidasKeyResult::RequestResult mResult;
    eastl::basic_string<char,eastl::allocator> mKey;

    static Message_AdidasKeyResult *Create()
    {
        return Cast(Message::Create(MT_AdidasKeyResult));
    }

    // 0x82C1DEA0
    static Message_AdidasKeyResult *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_AdidasKeyResult)
            return NULL;
        return static_cast<Message_AdidasKeyResult *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B7028
    virtual unsigned char GetType() const
    {
        return MT_AdidasKeyResult;
    }

    // 0x833B7030
    virtual const char *GetName() const
    {
        return "AdidasKeyResult";
    }

    // 0x833B7040
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B6FA0
    Message_AdidasKeyResult()
        : mResult(RR_Invalid)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Wraps a message to be sent on to every peer.
class Message_Broadcast : public Message
{
    typedef Net::Ptr<Message_Broadcast> Ptr;
    typedef Net::AutoPtr<Message_Broadcast> AutoPtr;
    typedef Net::CastPtr<Message_Broadcast> CastPtr;
public:
    Net::Ptr<Message> mMessage;

    // 0x82CCD878
    static Message_Broadcast *Create()
    {
        return Cast(Message::Create(MT_Broadcast));
    }

    // 0x82CBE2C0
    static Message_Broadcast *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_Broadcast)
            return NULL;
        return static_cast<Message_Broadcast *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B4FB8
    virtual unsigned char GetType() const
    {
        return MT_Broadcast;
    }

    // 0x833B4FC0
    virtual const char *GetName() const
    {
        return "Broadcast";
    }

    // 0x833B4FD0
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B4F78
    Message_Broadcast()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A broadcast message as delivered, with the id of the peer it came from.
class Message_Broadcasted : public Message
{
    typedef Net::Ptr<Message_Broadcasted> Ptr;
    typedef Net::AutoPtr<Message_Broadcasted> AutoPtr;
    typedef Net::CastPtr<Message_Broadcasted> CastPtr;
public:
    __int64 mFromID;
    Net::Ptr<Message> mMessage;

    static Message_Broadcasted *Create()
    {
        return Cast(Message::Create(MT_Broadcasted));
    }

    // 0x82CBE330
    static Message_Broadcasted *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_Broadcasted)
            return NULL;
        return static_cast<Message_Broadcasted *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B30A0
    virtual unsigned char GetType() const
    {
        return MT_Broadcasted;
    }

    // 0x833B30A8
    virtual const char *GetName() const
    {
        return "Broadcasted";
    }

    // 0x833B30B8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3058
    Message_Broadcasted()
        : mFromID(INVALID_PEERID)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Every player has completed the challenge.
class Message_GameAllPlayersComplete : public Message
{
    typedef Net::Ptr<Message_GameAllPlayersComplete> Ptr;
    typedef Net::AutoPtr<Message_GameAllPlayersComplete> AutoPtr;
    typedef Net::CastPtr<Message_GameAllPlayersComplete> CastPtr;

public:
    static Message_GameAllPlayersComplete *Create()
    {
        return Cast(Message::Create(MT_GameAllPlayersComplete));
    }

    // 0x82C1D6C0
    static Message_GameAllPlayersComplete *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameAllPlayersComplete)
            return NULL;
        return static_cast<Message_GameAllPlayersComplete *>(msg);
    }

    // 0x82C33840
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B33E0
    virtual unsigned char GetType() const
    {
        return MT_GameAllPlayersComplete;
    }

    // 0x833B33E8
    virtual const char *GetName() const
    {
        return "GameAllPlayersComplete";
    }

    // 0x833B33F8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B33A0
    Message_GameAllPlayersComplete()
    {
    }
};

/// The game's attribute values (one per AttributeType) and the time the game locks.
class Message_GameAttributes : public Message
{
    typedef Net::Ptr<Message_GameAttributes> Ptr;
    typedef Net::AutoPtr<Message_GameAttributes> AutoPtr;
    typedef Net::CastPtr<Message_GameAttributes> CastPtr;
public:
    char mAttributes[12][64];
    unsigned __int64 mLockTime;

    static Message_GameAttributes *Create()
    {
        return Cast(Message::Create(MT_GameAttributes));
    }

    // 0x82C1D570
    static Message_GameAttributes *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameAttributes)
            return NULL;
        return static_cast<Message_GameAttributes *>(msg);
    }

    // 0x82C33698
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3278
    virtual unsigned char GetType() const
    {
        return MT_GameAttributes;
    }

    // 0x833B3280
    virtual const char *GetName() const
    {
        return "GameAttributes";
    }

    // 0x833B3290
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3238
    Message_GameAttributes()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A change of the game's challenge (type and key) and the time it takes effect.
class Message_GameChange : public Message
{
    typedef Net::Ptr<Message_GameChange> Ptr;
    typedef Net::AutoPtr<Message_GameChange> AutoPtr;
    typedef Net::CastPtr<Message_GameChange> CastPtr;
public:
    ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;
    unsigned __int64 mChangeTime;
    bool mChange;

    static Message_GameChange *Create()
    {
        return Cast(Message::Create(MT_GameChange));
    }

    // 0x82C1D9D0
    static Message_GameChange *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameChange)
            return NULL;
        return static_cast<Message_GameChange *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3718
    virtual unsigned char GetType() const
    {
        return MT_GameChange;
    }

    // 0x833B3720
    virtual const char *GetName() const
    {
        return "GameChange";
    }

    // 0x833B3730
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B36C0
    Message_GameChange()
        : mChallengeType(Challenge_Invalid), mChallengeKey((unsigned __int64)-1), mChangeTime(0), mChange(false)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A player has completed the challenge.
class Message_GameComplete : public Message
{
    typedef Net::Ptr<Message_GameComplete> Ptr;
    typedef Net::AutoPtr<Message_GameComplete> AutoPtr;
    typedef Net::CastPtr<Message_GameComplete> CastPtr;

public:
    // 0x82C337C8
    static Message_GameComplete *Create()
    {
        return Cast(Message::Create(MT_GameComplete));
    }

    // 0x82C1D650
    static Message_GameComplete *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameComplete)
            return NULL;
        return static_cast<Message_GameComplete *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3370
    virtual unsigned char GetType() const
    {
        return MT_GameComplete;
    }

    // 0x833B3378
    virtual const char *GetName() const
    {
        return "GameComplete";
    }

    // 0x833B3388
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3330
    Message_GameComplete()
    {
    }
};

/// Ends the stage after a challenge (results).
class Message_GameExitPostChallenge : public Message
{
    typedef Net::Ptr<Message_GameExitPostChallenge> Ptr;
    typedef Net::AutoPtr<Message_GameExitPostChallenge> AutoPtr;
    typedef Net::CastPtr<Message_GameExitPostChallenge> CastPtr;

public:
    static Message_GameExitPostChallenge *Create()
    {
        return Cast(Message::Create(MT_GameExitPostChallenge));
    }

    // 0x82C1D810
    static Message_GameExitPostChallenge *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameExitPostChallenge)
            return NULL;
        return static_cast<Message_GameExitPostChallenge *>(msg);
    }

    // 0x82C33A68
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B34C0
    virtual unsigned char GetType() const
    {
        return MT_GameExitPostChallenge;
    }

    // 0x833B34C8
    virtual const char *GetName() const
    {
        return "GameExitPostChallenge";
    }

    // 0x833B34D8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3480
    Message_GameExitPostChallenge()
    {
    }
};

/// One player's final result in a game: ranking, time, score, finish reason, progression points.
struct PlayerStats
{
    __int64 mID;
    short mRanking;
    float mTime;
    unsigned int mScore;
    unsigned int mFinishReason;
    unsigned int mProgressionPoints;
};

/// The final results of every player of the game.
class Message_GameFinalResults : public Message
{
    typedef Net::Ptr<Message_GameFinalResults> Ptr;
    typedef Net::AutoPtr<Message_GameFinalResults> AutoPtr;
    typedef Net::CastPtr<Message_GameFinalResults> CastPtr;
public:
    PlayerStats mPlayerStats[6];
    int mPlayerCount;

    static Message_GameFinalResults *Create()
    {
        return Cast(Message::Create(MT_GameFinalResults));
    }

    // 0x82C1D730
    static Message_GameFinalResults *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameFinalResults)
            return NULL;
        return static_cast<Message_GameFinalResults *>(msg);
    }

    // 0x82C338F8
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3DD8
    virtual unsigned char GetType() const
    {
        return MT_GameFinalResults;
    }

    // 0x833B3DE0
    virtual const char *GetName() const
    {
        return "GameFinalResults";
    }

    // 0x833B3DF0
    virtual bool Reliable() const
    {
        return true;
    }

    Message_GameFinalResults();    // defined in NetMessages.cpp

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A peer has finished loading the game.
class Message_GameLoadDone : public Message
{
    typedef Net::Ptr<Message_GameLoadDone> Ptr;
    typedef Net::AutoPtr<Message_GameLoadDone> AutoPtr;
    typedef Net::CastPtr<Message_GameLoadDone> CastPtr;

public:
    // 0x82C334B0
    static Message_GameLoadDone *Create()
    {
        return Cast(Message::Create(MT_GameLoadDone));
    }

    // 0x82C1D490
    static Message_GameLoadDone *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameLoadDone)
            return NULL;
        return static_cast<Message_GameLoadDone *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3190
    virtual unsigned char GetType() const
    {
        return MT_GameLoadDone;
    }

    // 0x833B3198
    virtual const char *GetName() const
    {
        return "GameLoadDone";
    }

    // 0x833B31A8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3150
    Message_GameLoadDone()
    {
    }
};

/// The host asks the peers to load the game (numbered request).
class Message_GameLoadRequest : public Message
{
    typedef Net::Ptr<Message_GameLoadRequest> Ptr;
    typedef Net::AutoPtr<Message_GameLoadRequest> AutoPtr;
    typedef Net::CastPtr<Message_GameLoadRequest> CastPtr;
public:
    unsigned int mRequestNumber;

    // 0x82C33B20
    static Message_GameLoadRequest *Create()
    {
        return Cast(Message::Create(MT_GameLoadRequest));
    }

    // 0x82C1D880
    static Message_GameLoadRequest *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameLoadRequest)
            return NULL;
        return static_cast<Message_GameLoadRequest *>(msg);
    }

    // 0x82C33B98
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3530
    virtual unsigned char GetType() const
    {
        return MT_GameLoadRequest;
    }

    // 0x833B3538
    virtual const char *GetName() const
    {
        return "GameLoadRequest";
    }

    // 0x833B3548
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B34F0
    Message_GameLoadRequest()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Connection quality figures: average and worst ping and jitter.
class Message_GameQOSInfo : public Message
{
    typedef Net::Ptr<Message_GameQOSInfo> Ptr;
    typedef Net::AutoPtr<Message_GameQOSInfo> AutoPtr;
    typedef Net::CastPtr<Message_GameQOSInfo> CastPtr;
public:
    unsigned short mAvgPing;
    unsigned short mWorstPing;
    unsigned short mJitter;

    static Message_GameQOSInfo *Create()
    {
        return Cast(Message::Create(MT_GameQOSInfo));
    }

    // 0x82CBE480
    static Message_GameQOSInfo *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameQOSInfo)
            return NULL;
        return static_cast<Message_GameQOSInfo *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3980
    virtual unsigned char GetType() const
    {
        return MT_GameQOSInfo;
    }

    // 0x833B3988
    virtual const char *GetName() const
    {
        return "GameQOSInfo";
    }

    // 0x833B3998
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3938
    Message_GameQOSInfo()
        : mAvgPing(0), mWorstPing(0), mJitter(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// One chunk of a peer's skater recipe (its look), up to 1024 bytes.
class Message_GameRecipeData : public Message
{
    typedef Net::Ptr<Message_GameRecipeData> Ptr;
    typedef Net::AutoPtr<Message_GameRecipeData> AutoPtr;
    typedef Net::CastPtr<Message_GameRecipeData> CastPtr;
public:
    __int64 mPeerId;
    unsigned int mSize;
    unsigned int mChunk;
    char mData[1024];

    static Message_GameRecipeData *Create()
    {
        return Cast(Message::Create(MT_GameRecipeData));
    }

    // 0x82C1DB20
    static Message_GameRecipeData *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRecipeData)
            return NULL;
        return static_cast<Message_GameRecipeData *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3908
    virtual unsigned char GetType() const
    {
        return MT_GameRecipeData;
    }

    // 0x833B3910
    virtual const char *GetName() const
    {
        return "GameRecipeData";
    }

    // 0x833B3920
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B38B8
    Message_GameRecipeData()
        : mPeerId(INVALID_PEERID), mSize(0), mChunk(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Announces a peer's skater recipe: its size and CRC; the data chunks follow.
class Message_GameRecipeHead : public Message
{
    typedef Net::Ptr<Message_GameRecipeHead> Ptr;
    typedef Net::AutoPtr<Message_GameRecipeHead> AutoPtr;
    typedef Net::CastPtr<Message_GameRecipeHead> CastPtr;
public:
    __int64 mPeerId;
    unsigned int mSize;
    unsigned int mCRC;

    static Message_GameRecipeHead *Create()
    {
        return Cast(Message::Create(MT_GameRecipeHead));
    }

    // 0x82C1DAB0
    static Message_GameRecipeHead *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRecipeHead)
            return NULL;
        return static_cast<Message_GameRecipeHead *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3888
    virtual unsigned char GetType() const
    {
        return MT_GameRecipeHead;
    }

    // 0x833B3890
    virtual const char *GetName() const
    {
        return "GameRecipeHead";
    }

    // 0x833B38A0
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3838
    Message_GameRecipeHead()
        : mPeerId(INVALID_PEERID), mSize(0), mCRC(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Asks a peer for its skater recipe.
class Message_GameRecipeRequest : public Message
{
    typedef Net::Ptr<Message_GameRecipeRequest> Ptr;
    typedef Net::AutoPtr<Message_GameRecipeRequest> AutoPtr;
    typedef Net::CastPtr<Message_GameRecipeRequest> CastPtr;
public:
    __int64 mPeerId;

    // 0x82C33D40
    static Message_GameRecipeRequest *Create()
    {
        return Cast(Message::Create(MT_GameRecipeRequest));
    }

    // 0x82C1DA40
    static Message_GameRecipeRequest *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRecipeRequest)
            return NULL;
        return static_cast<Message_GameRecipeRequest *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3808
    virtual unsigned char GetType() const
    {
        return MT_GameRecipeRequest;
    }

    // 0x833B3810
    virtual const char *GetName() const
    {
        return "GameRecipeRequest";
    }

    // 0x833B3820
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B37C0
    Message_GameRecipeRequest()
        : mPeerId(INVALID_PEERID)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Removes a user from the game after its last frame.
class Message_GameRemovePlayer : public Message
{
    typedef Net::Ptr<Message_GameRemovePlayer> Ptr;
    typedef Net::AutoPtr<Message_GameRemovePlayer> AutoPtr;
    typedef Net::CastPtr<Message_GameRemovePlayer> CastPtr;
public:
    __int64 mUserId;
    unsigned int mLastFrame;

    static Message_GameRemovePlayer *Create()
    {
        return Cast(Message::Create(MT_GameRemovePlayer));
    }

    // 0x82CBE410
    static Message_GameRemovePlayer *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRemovePlayer)
            return NULL;
        return static_cast<Message_GameRemovePlayer *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3790
    virtual unsigned char GetType() const
    {
        return MT_GameRemovePlayer;
    }

    // 0x833B3798
    virtual const char *GetName() const
    {
        return "GameRemovePlayer";
    }

    // 0x833B37A8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3748
    Message_GameRemovePlayer()
        : mUserId(-1), mLastFrame(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A request to the game host (a RequestType with one value).
class Message_GameRequest : public Message
{
    typedef Net::Ptr<Message_GameRequest> Ptr;
    typedef Net::AutoPtr<Message_GameRequest> AutoPtr;
    typedef Net::CastPtr<Message_GameRequest> CastPtr;
    // What an XCORE_STATIC_ASSERT here left in the PDB (its expression is not recorded).
    typedef xcore::static_assert_test<1> xcore_static_assert_t;
public:
    unsigned char mRequest;
    unsigned char mValue;

    // 0x82BF2EF0
    static Message_GameRequest *Create()
    {
        return Cast(Message::Create(MT_GameRequest));
    }

    // 0x82BE9BA0
    static Message_GameRequest *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRequest)
            return NULL;
        return static_cast<Message_GameRequest *>(msg);
    }

    // 0x82C335E0
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3208
    virtual unsigned char GetType() const
    {
        return MT_GameRequest;
    }

    // 0x833B3210
    virtual const char *GetName() const
    {
        return "GameRequest";
    }

    // 0x833B3220
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B31C0
    Message_GameRequest()
        : mRequest(Request_Invalid), mValue(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Asks the host to change the game's challenge.
class Message_GameRequestChange : public Message
{
    typedef Net::Ptr<Message_GameRequestChange> Ptr;
    typedef Net::AutoPtr<Message_GameRequestChange> AutoPtr;
    typedef Net::CastPtr<Message_GameRequestChange> CastPtr;
public:
    ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;

    // 0x82C33CC8
    static Message_GameRequestChange *Create()
    {
        return Cast(Message::Create(MT_GameRequestChange));
    }

    // 0x82C1D960
    static Message_GameRequestChange *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRequestChange)
            return NULL;
        return static_cast<Message_GameRequestChange *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3690
    virtual unsigned char GetType() const
    {
        return MT_GameRequestChange;
    }

    // 0x833B3698
    virtual const char *GetName() const
    {
        return "GameRequestChange";
    }

    // 0x833B36A8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3640
    Message_GameRequestChange()
        : mChallengeType(Challenge_Invalid), mChallengeKey((unsigned __int64)-1)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Asks the host to reset the game.
class Message_GameRequestReset : public Message
{
    typedef Net::Ptr<Message_GameRequestReset> Ptr;
    typedef Net::AutoPtr<Message_GameRequestReset> AutoPtr;
    typedef Net::CastPtr<Message_GameRequestReset> CastPtr;
public:
    ResetType mResetType;

    static Message_GameRequestReset *Create()
    {
        return Cast(Message::Create(MT_GameRequestReset));
    }

    static Message_GameRequestReset *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameRequestReset)
            return NULL;
        return static_cast<Message_GameRequestReset *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3610
    virtual unsigned char GetType() const
    {
        return MT_GameRequestReset;
    }

    // 0x833B3618
    virtual const char *GetName() const
    {
        return "GameRequestReset";
    }

    // 0x833B3628
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B35D0
    Message_GameRequestReset()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// The host resets the game: the peer id of each player slot and what the reset returns to.
class Message_GameReset : public Message
{
    typedef Net::Ptr<Message_GameReset> Ptr;
    typedef Net::AutoPtr<Message_GameReset> AutoPtr;
    typedef Net::CastPtr<Message_GameReset> CastPtr;
public:
    __int64 mPlayerPeerIDs[6];
    ResetType mResetType;

    static Message_GameReset *Create()
    {
        return Cast(Message::Create(MT_GameReset));
    }

    // 0x82C1D500
    static Message_GameReset *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameReset)
            return NULL;
        return static_cast<Message_GameReset *>(msg);
    }

    // 0x82C33528
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B5D90
    virtual unsigned char GetType() const
    {
        return MT_GameReset;
    }

    // 0x833B5D98
    virtual const char *GetName() const
    {
        return "GameReset";
    }

    // 0x833B5DA8
    virtual bool Reliable() const
    {
        return true;
    }

    Message_GameReset();    // defined in NetMessages.cpp

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// The attribute values a reset game starts with.
class Message_GameResetAttributes : public Message
{
    typedef Net::Ptr<Message_GameResetAttributes> Ptr;
    typedef Net::AutoPtr<Message_GameResetAttributes> AutoPtr;
    typedef Net::CastPtr<Message_GameResetAttributes> CastPtr;
public:
    char mAttributes[12][64];

    // 0x82C33C50
    static Message_GameResetAttributes *Create()
    {
        return Cast(Message::Create(MT_GameResetAttributes));
    }

    // 0x82C1D8F0
    static Message_GameResetAttributes *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameResetAttributes)
            return NULL;
        return static_cast<Message_GameResetAttributes *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B35A0
    virtual unsigned char GetType() const
    {
        return MT_GameResetAttributes;
    }

    // 0x833B35A8
    virtual const char *GetName() const
    {
        return "GameResetAttributes";
    }

    // 0x833B35B8
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3560
    Message_GameResetAttributes()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A player's result: when the event happened, score, finish reason and ranking.
class Message_GameResults : public Message
{
    typedef Net::Ptr<Message_GameResults> Ptr;
    typedef Net::AutoPtr<Message_GameResults> AutoPtr;
    typedef Net::CastPtr<Message_GameResults> CastPtr;
public:
    float mEventTime;
    int mScore;
    int mFinishReason;
    int mRanking;

    // 0x82C33750
    static Message_GameResults *Create()
    {
        return Cast(Message::Create(MT_GameResults));
    }

    // 0x82C1D5E0
    static Message_GameResults *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameResults)
            return NULL;
        return static_cast<Message_GameResults *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3300
    virtual unsigned char GetType() const
    {
        return MT_GameResults;
    }

    // 0x833B3308
    virtual const char *GetName() const
    {
        return "GameResults";
    }

    // 0x833B3318
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B32A8
    Message_GameResults()
        : mEventTime(0.0f), mScore(0), mFinishReason(FINISH_REASON_NOT_FINISHED), mRanking(-1)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Per-frame game synchronization: frame number, state checksum and the frame's commands.
class Message_GameSync : public Message
{
    typedef Net::Ptr<Message_GameSync> Ptr;
    typedef Net::AutoPtr<Message_GameSync> AutoPtr;
    typedef Net::CastPtr<Message_GameSync> CastPtr;
public:
    unsigned int mFrame;
    unsigned int mCheckSum;
    eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> mGameCommands;

    // 0x82CCD8F0
    static Message_GameSync *Create()
    {
        return Cast(Message::Create(MT_GameSync));
    }

    // 0x82CBE3A0
    static Message_GameSync *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameSync)
            return NULL;
        return static_cast<Message_GameSync *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B7880
    virtual unsigned char GetType() const
    {
        return MT_GameSync;
    }

    // 0x833B7888
    virtual const char *GetName() const
    {
        return "GameSync";
    }

    // 0x833B7898
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B7810
    Message_GameSync()
        : mFrame(0), mCheckSum(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// The game's timers: open and lock times, maximum game time, hurry and results display times.
class Message_GameTimersData : public Message
{
    typedef Net::Ptr<Message_GameTimersData> Ptr;
    typedef Net::AutoPtr<Message_GameTimersData> AutoPtr;
    typedef Net::CastPtr<Message_GameTimersData> CastPtr;
public:
    unsigned int mGameOpenTime;
    unsigned int mGameLockTime;
    unsigned int mMaxGameTime;
    unsigned int mHurryTime;
    unsigned int mResultsDisplayTime;

    static Message_GameTimersData *Create()
    {
        return Cast(Message::Create(MT_GameTimersData));
    }

    // 0x82C1D7A0
    static Message_GameTimersData *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_GameTimersData)
            return NULL;
        return static_cast<Message_GameTimersData *>(msg);
    }

    // 0x82C339B0
    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3450
    virtual unsigned char GetType() const
    {
        return MT_GameTimersData;
    }

    // 0x833B3458
    virtual const char *GetName() const
    {
        return "GameTimersData";
    }

    // 0x833B3468
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3410
    Message_GameTimersData()
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Starts a batch of upload chunks (batch id and CRC).
class Message_UploadBatch : public Message
{
    typedef Net::Ptr<Message_UploadBatch> Ptr;
    typedef Net::AutoPtr<Message_UploadBatch> AutoPtr;
    typedef Net::CastPtr<Message_UploadBatch> CastPtr;
public:
    unsigned int mBatchId;
    unsigned int mBatchCRC;

    // 0x82C33E30
    static Message_UploadBatch *Create()
    {
        return Cast(Message::Create(MT_UploadBatch));
    }

    // 0x82C1DC70
    static Message_UploadBatch *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadBatch)
            return NULL;
        return static_cast<Message_UploadBatch *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3AF0
    virtual unsigned char GetType() const
    {
        return MT_UploadBatch;
    }

    // 0x833B3AF8
    virtual const char *GetName() const
    {
        return "UploadBatch";
    }

    // 0x833B3B08
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3AA8
    Message_UploadBatch()
        : mBatchId(0), mBatchCRC(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// One chunk of uploaded content (unreliable: Message_UploadResponse reports which chunks of a
/// batch arrived).
class Message_UploadChunk : public Message
{
    typedef Net::Ptr<Message_UploadChunk> Ptr;
    typedef Net::AutoPtr<Message_UploadChunk> AutoPtr;
    typedef Net::CastPtr<Message_UploadChunk> CastPtr;
public:
    bool mValid;
    unsigned int mChunkId;
    unsigned short mSize;
    char mData[1024];

    // 0x82C33EA8
    static Message_UploadChunk *Create()
    {
        return Cast(Message::Create(MT_UploadChunk));
    }

    // 0x82C1DCE0
    static Message_UploadChunk *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadChunk)
            return NULL;
        return static_cast<Message_UploadChunk *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3B70
    virtual unsigned char GetType() const
    {
        return MT_UploadChunk;
    }

    // 0x833B3B78
    virtual const char *GetName() const
    {
        return "UploadChunk";
    }

    // 0x833B3B88
    virtual bool Reliable() const
    {
        return false;
    }

    // 0x833B3B20
    Message_UploadChunk()
        : mValid(true), mChunkId(0xFFFFFFFF), mSize(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// The end of an upload: the result and the URL of the stored content.
class Message_UploadComplete : public Message
{
    typedef Net::Ptr<Message_UploadComplete> Ptr;
    typedef Net::AutoPtr<Message_UploadComplete> AutoPtr;
    typedef Net::CastPtr<Message_UploadComplete> CastPtr;
public:
    enum UploadResult
    {
        UR_Invalid = -1,
        UR_Success = 0,
        UR_FailedToCopyFile = 1,
    };

    Message_UploadComplete::UploadResult mResult;
    eastl::basic_string<char,eastl::allocator> mUrl;

    static Message_UploadComplete *Create()
    {
        return Cast(Message::Create(MT_UploadComplete));
    }

    // 0x82C1DDC0
    static Message_UploadComplete *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadComplete)
            return NULL;
        return static_cast<Message_UploadComplete *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B6F20
    virtual unsigned char GetType() const
    {
        return MT_UploadComplete;
    }

    // 0x833B6F28
    virtual const char *GetName() const
    {
        return "UploadComplete";
    }

    // 0x833B6F38
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B6E98
    Message_UploadComplete()
        : mResult(UR_Invalid)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Describes content to upload: type, size, slot, CRC and file extension.
class Message_UploadMetaData : public Message
{
    typedef Net::Ptr<Message_UploadMetaData> Ptr;
    typedef Net::AutoPtr<Message_UploadMetaData> AutoPtr;
    typedef Net::CastPtr<Message_UploadMetaData> CastPtr;
public:
    ContentType mType;
    unsigned int mSize;
    int mSlot;
    unsigned int mCRC;
    char mExtension[4];

    // 0x82C33DB8
    static Message_UploadMetaData *Create()
    {
        return Cast(Message::Create(MT_UploadMetaData));
    }

    // 0x82C1DB90
    static Message_UploadMetaData *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadMetaData)
            return NULL;
        return static_cast<Message_UploadMetaData *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3A00
    virtual unsigned char GetType() const
    {
        return MT_UploadMetaData;
    }

    // 0x833B3A08
    virtual const char *GetName() const
    {
        return "UploadMetaData";
    }

    // 0x833B3A18
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B39B0
    Message_UploadMetaData()
        : mType(CT_Unknown), mSize(0), mSlot(0)
    {
        mExtension[0] = '\0';
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// Acknowledges a batch of upload chunks: the batch id, a mask of the chunks received and a CRC.
class Message_UploadResponse : public Message
{
    typedef Net::Ptr<Message_UploadResponse> Ptr;
    typedef Net::AutoPtr<Message_UploadResponse> AutoPtr;
    typedef Net::CastPtr<Message_UploadResponse> CastPtr;
public:
    unsigned int mBatchId;
    unsigned int mMask;
    unsigned int mCRC;

    static Message_UploadResponse *Create()
    {
        return Cast(Message::Create(MT_UploadResponse));
    }

    // 0x82C1DD50
    static Message_UploadResponse *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadResponse)
            return NULL;
        return static_cast<Message_UploadResponse *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3BE8
    virtual unsigned char GetType() const
    {
        return MT_UploadResponse;
    }

    // 0x833B3BF0
    virtual const char *GetName() const
    {
        return "UploadResponse";
    }

    // 0x833B3C00
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3BA0
    Message_UploadResponse()
        : mBatchId(0), mMask(0)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// The answer to Message_UploadMetaData: whether the upload may start.
class Message_UploadStart : public Message
{
    typedef Net::Ptr<Message_UploadStart> Ptr;
    typedef Net::AutoPtr<Message_UploadStart> AutoPtr;
    typedef Net::CastPtr<Message_UploadStart> CastPtr;
public:
    enum StartResult
    {
        SR_Invalid = -1,
        SR_Ok = 0,
        SR_BlobServiceError = 1,
        SR_SlotAlreadyInUse = 2,
        SR_TooBig = 3,
    };

    Message_UploadStart::StartResult mResult;

    static Message_UploadStart *Create()
    {
        return Cast(Message::Create(MT_UploadStart));
    }

    // 0x82C1DC00
    static Message_UploadStart *Cast(Message *msg)
    {
        if (msg == NULL || msg->GetType() != MT_UploadStart)
            return NULL;
        return static_cast<Message_UploadStart *>(msg);
    }

    static Ptr PtrCast(const Net::Ptr<Message> &msg)
    {
        return Ptr(Cast(msg.get()));
    }

    // 0x833B3A78
    virtual unsigned char GetType() const
    {
        return MT_UploadStart;
    }

    // 0x833B3A80
    virtual const char *GetName() const
    {
        return "UploadStart";
    }

    // 0x833B3A90
    virtual bool Reliable() const
    {
        return true;
    }

    // 0x833B3A30
    Message_UploadStart()
        : mResult(SR_Invalid)
    {
    }

    virtual void Pack(Sk8::ByteStream &bs) const;

    virtual void Unpack(Sk8::ByteStream &bs);
};

/// A ConfigTag with its name.
struct TagInfo
{
    const char *name;
    ConfigTag tag;
};

} // namespace Net
} // namespace Sk8

void ReadMessage(Sk8::ByteStream &bs, Sk8::Net::Ptr<Sk8::Net::Message> &ptr);

void WriteMessage(Sk8::ByteStream &bs, const Sk8::Net::Ptr<Sk8::Net::Message> &ptr);

Sk8::ByteStream &operator>>(Sk8::ByteStream &bs, Sk8::Net::Ptr<Sk8::Net::Message> &ptr);
Sk8::ByteStream &operator<<(Sk8::ByteStream &bs, const Sk8::Net::Ptr<Sk8::Net::Message> &ptr);

namespace Sk8 {
namespace Net {

extern Message *(*kFactory[32])();

} // namespace Net
} // namespace Sk8

#endif // NETMESSAGES_H
