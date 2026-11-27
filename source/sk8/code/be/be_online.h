// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Online back-end module (connection, game types, invites, media up/downloads) and the Sk8::BE
/// front-end/back-end enums and tables.

#ifndef BE_BE_ONLINE_H
#define BE_BE_ONLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "netforwards.h"
#include "netmessages.h"
#include "NetPtr.h"
#include "challenge/challengestatus.h"
#include "command/commanddata.h"   // PARTSLOT (defined there)
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/sort.h"
#include "EASTL/vector.h"
#include "net/netinterfaces.h"
#include "xcore/impl/thread.h"

namespace Sk8 {
namespace FE {

// fe/fe_thumbnail.h defines it after its includes, which include this header: declared ahead (MSVC
// forward-declared enum) so that this header compiles in either order.
enum eSk8FEPopup : int;

} // namespace FE

namespace BE {

class CACPart;
struct _CACPartID;

/// Create-a-character part comparator against a part ID (bool result).
struct CACPartCompare
{
    bool operator()(const CACPart &, const _CACPartID &);
};

/// Create-a-character part comparator against a part ID (unsigned result).
struct CACStringCompare
{
    unsigned int operator()(const CACPart &, const _CACPartID &);
};

/// Create-a-character morph zones (body muscle and fatness, face regions).
enum MORPH_ZONES
{
    MZONE_NONE = 0,
    MZONE_BODYMUSCLE = 1,
    MZONE_BODYFATNESS = 2,
    MZONE_HEADSHAPE = 3,
    MZONE_BROWE = 4,
    MZONE_CHEEK = 5,
    MZONE_CHIN = 6,
    MZONE_EYES = 7,
    MZONE_LIPS = 8,
    MZONE_NOSE = 9,
    MZONE_TEMPLE = 10,
    TOTAL_MORPH_ZONES = 11,
};

/// Base of the online photo and video downloads: holds the downloaded data buffer.
class MediaDownloadableBase : public Sk8::Net::IDownloadable
{
    void *mBuffer;
    unsigned int mSize;

public:
    // 0x838E6EB0
    MediaDownloadableBase()
    : mBuffer(NULL),
          mSize(0)
    {
    }

    virtual ~MediaDownloadableBase();

    virtual void *CreateBuffer(unsigned int size);

    virtual void DownloadProgress(int percentComplete);

    virtual void DownloadComplete(int, void *, unsigned int) = 0;

    void ReleaseBuffer();

    // 0x838F17A8
    void *GetBuffer()
    {
        return mBuffer;
    }

    // 0x838F17B8
    unsigned int GetBufferSize()
    {
        return mSize;
    }
};

/// Photo downloaded to be saved to the storage device (file name and header kept).
class PhotoSaveDownloadable : public MediaDownloadableBase
{
    char mFileName[32];
    char mFileHeader[32];

public:
    // 0x838E6E70
    PhotoSaveDownloadable()
    {
    }

    virtual void DownloadComplete(int httpResult, void *data, unsigned int size);
};

/// Photo downloaded to be viewed.
class PhotoViewDownloadable : public MediaDownloadableBase
{
public:
    // 0x838E6FC0
    PhotoViewDownloadable()
    {
    }

    virtual void DownloadComplete(int httpResult, void *data, unsigned int size);
};

/// Single photo downloaded to be viewed.
class SinglePhotoViewDownloadable : public PhotoViewDownloadable
{
public:
    // 0x838E7070
    SinglePhotoViewDownloadable()
    {
    }

    virtual void DownloadComplete(int httpResult, void *data, unsigned int size);
};

/// Video downloaded to be saved to the storage device (file name and header kept).
class VideoSaveDownloadable : public MediaDownloadableBase
{
    char mFileName[32];
    char mFileHeader[32];

public:
    // 0x838E7120
    VideoSaveDownloadable()
    {
    }

    virtual void DownloadComplete(int httpResult, void *data, unsigned int size);
};

/// Short and long name of a mega ramp player.
struct MegaRampPlayer
{
    char mName[32];
    char mLongName[32];
};

/// Career mission path: none, hero or anti-hero.
enum MissionPathType
{
    eMissionType_NoPath = 0,
    eMissionType_Hero = 1,
    eMissionType_AntiHero = 2,
};

/// Unit of a challenge objective's measurement.
enum ObjectiveMetricUnit
{
    eObjectiveMetricUnit_None = 0,
    eObjectiveMetricUnit_Meters = 1,
    eObjectiveMetricUnit_Degrees = 2,
    eObjectiveMetricUnit_Seconds = 3,
};

/// Kind of challenge objective.
enum ObjectiveType
{
    eObjective_Unknown = 0,
    eObjective_Points = 1,
    eObjective_TrickType = 2,
    eObjective_Tutorial = 3,
    eObjective_JumpDistance = 4,
    eObjective_MeasurementSpecificTrickType = 5,
    eObjective_MeasurementSpecificTrick = 6,
    eObjective_MeasurementCumulativeTrickType = 7,
    eObjective_MeasurementCumulativeTrick = 8,
    eObjective_GeneralTrickObjective = 9,
    eObjective_SecurityChase = 10,
    eObjective_EnterObstacle = 11,
    eObjective_EnterGap = 12,
    eObjective_JumpGap = 13,
    eObjective_GrindRail = 14,
    eObjective_HitEachSpot = 15,
    eObjective_LineTimerPoints = 16,
    eObjective_LineTimerXofYPoints = 17,
    eObjective_SpecificNumberOfAnyTricks = 18,
    eObjective_FilmTime = 19,
    eObjective_FollowDistance = 20,
    eObjective_FollowDestination = 21,
    eObjective_GeneralTrickObjectiveSingle = 22,
    eObjective_BreakBones = 23,
    eObjective_GetIntoALine = 24,
    eObjective_InANoSkateZone = 25,
    eObjective_InAChase = 26,
    eObjective_PhotoCustom = 27,
    eObjective_LinePoints = 28,
};

/// State of the current media upload and its parameter (e.g. the progress).
struct UploadStatus
{
    Sk8::Net::UploadState state;
    int param;

    // 0x838E4B38
    UploadStatus()
    : state(Sk8::Net::US_ERROR),
          param(0)
    {
    }
};

/// What a downloaded photo is for: viewing or saving.
enum eOnlinePhotoMode
{
    eOPM_NONE = 0,
    eOPM_VIEW = 1,
    eOPM_SAVE = 2,
};

/// What a downloaded video is for: viewing or saving.
enum eOnlineVideoMode
{
    eOVM_NONE = 0,
    eOVM_VIEW = 1,
    eOVM_SAVE = 2,
};

/// Online challenge type (-1: none).
enum eOnlineChallengeType
{
    eONLINE_NO_CHALLENGE_TYPE = -1,
    eONLINE_TRICK = 0,
    eONLINE_RACE = 1,
    eONLINE_ALL = 2,
    MAX_ONLINE_CHALLENGE_TYPES = 3,
};

/// Connection state of the online service.
enum eOnlineConnectionState
{
    eONLINE_DISCONNECTED = 0,
    eONLINE_CONNECTING = 1,
    eONLINE_CONNECTED = 2,
    MAX_ONLINE_CONNECTION_STATES = 3,
};

/// Online errors the back end shows a dialog for.
enum eOnlineErrorCode
{
    eONLINE_ERROR_NO_NETWORK_CABLE = 0,
    eONLINE_ERROR_CONN_CAN_NOT_CONNECT = 1,
    eONLINE_ERROR_CONN_SERVICE_NOT_AVAILABLE = 2,
    eONLINE_ERROR_CONN_NOT_VALID_PROFILE = 3,
    eONLINE_ERROR_CONN_Unknown = 4,
    eONLINE_ERROR_ACCT_AUTH_FAIL = 5,
    eONLINE_ERROR_ACCT_DISABLED = 6,
    eONLINE_ERROR_ACCT_BANNED = 7,
    eONLINE_ERROR_ACCT_DEACTIVATED = 8,
    eONLINE_ERROR_UNABLE_TO_SIGNIN = 9,
    eONLINE_ERROR_SIGNIN_CANCELLED = 10,
    eONLINE_ERROR_INVALID_BIRTHDATE = 11,
    eONLINE_ERROR_GENERIC_CREATE_ACCOUNT = 12,
    eONLINE_ERROR_PS3AGE_RESTRICTION = 13,
    eONLINE_ERROR_KICKED_BY_GAME_HOST = 14,
    eONLINE_ERROR_KICKED_FOR_INACTIVITY = 15,
    eONLINE_ERROR_KICKED_FOR_DIRTY_DISC = 16,
    eONLINE_ERROR_KICKED_UNKNOWN = 17,
    eONLINE_ERROR_GAME_LEFT = 18,
    eONLINE_ERROR_LOAD_PROFILE_FROM_GUIDE = 19,
    eONLINE_ERROR_LOAD_VIDEO_FROM_GUIDE = 20,
    eONLINE_ERROR_LOAD_SKATE_TV_FROM_GUIDE = 21,
    eONLINE_ERROR_DISCONNECT_FROM_EA_SERVER = 22,
    eONLINE_ERROR_DISCONNECT_FROM_SERVICE_PROVIDER = 23,
    eONLINE_ERROR_DISCONNECT_BY_USER = 24,
    eONLINE_ERROR_DISCONNECT_BANNED = 25,
    eONLINE_ERROR_DISCONNECT_FORCED_LOGOFF = 26,
    eONLINE_ERROR_NO_WATCHABLE_GAME = 27,
    eONLINE_ERROR_QUICKMATCH_NO_RB_OR_GAME = 28,
    eONLINE_ERROR_NO_FILESERVER_FOR_UPLOAD = 29,
    eONLINE_ERROR_NO_GAME_SERVER = 30,
    eONLINE_ERROR_UNABLE_TO_CONNECT_TO_RB = 31,
    eONLINE_ERROR_SESSION_IS_FULL = 32,
    eONLINE_ERROR_CANNOT_JOIN_SPECTATOR = 33,
    eONLINE_ERROR_EVENT_HAS_STARTED = 34,
    eONLINE_ERROR_GENERIC = 35,
    MAX_ONLINE_ERRORS = 36,
};

/// Online game type (-1: none).
enum eOnlineGameType
{
    eONLINE_NO_GAME_TYPE = -1,
    eONLINE_RANKED = 0,
    eONLINE_UNRANKED = 1,
    eONLINE_FREESKATE = 2,
    MAX_ONLINE_GAME_TYPES = 3,
};

/// Profile shown online: the player's own or an external one.
enum eOnlineProfileType
{
    eONLINE_PROFILE_PERSONAL = 0,
    eONLINE_PROFILE_EXTERNAL = 1,
    MAX_ONLINE_PROFILE_TYPES = 2,
};

/// Voice chat status of a player.
enum eOnlineVOIPStatus
{
    eONLINE_VOIP_DISABLED = 0,
    eONLINE_VOIP_ENABLED = 1,
    eONLINE_VOIP_SPEAKING = 2,
    eONLINE_VOIP_MUTED = 3,
};

/// Reasons to leave a SkateTV game.
enum eSkateTVError
{
    eSTVE_FRIEND_LEFT_GAME = 0,
    eSTVE_NO_PARTICIPANT = 1,
};

/// Terms of service acceptance state (account creation flow).
enum eTOS_states
{
    eTOS_ACCOUNT_CREATION = 0,
    eTOS_VIEW = 1,
    eTOS_ANNOUNCEMENTS = 2,
    MAX_TOS_STATES = 3,
};

/// Back-end module of online play (BE_MODULE_ONLINE): connection and game type state, challenge
/// keys, game invites, the online popups and the media up/downloads.
class OnlineBackEnd : public IBackEndModule
{
public:
    Sk8::Net::GameInvite mGameInvite;
private:
    static eOnlineConnectionState mOnlineState;
    static eOnlineGameType mOnlineGameType;
    static eOnlineChallengeType mOnlineChallengeType;
    static Sk8::Challenge::eChallengeTypes mEventType;
    static eTOS_states mTOSstate;
    static eOnlineProfileType mProfileType;
    static bool mLoadingScreenLoaded;
    static bool mCloseLoadingScreen;
    static bool mIsLobbySkate;
    eastl::vector<unsigned __int64,eastl::allocator> mChallengeKeys;
    xcore::StopWatch mPostEventTimer;
    unsigned __int64 mPostEventTime;
    unsigned int mLockedRoomInterval;
    unsigned int mHurryInterval;
    unsigned int mPostEventDisplayInterval;
    unsigned __int64 mGameStartTime;
    unsigned __int64 mGameLockTime;
    unsigned __int64 mLocationChangeTime;
    int mDownloadPercent;
    int mPopupID;
    int mSkateTVPopupID;
    int mOnlineGameErrorPopupID;
    eOnlinePhotoMode mPhotoMode;
    eOnlineVideoMode mVideoMode;
    Sk8::Net::Ptr<PhotoSaveDownloadable> mDownloadToSavePhoto;
    Sk8::Net::Ptr<PhotoViewDownloadable> mDownloadToViewPhoto;
    Sk8::Net::Ptr<SinglePhotoViewDownloadable> mDownloadToViewSinglePhoto;
    Sk8::Net::Ptr<VideoSaveDownloadable> mDownloadToSaveVideo;
    UploadStatus mUploadStatus;

public:
    // 0x838E4A70
    OnlineBackEnd()
    : IBackEndModule(BE_MODULE_ONLINE),
          mPostEventTimer(rw::core::timer::Stopwatch::UnitsSeconds)
    {
        // mGameInvite, mChallengeKeys, the download pointers (NULL) and mUploadStatus are
        // default-constructed; the times and intervals are set later.
    }

    // 0x838E4BB0
    virtual ~OnlineBackEnd()
    {
    }

    virtual void Init();

    // 0x838E4B60
    virtual void Purge()
    {
    }

    eOnlineConnectionState GetOnlineConnectionState();

    void SetOnlineConnectionState(eOnlineConnectionState onlineState);

    // 0x82A93F40
    eOnlineGameType GetOnlineGameType()
    {
        return OnlineBackEnd::mOnlineGameType;
    }

    // 0x82C1A978
    void SetOnlineGameType(eOnlineGameType gameType)
    {
        OnlineBackEnd::mOnlineGameType = gameType;
    }

    // 0x83835710
    eOnlineChallengeType GetOnlineChallengeType()
    {
        return OnlineBackEnd::mOnlineChallengeType;
    }

    // 0x82C1A988
    void SetOnlineChallengeType(eOnlineChallengeType chalType)
    {
        OnlineBackEnd::mOnlineChallengeType = chalType;
    }

    // 0x82C1A998
    Sk8::Challenge::eChallengeTypes GetEventType()
    {
        return OnlineBackEnd::mEventType;
    }

    void SetEventType(Sk8::Challenge::eChallengeTypes eventType);

    // 0x82C32488
    int GetNumChallengeKeys()
    {
        return (int)mChallengeKeys.size();
    }

    // 0x82C324A8
    unsigned __int64 GetChallengeKey(int index)
    {
        return mChallengeKeys[index];
    }

    // 0x83834EB8
    eTOS_states GetTOSState()
    {
        return OnlineBackEnd::mTOSstate;
    }

    // 0x82C1A9A8
    void SetTOSState(eTOS_states tosState)
    {
        OnlineBackEnd::mTOSstate = tosState;
    }

    eOnlineVOIPStatus GetVOIPStatus(__int64);

    void StartPostEventTimer(unsigned int time);

    unsigned __int64 GetPostEventDisplayTime();

    void ShowErrorDialog(eOnlineErrorCode err);

    // 0x82C1A9B8
    static eOnlineProfileType GetProfileType()
    {
        return OnlineBackEnd::mProfileType;
    }

    // 0x82C1A9C8
    static void SetProfileType(eOnlineProfileType profileType)
    {
        OnlineBackEnd::mProfileType = profileType;
    }

    static bool GetLoadingScreenLoaded();

    // 0x82C1A9D8
    static void SetLoadingScreenLoaded(bool flag)
    {
        OnlineBackEnd::mLoadingScreenLoaded = flag;
    }

    static bool GetCloseLoadingScreen();

    // 0x82C1A9E8
    static void SetCloseLoadingScreen(bool flag)
    {
        OnlineBackEnd::mCloseLoadingScreen = flag;
    }

    // 0x82C1A9F8
    static bool GetIsLobbySkate()
    {
        return OnlineBackEnd::mIsLobbySkate;
    }

    // 0x82C1AA08
    static void SetIsLobbySkate(bool flag)
    {
        OnlineBackEnd::mIsLobbySkate = flag;
    }

    void UpdateData();

    // 0x82CBCA60
    void SetUploadStatus(Sk8::Net::UploadState state, int param)
    {
        mUploadStatus.state = state;
        mUploadStatus.param = param;
    }

    // 0x838EEB28
    UploadStatus GetUploadStatus()
    {
        return mUploadStatus;
    }

    // 0x838E7280
    int GetDownloadPercentComplete()
    {
        return mDownloadPercent;
    }

    // 0x838E73A8
    void SetDownloadPercentComplete(int percent)
    {
        mDownloadPercent = percent;
    }

    static void UpdateUploadPopupStatus(int screenId, int buttonIndex, void *pObject);

    void SetUploadPopupText(unsigned int loc_id);

    void ShowUploadingCancelledPopup();

    void ShowUploadingErrorPopup();

    static void CancelUploadPopup(int screenId, int buttonIndex, void *pObject);

    static void SetDownloadPopupPercentDialogue(int screenid, int buttonIndex, void *pObject);

    void OpenUploadPopup();

    void OpenDownloadPopup();

    void OpenTOSDeclinedPopup();

    static void TOSDeclinedCallback(int popupid, int buttonIndex, void *pObject);

    void ClosePopup();

    // 0x838F17C8
    Sk8::Net::Ptr<PhotoSaveDownloadable> GetDownloadToSavePhoto()
    {
        return mDownloadToSavePhoto;
    }

    // 0x838372F0
    Sk8::Net::Ptr<PhotoViewDownloadable> GetDownloadToViewPhoto()
    {
        return mDownloadToViewPhoto;
    }

    Sk8::Net::Ptr<Sk8::Net::IDownloadable> GetDownloadedPhoto();

    Sk8::Net::Ptr<Sk8::Net::IDownloadable> GetSingleDownloadedPhoto();

    // 0x82C32528
    Sk8::Net::Ptr<VideoSaveDownloadable> GetDownloadedVideo()
    {
        // The copy takes a reference (an atomic increment of the object's count).
        return mDownloadToSaveVideo;
    }

    // 0x82C1AA18
    void SetDownloadedPhotoMode(eOnlinePhotoMode mode)
    {
        mPhotoMode = mode;
    }

    // 0x82C1AA28
    eOnlinePhotoMode GetDownloadedPhotoMode()
    {
        return mPhotoMode;
    }

    // 0x838EFDE8
    void SetDownloadedVideoMode(eOnlineVideoMode mode)
    {
        mVideoMode = mode;
    }

    // 0x82C1AA38
    eOnlineVideoMode GetDownloadedVideoMode()
    {
        return mVideoMode;
    }

    // 0x82C1AA48
    void SetLockedRoomInterval(unsigned int interval)
    {
        mLockedRoomInterval = interval;
    }

    // 0x82C1AA58
    void SetHurryInterval(unsigned int interval)
    {
        mHurryInterval = interval;
    }

    // 0x82C1AA68
    void SetPostEventDisplayInterval(unsigned int interval)
    {
        mPostEventDisplayInterval = interval;
    }

    // 0x82C1AA78
    void SetGameStartTime(unsigned __int64 time)
    {
        mGameStartTime = time;
    }

    // 0x82C1AA88
    void SetGameLockTime(unsigned __int64 time)
    {
        mGameLockTime = time;
    }

    // 0x82C1AA98
    void SetLocationChangeTime(unsigned __int64 time)
    {
        mLocationChangeTime = time;
    }

    unsigned int GetLockedRoomInterval();

    unsigned int GetHurryInterval();

    unsigned int GetPostEventDisplayInterval();

    unsigned __int64 GetGameStartTime();

    unsigned __int64 GetGameLockTime();

    int GetGameLockTimeRemaining();

    int GetLocationChangeTimeRemaining() const;

    void ClearPopupId();

    void OpenSkateTVLeaveGameConfirmPopup(eSkateTVError error);

    static void SkateTVLeaveGameConfirmCallback(int popupId, int buttonindex, void *pObject);

    static void SkateTVLeaveGameCallback(int popupId, int buttonindex, void *pObject);

    void OpenSigninConfirmPopup();

    static void SigninConfirmCallback(int popupId, int buttonindex, void *pObject);

    void OpenGameInviteConfirmPopup(Sk8::Net::GameInvite invite);

    void OpenGameInviteNonActiveControllerPopup(Sk8::Net::GameInvite invite);

    void GameInviteConfirmed();

    void GameInviteNonActiveControllerConfirmed();

    // 0x82C32570
    void ClearCachedGameInvite()
    {
        mGameInvite.Reset();
    }

    static void GameInviteConfirmFromGameCallback(int popupId, int buttonindex, void *pObject);

    static void GameInviteConfirmFromMainMenuCallback(int popupId, int buttonindex, void *pObject);

    static void GameInviteNonActiveControllerCallback(int popupId, int buttonindex, void *pObject);

    bool CanShowCustomGamerCard();

private:
    void GenerateChallengeKeys();

    static void OnlineGameDisconnectCallback(int popupId, int buttonindex, void *pObject);

    static void MainMenuAutoSignInFailedCallback(int popupId, int buttonIndex, void *pObject);

    static void OnlineGameSignoutCallback(int popupId, int buttonindex, void *pObject);

    void OpenOnlineGameError(Sk8::FE::eSk8FEPopup popupTemplate);

    // 0x838F4960: Sk8::BE::OnlineBackEnd::SortChallenges<Sk8::BE::SortChallengeByLocationID>
    template <class Compare>
    void SortChallenges(const Compare &fn)
    {
        eastl::sort(mChallengeKeys.begin(), mChallengeKeys.end(), fn);
    }
};

/// Local players.
enum PLAYERS
{
    PLAYER1 = 0,
    MAX_PLAYERS = 1,
};

/// Kind of player: human or one of the AI types.
enum PlayerType
{
    PT_None = 0,
    PT_Human = 1,
    PT_AI_Ambient = 2,
    PT_AI_Challenge = 3,
    PT_AI_Test = 4,
};

/// Orders challenge keys by the location ID they contain.
struct SortChallengeByLocationID
{
    bool operator()(const unsigned __int64 &k1, const unsigned __int64 &k2) const;
};

/// Create-a-character beard styles.
enum eCACBeard
{
    eCACBeard_Stubble = 0,
    eCACBeard_SoulPatch = 1,
    eCACBeard_Magnum = 2,
    eCACBeard_Handlebar = 3,
    eCACBeard_Goatee = 4,
    eCACBeard_Full = 5,
    eCACBeard_BillyGoat = 6,
    eCACBeard_None = 7,
    eCACBeard_Count = 8,
};

/// Create-a-character gestures.
enum eCACCharacterGestures
{
    eCACCharacterGestures_Rock = 0,
    eCACCharacterGestures_Punk = 1,
    eCACCharacterGestures_Cool = 2,
    eCACCharacterGestures_MAX = 3,
};

/// Create-a-character stance (goofy or regular).
enum eCACCharacterStance
{
    eCACCharacterStance_Goofy = 0,
    eCACCharacterStance_Regular = 1,
    eCACCharacterStance_MAX = 2,
};

/// Create-a-character skating styles.
enum eCACCharacterStyle
{
    eCACCharacterStyle_Normal = 0,
    eCACCharacterStyle_Loose = 1,
    eCACCharacterStyle_Aggressive = 2,
    eCACCharacterStyle_MAX = 3,
};

/// Create-a-character hair styles.
enum eCACHeadHair
{
    eCACHeadHair_Bald = 0,
    eCACHeadHair_ShortSpikey = 1,
    eCACHeadHair_ShortCurly = 2,
    eCACHeadHair_FauxHawk = 3,
    eCACHeadHair_ShaggyMessy = 4,
    eCACHeadHair_CleanShort = 5,
    eCACHeadHair_LongCurly = 6,
    eCACHeadHair_ShortStraight = 7,
    eCACHeadHair_BuzzCut = 8,
    eCACHeadHair_CornRows = 9,
    eCACHeadHair_Afro = 10,
    eCACHeadHair_Count = 11,
};

/// Create-a-character pant styles.
enum eCACPantStyle
{
    eCACPantStyle_None = 0,
    eCACPantStyle_LowCut = 1,
    eCACPantStyle_RegularCut = 2,
    eCACPantStyle_ShortsLowCut = 3,
    eCACPantStyle_ShortsRegularCut = 4,
    eCACPantStyle_Count = 5,
};

/// Create-a-character part attributes.
enum eCACPartAttribute
{
    eCACPartAttribute_LockGroup = 0,
    eCACPartAttribute_SourceModel = 1,
    eCACPartAttribute_VariantModel = 2,
    eCACPartAttribute_AssetCost = 3,
    eCACPartAttribute_InnerModel = 4,
    eCACPartAttribute_IsInnerModel = 5,
    eCACPartAttribute_StyleGroup = 6,
    eCACPartAttribute_Manufacturer = 7,
    eCACPartAttribute_IsFemale = 8,
    eCACPartAttribute_SkinModel1 = 9,
    eCACPartAttribute_ColourIndex = 10,
    eCACPartAttribute_DefaultGroup = 11,
    eCACPartAttribute_Sponsored = 12,
    eCACPartAttribute_HatType = 13,
    eCACPartAttribute_SkinTone = 14,
    eCACPartAttribute_UseInGame = 15,
    eCACPartAttribute_BeardStyle = 16,
    eCACPartAttribute_BeardColour = 17,
    eCACPartAttribute_HairColour = 18,
    eCACPartAttribute_HairStyle = 19,
    eCACPartAttribute_SponsorID = 20,
    eCACPartAttribute_PantStyle = 21,
    eCACPartAttribute_SkateShop = 22,
    eCACPartAttribute_WristSupport = 23,
    eCACPartAttribute_Count = 24,
};

/// Create-a-character part gender.
enum eCACPartGender
{
    eCACPartGender_Male = 0,
    eCACPartGender_Female = 1,
    eCACPartGender_Unisex = 2,
};

/// Create-a-character skate shops (values are letters: 'S'treet, 'P'unk, 'A'didas, 'I'nitial).
enum eCACSkateShopTypes
{
    eCACSkateShopTypes_Street = 83,
    eCACSkateShopTypes_Punk = 80,
    eCACSkateShopTypes_Adidas = 65,
    eCACSkateShopTypes_InitialCAC = 73,
    eCACSkateShopTypes_All = 1000,
    eCACSkateShopTypes_Backpack = 2000,
};

/// Create-a-character preview render state (shown or hidden).
enum eCaCRenderStatus
{
    RENDER_SHOW = 0,
    RENDER_HIDE = 1,
};

/// Who is covering a career moment (skater, Thrasher, more than one).
enum eCoverageStatus
{
    eCoverageStatus_NoCoverage = 0,
    eCoverageStatus_OnlySkater = 1,
    eCoverageStatus_OnlyThrasher = 2,
    eCoverageStatus_MoreThanOne = 3,
    eCoverageStatus_Count = 4,
    eCoverageStatus_None = 5,
};

/// Magazines covering career moments (SBM, Thrasher).
enum eCoverageTypes
{
    eCoverageTypes_SBM = 0,
    eCoverageTypes_Thrasher = 1,
    eCoverageTypes_MAX = 2,
};

/// Front-end Apt screen state.
enum eFEAptScreenState
{
    eFEAptScreenState_None = 0,
    eFEAptScreenState_Ready = 1,
    eFEAptScreenState_Count = 2,
};

/// Front-end button icon set (Xbox 360 or PS3).
enum eFEIconType
{
    eFEIconType_XBOX2 = 0,
    eFEIconType_PS3 = 1,
    eFEIconType_Count = 2,
};

/// Front-end skate shop types.
enum eFESkateShopTypes
{
    eFESkateShopTypes_None = 0,
    eFESkateShopTypes_Street = 1,
    eFESkateShopTypes_Punk = 2,
    eFESkateShopTypes_Adidas = 3,
    eFESkateShopTypes_Count = 4,
};

/// Leaderboard columns.
enum eLeaderboardColumn
{
    eLeaderboardColumn_Position = 0,
    eLeaderboardColumn_Name = 1,
    eLeaderboardColumn_Score = 2,
    eLeaderboardColumn_Status = 3,
    eLeaderboardColumn_Gates = 4,
    eLeaderboardColumn_Time = 5,
    eLeaderboardColumn_Letters = 6,
    eLeaderboardColumn_Points = 7,
    eLeaderboardColumn_Penalty = 8,
    eLeaderboardColumn_Wins = 9,
    eLeaderboardColumn_ProgressionPoints = 10,
    eLeaderboardColumn_Unknown = 11,
};

/// Leaderboard types.
enum eLeaderboardType
{
    eLeaderboardType_Round = 0,
    eLeaderboardType_Overall = 1,
    eLeaderboardType_Final = 2,
    eLeaderboardType_Online = 3,
    eLeaderboardType_PartyPlayFinal = 4,
};

/// Chapters of the log book.
enum eLogBookChapters
{
    eLogBookChapters_None = 0,
    eLogBookChapters_Coverage_SBM = 1,
    eLogBookChapters_Coverage_Thrasher = 2,
    eLogBookChapters_Records = 3,
    eLogBookChapters_ChallengeLog = 4,
    eLogBookChapters_Flashback = 5,
    eLogBookChapters_MAX = 6,
};

/// Map districts.
enum eMapDistrict
{
    eMapDistrict_Suburbs = 0,
    eMapDistrict_UrbanResidential = 1,
    eMapDistrict_Financial = 2,
    eMapDistrict_OldTown = 3,
    eMapDistrict_Industry = 4,
    eMapDistrict_Outskirts = 5,
    eMapDistrict_MAX = 6,
};

/// Map screen icon types.
enum eMapIconType
{
    eMapIconType_None = 0,
    eMapIconType_TrainStation = 1,
    eMapIconType_SkateShopSmag = 2,
    eMapIconType_SkateShopThrasher = 3,
    eMapIconType_SkateShopAdidas = 4,
    eMapIconType_Photographer = 5,
    eMapIconType_SecurityGuard = 6,
    eMapIconType_SecurityCamera = 7,
    eMapIconType_Player = 8,
    eMapIconType_Competitor = 9,
    eMapIconType_OnlineCompetitorBegin = 10,
    eMapIconType_OnlineCompetitor01 = 10,
    eMapIconType_OnlineCompetitor02 = 11,
    eMapIconType_OnlineCompetitor03 = 12,
    eMapIconType_OnlineCompetitor04 = 13,
    eMapIconType_OnlineCompetitor05 = 14,
    eMapIconType_OnlineCompetitor06 = 15,
    eMapIconType_OnlineCompetitor07 = 16,
    eMapIconType_OnlineCompetitor08 = 17,
    eMapIconType_OnlineCompetitorEnd = 17,
    eMapIconType_FollowLeader = 18,
    eMapIconType_StartLine = 19,
    eMapIconType_FinishLine = 20,
    eMapIconType_NextCheckpoint = 21,
    eMapIconType_Checkpoint = 22,
    eMapIconType_CheckpointDone = 23,
    eMapIconType_Best_Trick = 24,
    eMapIconType_DeathRace = 25,
    eMapIconType_Demo = 26,
    eMapIconType_FollowMe = 27,
    eMapIconType_Jam = 28,
    eMapIconType_NoSkateZone = 29,
    eMapIconType_OwnTheSpot = 30,
    eMapIconType_OwnTheSpotFound = 31,
    eMapIconType_OwnTheSpotCompleted = 32,
    eMapIconType_PointToPoint = 33,
    eMapIconType_SKATE = 34,
    eMapIconType_SKATE_FreePlay = 35,
    eMapIconType_Pro_Challenge = 36,
    eMapIconType_Pro_Sponsor = 37,
    eMapIconType_Tutorial = 38,
    eMapIconType_Waypoint = 39,
    eMapIconType_SessionMarker = 40,
    eMapIconType_NorthMarker = 41,
    eMapIconType_XGames = 42,
    eMapIconType_Popup_SecurityGuard = 43,
    eMapIconType_Film = 44,
    eMapIconType_PlanBTeleporter = 45,
    eMapIconType_XGamesTeleporter = 46,
    eMapIconType_MegaCompoundTeleporter = 47,
    eMapIconType_MAX = 48,
};

/// Map progression categories (hero, anti-hero, tutorial, own the spot, pro, X Games).
enum eMapProgCategory
{
    eMapProgCategory_Hero = 0,
    eMapProgCategory_AntiHero = 1,
    eMapProgCategory_Tutorial = 2,
    eMapProgCategory_OwnTheSpot = 3,
    eMapProgCategory_Pro = 4,
    eMapProgCategory_XGames = 5,
    eMapProgCategory_MAX = 6,
};

/// Map screen states.
enum eMapScreenState
{
    eMapScreenState_None = 0,
    eMapScreenState_HiLevel = 1,
    eMapScreenState_Detail = 2,
    eMapScreenState_Popup = 3,
    eMapScreenState_SetMarker = 4,
    eMapScreenState_ToggleLegend = 5,
    eMapScreenState_SetIconHilight = 6,
    eMapScreenState_Max = 7,
};

/// Player physics settings (truck tightness, wheel stiffness).
enum ePhysicsSettings
{
    ePhysicsSetting_TruckTightness = 0,
    ePhysicsSetting_WheelStiffness = 1,
    ePhysicsSetting_MAX = 2,
};

/// Race HUD layouts.
enum eRaceHUDStyle
{
    eRaceHUDStyle_Top3 = 0,
    eRaceHUDStyle_AboveAndBelow = 1,
};

/// Options of the end-of-mission menu.
enum eSk8BEEndMissionOptions
{
    eSk8BEEndMissionOptions_Continue = 0,
    eSk8BEEndMissionOptions_Retry = 1,
    eSk8BEEndMissionOptions_ViewPhotos = 2,
    eSk8BEEndMissionOptions_ViewReplay = 3,
    eSk8BEEndMissionOptions_SaveReplay = 4,
    eSk8BEEndMissionOptions_OnlineScores = 5,
    eSk8BEEndMissionOptions_ViewDemoPhotos = 6,
    eSk8BEEndMissionOptions_Quit = 7,
    eSk8BEEndMissionOptions_Max = 8,
    eSk8BEEndMissionOptions_Unknown = 9,
};

/// Options of the mission sign-up menu.
enum eSk8BESignUpMissionOptions
{
    eSk8BESignUpMissionOptions_Accept = 0,
    eSk8BESignUpMissionOptions_Decline = 1,
    eSk8BESignUpMissionOptions_SkipLesson = 2,
    eSk8BESignUpMissionOptions_TutorialWatch = 3,
    eSk8BESignUpMissionOptions_ExitTutorial = 4,
    eSk8BESignUpMissionOptions_Max = 5,
    eSk8BESignUpMissionOptions_Unknown = 6,
};

/// Controller gestures shown in tutorials and trick lists.
enum eSk8ControllerGesture
{
    eSk8ControllerGesture_None = 0,
    eSk8ControllerGesture_Flip360 = 1,
    eSk8ControllerGesture_PopShuvit360 = 2,
    eSk8ControllerGesture_Directions = 3,
    eSk8ControllerGesture_DPadUp = 4,
    eSk8ControllerGesture_FSNoseSlide = 5,
    eSk8ControllerGesture_HeelFlip = 6,
    eSk8ControllerGesture_KickFlip = 7,
    eSk8ControllerGesture_LBDPadLeft = 8,
    eSk8ControllerGesture_LBDPadRight = 9,
    eSk8ControllerGesture_LBHold = 10,
    eSk8ControllerGesture_Manual = 11,
    eSk8ControllerGesture_ManualToFlip = 12,
    eSk8ControllerGesture_Nollie = 13,
    eSk8ControllerGesture_Nollie360HardFlip = 14,
    eSk8ControllerGesture_Nollie360Shuvit = 15,
    eSk8ControllerGesture_NollieKickFlip = 16,
    eSk8ControllerGesture_NoseManual = 17,
    eSk8ControllerGesture_Ollie = 18,
    eSk8ControllerGesture_OllieHold = 19,
    eSk8ControllerGesture_FSPopShuvit = 20,
    eSk8ControllerGesture_PopShuvit = 21,
    eSk8ControllerGesture_Pumping = 22,
    eSk8ControllerGesture_PushAHold = 23,
    eSk8ControllerGesture_PushLight = 24,
    eSk8ControllerGesture_PushXHold = 25,
    eSk8ControllerGesture_TriggerDirections = 26,
    eSk8ControllerGesture_TriggerLeft = 27,
    eSk8ControllerGesture_TriggerRight = 28,
    eSk8ControllerGesture_TriggerSB = 29,
    eSk8ControllerGesture_ChristAir = 30,
    eSk8ControllerGesture_Spin = 31,
    eSk8ControllerGesture_Tweak = 32,
    eSk8ControllerGesture_360HardFlip = 33,
    eSk8ControllerGesture_360HeelFlip = 34,
    eSk8ControllerGesture_360InwardHeel = 35,
    eSk8ControllerGesture_360FSPopShuvit = 36,
    eSk8ControllerGesture_HardFlip = 37,
    eSk8ControllerGesture_InwardHeel = 38,
    eSk8ControllerGesture_VarialHeelFlip = 39,
    eSk8ControllerGesture_VarialKickFlip = 40,
    eSk8ControllerGesture_FSNolliePopShuvit = 41,
    eSk8ControllerGesture_Nollie360flip = 42,
    eSk8ControllerGesture_Nollie360HeelFlip = 43,
    eSk8ControllerGesture_Nollie360PopShuv = 44,
    eSk8ControllerGesture_NollieFS360PopShuv = 45,
    eSk8ControllerGesture_NollieHardFlip = 46,
    eSk8ControllerGesture_NollieHeel = 47,
    eSk8ControllerGesture_NollieInwardHeel = 48,
    eSk8ControllerGesture_NolliePopShuvit = 49,
    eSk8ControllerGesture_NollieVarialHeelFlip = 50,
    eSk8ControllerGesture_NollieVarialKickFlip = 51,
    eSk8ControllerGesture_Nollie360InwardHeelFlip = 52,
    eSk8ControllerGesture_TriggerLeftLarge = 53,
    eSk8ControllerGesture_TriggerRightLarge = 54,
    eSk8ControllerGesture_TriggerBothLarge = 55,
    eSk8ControllerGesture_Max = 56,
    eSk8ControllerGesture_Unknown = 57,
};

/// Controller sequences shown in tutorials.
enum eSk8ControllerSequence
{
    eSk8ControllerSequence_None = 0,
    eSk8ControllerSequence_LeftButton = 1,
    eSk8ControllerSequence_BottomButton = 2,
    eSk8ControllerSequence_LeftAndBottomButton = 3,
    eSk8ControllerSequence_LeftAnalog = 4,
    eSk8ControllerSequence_LeftAnalogQuick = 5,
    eSk8ControllerSequence_RightAnalog = 6,
    eSk8ControllerSequence_RightAnalogTrigger = 7,
    eSk8ControllerSequence_RightAnalogGesture = 8,
    eSk8ControllerSequence_ChristAir = 9,
    eSk8ControllerSequence_LeftTrigger = 10,
    eSk8ControllerSequence_RightTrigger = 11,
    eSk8ControllerSequence_BothTriggers = 12,
    eSk8ControllerSequence_Max = 13,
    eSk8ControllerSequence_Unknown = 14,
};

/// Bottom panel of the HUD leaderboard.
enum eSk8HUDLeaderboardBottomScreen
{
    eSk8HUDLeaderboardBottomState_Cash = 0,
    eSk8HUDLeaderboardBottomState_Message = 1,
    eSk8HUDLeaderboardBottomState_Max = 2,
    eSk8HUDLeaderboardBottomState_Unknown = 3,
};

/// Options of the HUD leaderboard.
enum eSk8HUDLeaderboardOptions
{
    eSk8HUDLeaderboardOptions_Proceed = 0,
    eSk8HUDLeaderboardOptions_ContinueRetry = 1,
    eSk8HUDLeaderboardOptions_RetryQuit = 2,
    eSk8HUDLeaderboardOptions_PartyPlayFinal = 3,
    eSk8HUDLeaderboardOptions_Max = 4,
};

/// Replay editor effects.
enum eSk8ReplayEffect
{
    eSk8ReplayEffect_None = 0,
    eSk8ReplayEffect_Greyscale = 1,
    eSk8ReplayEffect_Sepia = 2,
    eSk8ReplayEffect_Negative = 3,
    eSk8ReplayEffect_80s = 4,
    eSk8ReplayEffect_Video = 5,
    eSk8ReplayEffect_Experimental = 6,
    eSk8ReplayEffect_Copper = 7,
    eSk8ReplayEffect_TBD1 = 8,
    eSk8ReplayEffect_TBD2 = 9,
    eSk8ReplayEffect_TBD3 = 10,
    eSk8ReplayEffect_Max = 11,
    eSk8ReplayEffect_Unknown = 12,
};

/// Replay editor effect types.
enum eSk8_REPLAYEFFECT_TYPES
{
    eSk8_REPLAYEFFECT_CAMERA = 0,
    eSk8_REPLAYEFFECT_EFFECT = 1,
    eSk8_REPLAYEFFECT_SPEED = 2,
    eSk8_REPLAYEFFECT_MAX = 3,
};

/// Replay editor camera modifiers.
enum eSk8_REPLAYMODIFIER_CAMERA
{
    eSk8_REPLAYMODIFIER_CAMERA_1 = 0,
    eSk8_REPLAYMODIFIER_CAMERA_2 = 1,
    eSk8_REPLAYMODIFIER_CAMERA_3 = 2,
    eSk8_REPLAYMODIFIER_CAMERA_4 = 3,
    eSk8_REPLAYMODIFIER_CAMERA_MAX = 4,
};

/// State of a skate spot (found, not found, owned).
enum eSpotStatus
{
    eSpotStatus_None = 0,
    eSpotStatus_Found = 1,
    eSpotStatus_NotFound = 2,
    eSpotStatus_Owned = 3,
    eSpotStatus_MAX = 4,
};

/// Outcome of a trick attempt (success or wipeout).
enum eTrickCompletionStatus
{
    eTrickCompletionStatus_None = 0,
    eTrickCompletionStatus_Success = 1,
    eTrickCompletionStatus_Wipeout = 2,
};

/// Stance a trick is done in.
enum eTrickStance
{
    eTrickStance_Regular = 0,
    eTrickStance_Switch = 1,
};

/// Measurement units (metric or imperial).
enum eUnitsType
{
    eUnitsType_Metric = 0,
    eUnitsType_Imperial = 1,
};

/// Locations unlocked during the career.
enum eUnlockableLocations
{
    eUnlockableLocations_ah_u4_diypark01 = 0,
    eUnlockableLocations_he_a4_planbwarehouse01 = 1,
    eUnlockableLocations_he_p3_mansionpool01 = 2,
    eUnlockableLocations_fp_pe_stadiumfences01 = 3,
    eUnlockableLocations_fp_pe_megacompound01 = 4,
    eUnlockableLocations_ah_p5_matrixelevator01 = 5,
    eUnlockableLocations_he_p5_artgallery01 = 6,
    eUnlockableLocations_Max = 7,
    eUnlockableLocations_Unknown = 8,
};

/// Audio volume mode (full or midnight).
enum eVolumeMode
{
    eVolumeMode_Full = 0,
    eVolumeMode_Midnight = 1,
};

/// Objective text shown on the end-of-mission screen.
struct sEndMissionObjective
{
    const char *mText;
};

/// Replay effect: FMV template and name.
struct sReplayEffectsTemplates
{
    const char *mFMVTemplate;
    char mFMVName[32];
};

/// Tutorial controller text per platform (Xenon, PS3).
struct sTutorialControllerInfo
{
    const char *mpXenon;
    const char *mpPS3;
};

/// Tutorial gesture text per platform (Xenon, PS3).
struct sTutorialGestureInfo
{
    const char *mpXenon;
    const char *mpPS3;
};

/// Unlockable location: its district and name.
struct sUnlockableLocationTemplates
{
    eUnlockableLocations location;
    eMapDistrict district;
    const char *name;
};

/// Maps an activity hash to the map progression category of its icon.
struct tSpecialIconPathMapping
{
    unsigned int ActivityHash;
    eMapProgCategory IconPath;
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_ONLINE_H
