// <xonline.h> for the PC build (owner: network lane).
//
// The user / profile / Xbox LIVE names of the XDK.  On the console they are spread over <xbox.h>
// (XUID, XOVERLAPPED, XUser*, achievements, the XShow*UI guide calls), <xam.h> (XNotify),
// <xconfig.h> (XC_LANGUAGE_*) and <xonline.h> (XOnline*, XSession*, friends, presence, storage);
// the XDK's <xtl.h> includes all of them, and so does the shim <xtl.h>.  Layouts, values and
// signatures are the XDK's (pack(1) for the friend / presence records as on the console).
//
// Implemented in port/platform/xonline.cpp as an offline console:
//
//   * user 0 is signed in *locally* (eXUserSigninState_SignedInLocally) with an offline XUID
//     and a gamertag taken from SK8_GAMERTAG or the Windows user name; users 1-3 are not
//     signed in.  Nobody is ever signed in to LIVE, so the game's online menus report LIVE as
//     unavailable through their normal "not signed in to LIVE" paths;
//   * privileges are granted to the local user (on the console they restrict LIVE accounts);
//   * every LIVE service call (sessions, friends, presence, stats, storage, invites, service
//     info) fails: synchronously with ERROR_FUNCTION_FAILED, or, when an XOVERLAPPED is given,
//     by completing it at once with that error (the call returns ERROR_IO_PENDING, as the
//     console does, and XGetOverlappedResult / XGetOverlappedExtendedError report the error);
//   * enumerators return no items; notification listeners never deliver a notification;
//   * the Guide UIs show nothing: XShowSigninUI succeeds (the local user is signed in already),
//     the others return ERROR_FUNCTION_FAILED.
#ifndef SK8_XDK_SHIM_XONLINE_H
#define SK8_XDK_SHIM_XONLINE_H

#include <xtl.h>
#include <winsockx.h>
#include <xinputdefs.h>         // XUSER_MAX_COUNT, XUSER_INDEX_* (as on the console)

#ifdef __cplusplus
extern "C" {
#endif

// ==========================================================================================
// <xbox.h>: users
// ==========================================================================================
#define XUSER_NAME_SIZE                 16
#define XUSER_MAX_NAME_LENGTH           (XUSER_NAME_SIZE - 1)

typedef ULONGLONG                       XUID;
typedef XUID                            *PXUID;

#define INVALID_XUID                    ((XUID) 0)

FORCEINLINE BOOL WINAPI IsEqualXUID(XUID xuid1, XUID xuid2) { return (xuid1 == xuid2); }
FORCEINLINE BOOL WINAPI IsTeamXUID(XUID xuid)
{
    return (xuid & 0xFF00000000000000ull) == 0xFE00000000000000ull;
}
// <xonline.h> XUID compatibility macros
#define IsOfflineXUID(xuid)             (((xuid) & 0xF000000000000000ull) == 0xE000000000000000ull)
#define IsOnlineXUID(xuid)              (((xuid) & 0xFFFF000000000000ull) == 0x0009000000000000ull)
#define IsGuestXUID(xuid)               ((((DWORD)((xuid) >> 32)) & 0x00C00000) != 0)

DWORD WINAPI XGetLanguage(VOID);
DWORD WINAPI XGetLocale(VOID);

// <xconfig.h> language values
#ifndef XC_LANGUAGE_ENGLISH
#define XC_LANGUAGE_ENGLISH             0x01
#define XC_LANGUAGE_JAPANESE            0x02
#define XC_LANGUAGE_GERMAN              0x03
#define XC_LANGUAGE_FRENCH              0x04
#define XC_LANGUAGE_SPANISH             0x05
#define XC_LANGUAGE_ITALIAN             0x06
#define XC_LANGUAGE_KOREAN              0x07
#define XC_LANGUAGE_TCHINESE            0x08
#define XC_LANGUAGE_PORTUGUESE          0x09
#define XC_LANGUAGE_SCHINESE            0x0A
#define XC_LANGUAGE_POLISH              0x0B
#define XC_LANGUAGE_RUSSIAN             0x0C
#endif

// ------------------------------------------------------------------------------------------
// Xbox-specific overlapped I/O
// ------------------------------------------------------------------------------------------
typedef struct _XOVERLAPPED XOVERLAPPED, *PXOVERLAPPED;

typedef VOID (WINAPI *PXOVERLAPPED_COMPLETION_ROUTINE)(DWORD dwErrorCode,
                                                       DWORD dwNumberOfBytesTransfered,
                                                       PXOVERLAPPED pOverlapped);

struct _XOVERLAPPED
{
    ULONG_PTR                           InternalLow;
    ULONG_PTR                           InternalHigh;
    ULONG_PTR                           InternalContext;
    HANDLE                              hEvent;
    PXOVERLAPPED_COMPLETION_ROUTINE     pCompletionRoutine;
    DWORD_PTR                           dwCompletionContext;
    DWORD                               dwExtendedError;
};

#define XHasOverlappedIoCompleted(lpOverlapped) \
    (*((volatile ULONG_PTR*)(&(lpOverlapped)->InternalLow)) != ERROR_IO_PENDING)

DWORD WINAPI XGetOverlappedResult(PXOVERLAPPED pOverlapped, LPDWORD pdwResult, BOOL bWait);
DWORD WINAPI XGetOverlappedExtendedError(PXOVERLAPPED pOverlapped);
DWORD WINAPI XCancelOverlapped(PXOVERLAPPED pOverlapped);

DWORD WINAPI XEnumerate(HANDLE hEnum, PVOID pvBuffer, DWORD cbBuffer, PDWORD pcItemsReturned,
                        PXOVERLAPPED pOverlapped);

// ------------------------------------------------------------------------------------------
// Sign-in state, names, privileges
// ------------------------------------------------------------------------------------------
typedef enum _XUSER_SIGNIN_STATE
{
    eXUserSigninState_NotSignedIn,
    eXUserSigninState_SignedInLocally,
    eXUserSigninState_SignedInToLive
} XUSER_SIGNIN_STATE;

DWORD WINAPI XUserGetXUID(DWORD dwUserIndex, PXUID pxuid);
DWORD WINAPI XUserGetName(DWORD dwUserIndex, LPSTR szUserName, DWORD cchUserName);
XUSER_SIGNIN_STATE WINAPI XUserGetSigninState(DWORD dwUserIndex);
FLOAT WINAPI XUserGetReputationStars(FLOAT fGamerRating);

#define XUSER_INFO_FLAG_LIVE_ENABLED    0x00000001
#define XUSER_INFO_FLAG_GUEST           0x00000002

typedef struct _XUSER_SIGNIN_INFO
{
   XUID                 xuid;
   DWORD                dwInfoFlags;
   XUSER_SIGNIN_STATE   UserSigninState;
   DWORD                dwGuestNumber;
   DWORD                dwSponsorUserIndex;
   CHAR                 szUserName[XUSER_NAME_SIZE];
} XUSER_SIGNIN_INFO, * PXUSER_SIGNIN_INFO;

#define XUSER_GET_SIGNIN_INFO_OFFLINE_XUID_ONLY     0x00000001
#define XUSER_GET_SIGNIN_INFO_ONLINE_XUID_ONLY      0x00000002

DWORD WINAPI XUserGetSigninInfo(DWORD dwUserIndex, DWORD dwFlags, PXUSER_SIGNIN_INFO pSigninInfo);

typedef enum _XPRIVILEGE_TYPE
{
    XPRIVILEGE_MULTIPLAYER_SESSIONS              = 254,
    XPRIVILEGE_COMMUNICATIONS                    = 252,
    XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY       = 251,
    XPRIVILEGE_PROFILE_VIEWING                   = 249,
    XPRIVILEGE_PROFILE_VIEWING_FRIENDS_ONLY      = 248,
    XPRIVILEGE_USER_CREATED_CONTENT              = 247,
    XPRIVILEGE_USER_CREATED_CONTENT_FRIENDS_ONLY = 246,
    XPRIVILEGE_PURCHASE_CONTENT                  = 245,
    XPRIVILEGE_PRESENCE                          = 244,
    XPRIVILEGE_PRESENCE_FRIENDS_ONLY             = 243,
    XPRIVILEGE_TRADE_CONTENT                     = 238,
    XPRIVILEGE_VIDEO_COMMUNICATIONS              = 235,
    XPRIVILEGE_VIDEO_COMMUNICATIONS_FRIENDS_ONLY = 234,
} XPRIVILEGE_TYPE;

DWORD WINAPI XUserAreUsersFriends(DWORD dwUserIndex, PXUID pXuids, DWORD dwXuidCount,
                                  PBOOL pfResult, PXOVERLAPPED pOverlapped);
DWORD WINAPI XUserCheckPrivilege(DWORD dwUserIndex, XPRIVILEGE_TYPE PrivilegeType,
                                 PBOOL pfResult);

// ------------------------------------------------------------------------------------------
// Contexts and properties
// ------------------------------------------------------------------------------------------
typedef struct _XUSER_DATA
{
    BYTE                                type;

    union
    {
        LONG                            nData;     // XUSER_DATA_TYPE_INT32
        LONGLONG                        i64Data;   // XUSER_DATA_TYPE_INT64
        double                          dblData;   // XUSER_DATA_TYPE_DOUBLE
        struct                                     // XUSER_DATA_TYPE_UNICODE
        {
            DWORD                       cbData;    // includes null-terminator
            LPWSTR                      pwszData;
        } string;
        FLOAT                           fData;     // XUSER_DATA_TYPE_FLOAT
        struct                                     // XUSER_DATA_TYPE_BINARY
        {
            DWORD                       cbData;
            PBYTE                       pbData;
        } binary;
        FILETIME                        ftData;    // XUSER_DATA_TYPE_DATETIME
    };
} XUSER_DATA, *PXUSER_DATA;

typedef struct _XUSER_PROPERTY
{
    DWORD                               dwPropertyId;
    XUSER_DATA                          value;
} XUSER_PROPERTY, *PXUSER_PROPERTY;

typedef struct _XUSER_CONTEXT
{
    DWORD                               dwContextId;
    DWORD                               dwValue;
} XUSER_CONTEXT, *PXUSER_CONTEXT;

#define XUSER_DATA_TYPE_CONTEXT         ((BYTE)0)
#define XUSER_DATA_TYPE_INT32           ((BYTE)1)
#define XUSER_DATA_TYPE_INT64           ((BYTE)2)
#define XUSER_DATA_TYPE_DOUBLE          ((BYTE)3)
#define XUSER_DATA_TYPE_UNICODE         ((BYTE)4)
#define XUSER_DATA_TYPE_FLOAT           ((BYTE)5)
#define XUSER_DATA_TYPE_BINARY          ((BYTE)6)
#define XUSER_DATA_TYPE_DATETIME        ((BYTE)7)
#define XUSER_DATA_TYPE_NULL            ((BYTE)0xFF)

DWORD WINAPI XUserGetContext(DWORD dwUserIndex, XUSER_CONTEXT* pContext, PXOVERLAPPED pOverlapped);
VOID  WINAPI XUserSetContext(DWORD dwUserIndex, DWORD dwContextId, DWORD dwContextValue);
DWORD WINAPI XUserSetContextEx(DWORD dwUserIndex, DWORD dwContextId, DWORD dwContextValue,
                               PXOVERLAPPED pOverlapped);
DWORD WINAPI XUserGetProperty(DWORD dwUserIndex, DWORD* pcbActual, XUSER_PROPERTY* pProperty,
                              PXOVERLAPPED pOverlapped);
VOID  WINAPI XUserSetProperty(DWORD dwUserIndex, DWORD dwPropertyId, DWORD cbValue,
                              CONST VOID* pvValue);
DWORD WINAPI XUserSetPropertyEx(DWORD dwUserIndex, DWORD dwPropertyId, DWORD cbValue,
                                CONST VOID* pvValue, PXOVERLAPPED pOverlapped);

#define X_PROPERTY_TYPE_MASK            0xF0000000
#define X_PROPERTY_SCOPE_MASK           0x00008000
#define X_PROPERTY_ID_MASK              0x00007FFF
#define XPROPERTYID(global, type, id)   ((global ? X_PROPERTY_SCOPE_MASK : 0) | ((type << 28) & X_PROPERTY_TYPE_MASK) | (id & X_PROPERTY_ID_MASK))
#define XCONTEXTID(global, id)          XPROPERTYID(global, XUSER_DATA_TYPE_CONTEXT, id)
#define XPROPERTYTYPEFROMID(id)         ((id >> 28) & 0xf)
#define XISSYSTEMPROPERTY(id)           (id & X_PROPERTY_SCOPE_MASK)

#define X_CONTEXT_PRESENCE              XCONTEXTID(1, 0x1)
#define X_CONTEXT_GAME_TYPE             XCONTEXTID(1, 0xA)
#define X_CONTEXT_GAME_MODE             XCONTEXTID(1, 0xB)

#define X_PROPERTY_RANK                 XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0x1)
#define X_PROPERTY_GAMERNAME            XPROPERTYID(1, XUSER_DATA_TYPE_UNICODE, 0x2)
#define X_PROPERTY_SESSION_ID           XPROPERTYID(1, XUSER_DATA_TYPE_INT64,   0x3)
#define X_PROPERTY_GAMER_ZONE           XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0x101)
#define X_PROPERTY_GAMER_COUNTRY        XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0x102)
#define X_PROPERTY_GAMER_LANGUAGE       XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0x103)
#define X_PROPERTY_GAMER_RATING         XPROPERTYID(1, XUSER_DATA_TYPE_FLOAT,   0x104)
#define X_PROPERTY_GAMER_MU             XPROPERTYID(1, XUSER_DATA_TYPE_DOUBLE,  0x105)
#define X_PROPERTY_GAMER_SIGMA          XPROPERTYID(1, XUSER_DATA_TYPE_DOUBLE,  0x106)
#define X_PROPERTY_GAMER_PUID           XPROPERTYID(1, XUSER_DATA_TYPE_INT64,   0x107)
#define X_PROPERTY_AFFILIATE_SCORE      XPROPERTYID(1, XUSER_DATA_TYPE_INT64,   0x108)
#define X_PROPERTY_GAMER_HOSTNAME       XPROPERTYID(1, XUSER_DATA_TYPE_UNICODE, 0x109)
#define X_PROPERTY_RELATIVE_SCORE       XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0xA)
#define X_PROPERTY_SESSION_TEAM         XPROPERTYID(1, XUSER_DATA_TYPE_INT32,   0xB)
#define X_PROPERTY_PLAYER_PARTIAL_PLAY_PERCENTAGE       XPROPERTYID(1, XUSER_DATA_TYPE_INT32,  0xC)
#define X_PROPERTY_PLAYER_SKILL_UPDATE_WEIGHTING_FACTOR XPROPERTYID(1, XUSER_DATA_TYPE_INT32,  0xD)
#define X_PROPERTY_SESSION_SKILL_BETA                   XPROPERTYID(1, XUSER_DATA_TYPE_DOUBLE, 0xE)
#define X_PROPERTY_SESSION_SKILL_TAU                    XPROPERTYID(1, XUSER_DATA_TYPE_DOUBLE, 0xF)
#define X_PROPERTY_SESSION_SKILL_DRAW_PROBABILITY       XPROPERTYID(1, XUSER_DATA_TYPE_INT32,  0x10)
#define X_PROPERTY_ATTACHMENT_SIZE                      XPROPERTYID(1, XUSER_DATA_TYPE_INT32,  0x11)

#define X_CONTEXT_GAME_TYPE_RANKED      0
#define X_CONTEXT_GAME_TYPE_STANDARD    1

// ------------------------------------------------------------------------------------------
// Achievements
// ------------------------------------------------------------------------------------------
typedef struct
{
    DWORD                               dwUserIndex;
    DWORD                               dwAchievementId;
} XUSER_ACHIEVEMENT, *PXUSER_ACHIEVEMENT;

DWORD WINAPI XUserWriteAchievements(DWORD dwNumAchievements,
                                    CONST XUSER_ACHIEVEMENT* pAchievements,
                                    PXOVERLAPPED pOverlapped);

typedef struct
{
    DWORD                               dwId;
    LPWSTR                              pwszLabel;
    LPWSTR                              pwszDescription;
    LPWSTR                              pwszUnachieved;
    DWORD                               dwImageId;
    DWORD                               dwCred;
    FILETIME                            ftAchieved;
    DWORD                               dwFlags;
} XACHIEVEMENT_DETAILS, *PXACHIEVEMENT_DETAILS;

#define XACHIEVEMENT_MAX_LABEL_LENGTH   32
#define XACHIEVEMENT_MAX_DESC_LENGTH    100
#define XACHIEVEMENT_MAX_UNACH_LENGTH   100
#define XACHIEVEMENT_SIZE_BASE          (sizeof(XACHIEVEMENT_DETAILS))
#define XACHIEVEMENT_SIZE_STRINGS       (sizeof(WCHAR) * (XACHIEVEMENT_MAX_LABEL_LENGTH  + XACHIEVEMENT_MAX_DESC_LENGTH + XACHIEVEMENT_MAX_UNACH_LENGTH))
#define XACHIEVEMENT_SIZE_FULL          (XACHIEVEMENT_SIZE_BASE + XACHIEVEMENT_SIZE_STRINGS)
#define XACHIEVEMENT_INVALID_ID         ((DWORD)0xFFFFFFFF)

#define XACHIEVEMENT_DETAILS_MASK_TYPE          0x00000007
#define XACHIEVEMENT_DETAILS_SHOWUNACHIEVED     0x00000008
#define XACHIEVEMENT_DETAILS_ACHIEVED_ONLINE    0x00010000
#define XACHIEVEMENT_DETAILS_ACHIEVED           0x00020000
#define AchievementType(dwFlags)           (dwFlags & XACHIEVEMENT_DETAILS_MASK_TYPE)
#define AchievementShowUnachieved(dwFlags) (dwFlags & XACHIEVEMENT_DETAILS_SHOWUNACHIEVED ? TRUE : FALSE)
#define AchievementEarnedOnline(dwFlags)   (dwFlags & XACHIEVEMENT_DETAILS_ACHIEVED_ONLINE ? TRUE : FALSE)
#define AchievementEarned(dwFlags)         (dwFlags & XACHIEVEMENT_DETAILS_ACHIEVED ? TRUE : FALSE)

#define XACHIEVEMENT_TYPE_COMPLETION            1
#define XACHIEVEMENT_TYPE_LEVELING              2
#define XACHIEVEMENT_TYPE_UNLOCK                3
#define XACHIEVEMENT_TYPE_EVENT                 4
#define XACHIEVEMENT_TYPE_TOURNAMENT            5
#define XACHIEVEMENT_TYPE_CHECKPOINT            6
#define XACHIEVEMENT_TYPE_OTHER                 7

#define XACHIEVEMENT_DETAILS_ALL                0xFFFFFFFF
#define XACHIEVEMENT_DETAILS_LABEL              0x00000001
#define XACHIEVEMENT_DETAILS_DESCRIPTION        0x00000002
#define XACHIEVEMENT_DETAILS_UNACHIEVED         0x00000004
#define XACHIEVEMENT_DETAILS_TFC                0x00000020

DWORD WINAPI XUserCreateAchievementEnumerator(DWORD dwTitleId, DWORD dwUserIndex, XUID xuid,
                                              DWORD dwDetailFlags, DWORD dwStartingIndex,
                                              DWORD cItem, PDWORD pcbBuffer, PHANDLE ph);
DWORD WINAPI XUserReadAchievementPicture(DWORD dwUserIndex, DWORD dwTitleId, DWORD dwImageId,
                                         PBYTE pbTextureBuffer, DWORD dwPitch, DWORD dwHeight,
                                         PXOVERLAPPED pOverlapped);

// ------------------------------------------------------------------------------------------
// Guide UI
// ------------------------------------------------------------------------------------------
#define XSSUI_FLAGS_LOCALSIGNINONLY                 0x00000001
#define XSSUI_FLAGS_SHOWONLYONLINEENABLED           0x00000002
#define XSSUI_FLAGS_CONVERTOFFLINETOGUEST           0x00400000

DWORD WINAPI XShowSigninUI(DWORD cPanes, DWORD dwFlags);
DWORD WINAPI XShowFriendsUI(DWORD dwUserIndex);
DWORD WINAPI XShowPlayersUI(DWORD dwUserIndex);
DWORD WINAPI XShowMessagesUI(DWORD dwUserIndex);
DWORD WINAPI XShowMessageComposeUI(DWORD dwUserIndex, CONST XUID* pXuidRecipients,
                                   DWORD cRecipients, LPCWSTR wszText);
DWORD WINAPI XShowGameInviteUI(DWORD dwUserIndex, CONST XUID* pXuidRecipients, DWORD cRecipients,
                               LPCWSTR wszUnused);
DWORD WINAPI XShowFriendRequestUI(DWORD dwUserIndex, XUID xuidUser);
DWORD WINAPI XShowGamerCardUI(DWORD dwUserIndex, XUID XuidPlayer);
DWORD WINAPI XShowAchievementsUI(DWORD dwUserIndex);
DWORD WINAPI XShowMarketplaceUI(DWORD dwUserIndex, DWORD dwEntryPoint, ULONGLONG qwOfferID,
                                DWORD dwContentCategories);
DWORD WINAPI XShowPlayerReviewUI(DWORD dwUserIndex, XUID XuidFeedbackTarget);

// Guide custom actions (<xbox.h> in the XDK): the title's buttons on a gamer card. No Guide on PC,
// so no action is ever pressed (XCustomGetLastActionPress* return FALSE).
typedef enum
{
    XCUSTOMACTION_FLAG_CLOSES_GUIDE     = 0x00000001,
    XCUSTOMACTION_FLAG_DELETES_MESSAGE  = 0x00000002
} XCUSTOMACTION_FLAGS;

typedef struct
{
    WORD                                wActionId;
    WCHAR                               wszActionText[23];
    DWORD                               dwFlags;
} XCUSTOMACTION;

VOID WINAPI XCustomSetAction(DWORD dwActionIndex, LPCWSTR szActionText, DWORD dwFlags);
VOID WINAPI XCustomRegisterDynamicActions(VOID);
VOID WINAPI XCustomUnregisterDynamicActions(VOID);
BOOL WINAPI XCustomGetCurrentGamercard(DWORD *pdwUserIndex, XUID *pXuid);
DWORD WINAPI XCustomSetDynamicActions(DWORD dwUserIndex, XUID xuid, CONST XCUSTOMACTION *pCustomActions,
                                      WORD cCustomActions);
BOOL WINAPI XCustomGetLastActionPress(DWORD *pdwUserIndex, DWORD *pdwActionIndex, XUID *pXuid);
BOOL WINAPI XCustomGetLastActionPressEx(DWORD *pdwUserIndex, DWORD *pdwActionId, XUID *pXuid,
                                        BYTE *pbPayload, WORD *pcbPayload);

// ==========================================================================================
// <xam.h>: notifications
// ==========================================================================================
#define XNID(Version, Area, Index)      (DWORD)( (WORD)(Area) << 25 | (WORD)(Version) << 16 | (WORD)(Index))
#define XNID_VERSION(msgid)             (((msgid) >> 16) & 0x1FF)
#define XNID_AREA(msgid)                (((msgid) >> 25) & 0x3F)
#define XNID_INDEX(msgid)               ((msgid) & 0xFFFF)

#define XNOTIFY_SYSTEM                  (0x00000001)
#define XNOTIFY_LIVE                    (0x00000002)
#define XNOTIFY_FRIENDS                 (0x00000004)
#define XNOTIFY_CUSTOM                  (0x00000008)
#define XNOTIFY_XMP                     (0x00000020)
#define XNOTIFY_MSGR                    (0x00000040)
#define XNOTIFY_ALL                     (XNOTIFY_SYSTEM | XNOTIFY_LIVE | XNOTIFY_FRIENDS | XNOTIFY_CUSTOM | XNOTIFY_XMP | XNOTIFY_MSGR)

#define _XNAREA_SYSTEM                  (0)
#define _XNAREA_LIVE                    (1)
#define _XNAREA_FRIENDS                 (2)
#define _XNAREA_CUSTOM                  (3)
#define _XNAREA_XMP                     (5)
#define _XNAREA_MSGR                    (6)

#define XN_SYS_FIRST                    XNID(0, _XNAREA_SYSTEM, 0x0001)
#define XN_SYS_UI                       XNID(0, _XNAREA_SYSTEM, 0x0009)
#define XN_SYS_SIGNINCHANGED            XNID(0, _XNAREA_SYSTEM, 0x000a)
#define XN_SYS_STORAGEDEVICESCHANGED    XNID(0, _XNAREA_SYSTEM, 0x000b)
#define XN_SYS_PROFILESETTINGCHANGED    XNID(0, _XNAREA_SYSTEM, 0x000e)
#define XN_SYS_MUTELISTCHANGED          XNID(0, _XNAREA_SYSTEM, 0x0011)
#define XN_SYS_INPUTDEVICESCHANGED      XNID(0, _XNAREA_SYSTEM, 0x0012)
#define XN_SYS_INPUTDEVICECONFIGCHANGED XNID(1, _XNAREA_SYSTEM, 0x0013)
#define XN_SYS_LAST                     XNID(0, _XNAREA_SYSTEM, 0x0015)

#define XN_LIVE_FIRST                   XNID(0, _XNAREA_LIVE, 0x0001)
#define XN_LIVE_CONNECTIONCHANGED       XNID(0, _XNAREA_LIVE, 0x0001)
#define XN_LIVE_INVITE_ACCEPTED         XNID(0, _XNAREA_LIVE, 0x0002)
#define XN_LIVE_LINK_STATE_CHANGED      XNID(0, _XNAREA_LIVE, 0x0003)
#define XN_LIVE_CONTENT_INSTALLED       XNID(0, _XNAREA_LIVE, 0x0007)
#define XN_LIVE_MEMBERSHIP_PURCHASED    XNID(0, _XNAREA_LIVE, 0x0008)
#define XN_LIVE_VOICECHAT_AWAY          XNID(0, _XNAREA_LIVE, 0x0009)
#define XN_LIVE_PRESENCE_CHANGED        XNID(0, _XNAREA_LIVE, 0x000A)
#define XN_LIVE_LAST                    XNID(0, _XNAREA_LIVE, 0x0010)

#define XN_FRIENDS_FIRST                XNID(0, _XNAREA_FRIENDS, 0x0001)
#define XN_FRIENDS_PRESENCE_CHANGED     XNID(0, _XNAREA_FRIENDS, 0x0001)
#define XN_FRIENDS_FRIEND_ADDED         XNID(0, _XNAREA_FRIENDS, 0x0002)
#define XN_FRIENDS_FRIEND_REMOVED       XNID(0, _XNAREA_FRIENDS, 0x0003)
#define XN_FRIENDS_LAST                 XNID(0, _XNAREA_FRIENDS, 0x0008)

#define XN_CUSTOM_FIRST                 XNID(0, _XNAREA_CUSTOM, 0x0001)
#define XN_CUSTOM_GAMEBANNERPRESSED     XNID(0, _XNAREA_CUSTOM, 0x0002)
#define XN_CUSTOM_ACTIONPRESSED         XNID(0, _XNAREA_CUSTOM, 0x0003)
#define XN_CUSTOM_GAMERCARD             XNID(1, _XNAREA_CUSTOM, 0x0004)
#define XN_CUSTOM_LAST                  XNID(0, _XNAREA_CUSTOM, 0x0005)

#define XNOTIFYUI_POS_TOP               1
#define XNOTIFYUI_POS_BOTTOM            2
#define XNOTIFYUI_POS_LEFT              4
#define XNOTIFYUI_POS_RIGHT             8
#define XNOTIFYUI_POS_VCENTER           0
#define XNOTIFYUI_POS_HCENTER           0
#define XNOTIFYUI_POS_TOPLEFT           (XNOTIFYUI_POS_TOP     | XNOTIFYUI_POS_LEFT)
#define XNOTIFYUI_POS_TOPCENTER         (XNOTIFYUI_POS_TOP     | XNOTIFYUI_POS_HCENTER)
#define XNOTIFYUI_POS_TOPRIGHT          (XNOTIFYUI_POS_TOP     | XNOTIFYUI_POS_RIGHT)
#define XNOTIFYUI_POS_CENTERLEFT        (XNOTIFYUI_POS_VCENTER | XNOTIFYUI_POS_LEFT)
#define XNOTIFYUI_POS_CENTER            (XNOTIFYUI_POS_VCENTER | XNOTIFYUI_POS_HCENTER)
#define XNOTIFYUI_POS_CENTERRIGHT       (XNOTIFYUI_POS_VCENTER | XNOTIFYUI_POS_RIGHT)
#define XNOTIFYUI_POS_BOTTOMLEFT        (XNOTIFYUI_POS_BOTTOM  | XNOTIFYUI_POS_LEFT)
#define XNOTIFYUI_POS_BOTTOMCENTER      (XNOTIFYUI_POS_BOTTOM  | XNOTIFYUI_POS_HCENTER)
#define XNOTIFYUI_POS_BOTTOMRIGHT       (XNOTIFYUI_POS_BOTTOM  | XNOTIFYUI_POS_RIGHT)
#define XNOTIFYUI_POS_VALIDBITS         (XNOTIFYUI_POS_TOP | XNOTIFYUI_POS_BOTTOM | XNOTIFYUI_POS_LEFT | XNOTIFYUI_POS_RIGHT)

HANDLE WINAPI XNotifyCreateListener(ULONGLONG qwAreas);
BOOL   WINAPI XNotifyGetNext(HANDLE hNotification, DWORD dwMsgFilter, PDWORD pdwId,
                             PULONG_PTR pParam);
VOID   WINAPI XNotifyPositionUI(DWORD dwPosition);
DWORD  WINAPI XNotifyDelayUI(ULONG ulMilliSeconds);

// ==========================================================================================
// <xonline.h>
// ==========================================================================================
#define XONLINE_E_OVERFLOW                              _HRESULT_TYPEDEF_(0x80150001L)
#define XONLINE_E_NO_SESSION                            _HRESULT_TYPEDEF_(0x80150002L)
#define XONLINE_E_USER_NOT_LOGGED_ON                    _HRESULT_TYPEDEF_(0x80150003L)
#define XONLINE_E_NO_GUEST_ACCESS                       _HRESULT_TYPEDEF_(0x80150004L)
#define XONLINE_E_NOT_INITIALIZED                       _HRESULT_TYPEDEF_(0x80150005L)
#define XONLINE_E_NO_USER                               _HRESULT_TYPEDEF_(0x80150006L)
#define XONLINE_E_INTERNAL_ERROR                        _HRESULT_TYPEDEF_(0x80150007L)
#define XONLINE_E_OUT_OF_MEMORY                         _HRESULT_TYPEDEF_(0x80150008L)
#define XONLINE_E_TASK_BUSY                             _HRESULT_TYPEDEF_(0x80150009L)
#define XONLINE_E_SERVER_ERROR                          _HRESULT_TYPEDEF_(0x8015000AL)
#define XONLINE_E_IO_ERROR                              _HRESULT_TYPEDEF_(0x8015000BL)
#define XONLINE_E_USER_NOT_PRESENT                      _HRESULT_TYPEDEF_(0x8015000DL)
#define XONLINE_E_INVALID_REQUEST                       _HRESULT_TYPEDEF_(0x80150010L)
#define XONLINE_E_TASK_THROTTLED                        _HRESULT_TYPEDEF_(0x80150011L)
#define XONLINE_E_LOGON_NO_NETWORK_CONNECTION           _HRESULT_TYPEDEF_(0x80151000L)
#define XONLINE_E_LOGON_CANNOT_ACCESS_SERVICE           _HRESULT_TYPEDEF_(0x80151001L)
#define XONLINE_E_LOGON_CONNECTION_LOST                 _HRESULT_TYPEDEF_(0x80151004L)
#define XONLINE_S_LOGON_CONNECTION_ESTABLISHED          _HRESULT_TYPEDEF_(0x001510F0L)
#define XONLINE_S_LOGON_DISCONNECTED                    _HRESULT_TYPEDEF_(0x001510F1L)
#define XONLINE_E_SESSION_NOT_FOUND                     _HRESULT_TYPEDEF_(0x80155200L)
#define XONLINE_E_SESSION_FULL                          _HRESULT_TYPEDEF_(0x80155202L)
#define XONLINE_E_SESSION_WRONG_STATE                   _HRESULT_TYPEDEF_(0x80155206L)
#define XONLINE_E_SESSION_INSUFFICIENT_BUFFER           _HRESULT_TYPEDEF_(0x80155207L)
#define XONLINE_E_SESSION_NOT_LOGGED_ON                 _HRESULT_TYPEDEF_(0x80155209L)

DWORD WINAPI XUserMuteListQuery(DWORD dwUserIndex, XUID XuidRemoteTalker, BOOL *pfOnMuteList);

#define MAX_RICHPRESENCE_SIZE           64

// ------------------------------------------------------------------------------------------
// Friends and presence
// ------------------------------------------------------------------------------------------
#define XONLINE_MAX_FRIENDS                             100

#define XONLINE_FRIENDSTATE_FLAG_NONE                   0x00000000
#define XONLINE_FRIENDSTATE_FLAG_ONLINE                 0x00000001
#define XONLINE_FRIENDSTATE_FLAG_PLAYING                0x00000002
#define XONLINE_FRIENDSTATE_FLAG_VOICE                  0x00000008
#define XONLINE_FRIENDSTATE_FLAG_JOINABLE               0x00000010
#define XONLINE_FRIENDSTATE_MASK_GUESTS                 0x00000060
#define XONLINE_FRIENDSTATE_FLAG_JOINABLE_FRIENDS_ONLY  0x00000100
#define XONLINE_FRIENDSTATE_FLAG_SENTINVITE             0x04000000
#define XONLINE_FRIENDSTATE_FLAG_RECEIVEDINVITE         0x08000000
#define XONLINE_FRIENDSTATE_FLAG_INVITEACCEPTED         0x10000000
#define XONLINE_FRIENDSTATE_FLAG_INVITEREJECTED         0x20000000
#define XONLINE_FRIENDSTATE_FLAG_SENTREQUEST            0x40000000
#define XONLINE_FRIENDSTATE_FLAG_RECEIVEDREQUEST        0x80000000

#define XONLINE_FRIENDSTATE_ENUM_ONLINE                 0x00000000
#define XONLINE_FRIENDSTATE_ENUM_AWAY                   0x00010000
#define XONLINE_FRIENDSTATE_ENUM_BUSY                   0x00020000
#define XONLINE_FRIENDSTATE_MASK_USER_STATE             0x000F0000

#define XOnlineIsUserAway(dwState) ((dwState & XONLINE_FRIENDSTATE_FLAG_ONLINE) && \
    ((dwState & XONLINE_FRIENDSTATE_MASK_USER_STATE) == XONLINE_FRIENDSTATE_ENUM_AWAY))
#define XOnlineIsUserBusy(dwState) ((dwState & XONLINE_FRIENDSTATE_FLAG_ONLINE) && \
    ((dwState & XONLINE_FRIENDSTATE_MASK_USER_STATE) == XONLINE_FRIENDSTATE_ENUM_BUSY))

#pragma pack(push, 1)
typedef struct _XONLINE_FRIEND
{
    XUID                    xuid;
    CHAR                    szGamertag[XUSER_NAME_SIZE];
    DWORD                   dwFriendState;
    XNKID                   sessionID;
    DWORD                   dwTitleID;
    FILETIME                ftUserTime;
    XNKID                   xnkidInvite;
    FILETIME                gameinviteTime;
    DWORD                   cchRichPresence;
    WCHAR                   wszRichPresence[MAX_RICHPRESENCE_SIZE];
} XONLINE_FRIEND, *PXONLINE_FRIEND;

typedef struct _XONLINE_PRESENCE
{
    XUID                    xuid;
    DWORD                   dwState;
    XNKID                   sessionID;
    DWORD                   dwTitleID;
    FILETIME                ftUserTime;
    DWORD                   cchRichPresence;
    WCHAR                   wszRichPresence[MAX_RICHPRESENCE_SIZE];
} XONLINE_PRESENCE, *PXONLINE_PRESENCE;
#pragma pack(pop)

DWORD WINAPI XFriendsCreateEnumerator(DWORD dwUserIndex, DWORD dwStartingIndex,
                                      DWORD dwFriendsToReturn, DWORD *pcbBuffer, HANDLE *ph);
DWORD WINAPI XPresenceInitialize(DWORD cPeerSubscriptions);
DWORD WINAPI XPresenceSubscribe(DWORD dwUserIndex, DWORD cPeers, const XUID *pPeers);
DWORD WINAPI XPresenceUnsubscribe(DWORD dwUserIndex, DWORD cPeers, const XUID *pPeers);
DWORD WINAPI XPresenceCreateEnumerator(DWORD dwUserIndex, DWORD cPeers, const XUID *pPeers,
                                       DWORD dwStartingIndex, DWORD dwPeersToReturn,
                                       DWORD *pcbBuffer, HANDLE *ph);

// ------------------------------------------------------------------------------------------
// Account info (XAccountGetUserInfo)
// ------------------------------------------------------------------------------------------
#define MAX_FIRSTNAME_SIZE              64
#define MAX_LASTNAME_SIZE               64
#define MAX_EMAIL_SIZE                  129
#define MAX_STREET_SIZE                 128
#define MAX_CITY_SIZE                   64
#define MAX_DISTRICT_SIZE               64
#define MAX_STATE_SIZE                  64
#define MAX_POSTALCODE_SIZE             16

// pack(1) as on the console
#pragma pack(push, 1)
typedef struct _STRING_DATA
{
    WORD wStringSize;
    WCHAR *pszString;
} STRING_DATA;

typedef struct _STRING_VERIFY_RESPONSE
{
    WORD wNumStrings;
    HRESULT *pStringResult;
} STRING_VERIFY_RESPONSE;

typedef struct _ADDRESS_INFO
{
    WORD wStreet1Length;
    WCHAR *wszStreet1;
    WORD wStreet2Length;
    WCHAR *wszStreet2;
    WORD wCityLength;
    WCHAR *wszCity;
    WORD wDistrictLength;
    WCHAR *wszDistrict;
    WORD wStateLength;
    WCHAR *wszState;
    WORD wPostalCodeLength;
    WCHAR *wszPostalCode;
} ADDRESS_INFO;

typedef struct _GET_USER_INFO_RESPONSE
{
    WORD wFirstNameLength;
    WCHAR *wszFirstName;
    WORD wLastNameLength;
    WCHAR *wszLastName;
    ADDRESS_INFO addressInfo;
    WORD wEmailLength;
    WCHAR *wszEmail;
    WORD wLanguageId;
    BYTE bCountryId;
    BYTE bMsftOptIn;
    BYTE bParterOptIn;
    BYTE bAge;
} GET_USER_INFO_RESPONSE;
#pragma pack(pop)

DWORD WINAPI XStringVerify(DWORD dwFlags, const CHAR *szLocale, DWORD dwNumStrings,
                           const STRING_DATA *pStringData, DWORD cbResults,
                           STRING_VERIFY_RESPONSE *pResults, XOVERLAPPED *pXOverlapped);

FORCEINLINE DWORD WINAPI XAccountGetUserInfoResponseSize(void)
{
    return sizeof(GET_USER_INFO_RESPONSE) +
        (MAX_FIRSTNAME_SIZE * sizeof(WCHAR)) +
        (MAX_LASTNAME_SIZE * sizeof(WCHAR)) +
        (MAX_EMAIL_SIZE * sizeof(WCHAR)) +
        (MAX_STREET_SIZE * sizeof(WCHAR)) +     // street1
        (MAX_STREET_SIZE * sizeof(WCHAR)) +     // street2
        (MAX_CITY_SIZE * sizeof(WCHAR)) +
        (MAX_DISTRICT_SIZE * sizeof(WCHAR)) +
        (MAX_STATE_SIZE * sizeof(WCHAR)) +
        (MAX_POSTALCODE_SIZE * sizeof(WCHAR));
}

DWORD WINAPI _XAccountGetUserInfo(DWORD dwUserIndex, DWORD cbResults,
                                  GET_USER_INFO_RESPONSE *pResults, XOVERLAPPED *pXOverlapped);
#define XAccountGetUserInfo _XAccountGetUserInfo

// ------------------------------------------------------------------------------------------
// Startup, NAT type, service info
// ------------------------------------------------------------------------------------------
DWORD WINAPI XOnlineStartup(void);
DWORD WINAPI XOnlineCleanup(void);

typedef enum
{
    XONLINE_NAT_OPEN = 1,
    XONLINE_NAT_MODERATE,
    XONLINE_NAT_STRICT
} XONLINE_NAT_TYPE;

XONLINE_NAT_TYPE WINAPI XOnlineGetNatType(void);

#pragma pack(push, 4)
typedef struct _XONLINE_SERVICE_INFO
{
    DWORD          dwServiceID;
    IN_ADDR        serviceIP;
    WORD           wServicePort;
    WORD           wReserved;
} XONLINE_SERVICE_INFO, *PXONLINE_SERVICE_INFO;
#pragma pack(pop)

DWORD WINAPI XOnlineGetServiceInfo(DWORD dwServiceID, PXONLINE_SERVICE_INFO pServiceInfo);

DWORD WINAPI XTitleServerCreateEnumerator(LPCSTR pszServerInfo, DWORD cItem, PDWORD pcbBuffer,
                                          PHANDLE phEnum);

// ------------------------------------------------------------------------------------------
// Sessions
// ------------------------------------------------------------------------------------------
typedef struct _XSESSION_INFO
{
    XNKID sessionID;
    XNADDR hostAddress;
    XNKEY keyExchangeKey;
} XSESSION_INFO, *PXSESSION_INFO;

typedef enum _XSESSION_STATE
{
    XSESSION_STATE_LOBBY = 0,
    XSESSION_STATE_REGISTRATION,
    XSESSION_STATE_INGAME,
    XSESSION_STATE_REPORTING,
    XSESSION_STATE_DELETED
} XSESSION_STATE;

typedef struct _XSESSION_MEMBER
{
    XUID                xuidOnline;
    DWORD               dwUserIndex;
    DWORD               dwFlags;
} XSESSION_MEMBER;

typedef struct _XSESSION_LOCAL_DETAILS
{
    DWORD               dwUserIndexHost;
    DWORD               dwGameType;
    DWORD               dwGameMode;
    DWORD               dwFlags;
    DWORD               dwMaxPublicSlots;
    DWORD               dwMaxPrivateSlots;
    DWORD               dwAvailablePublicSlots;
    DWORD               dwAvailablePrivateSlots;
    DWORD               dwActualMemberCount;
    DWORD               dwReturnedMemberCount;
    XSESSION_STATE      eState;
    ULONGLONG           qwNonce;
    XSESSION_INFO       sessionInfo;
    XNKID               xnkidArbitration;
    XSESSION_MEMBER*    pSessionMembers;
} XSESSION_LOCAL_DETAILS;

typedef struct _XSESSION_SEARCHRESULT
{
    XSESSION_INFO   info;
    DWORD           dwOpenPublicSlots;
    DWORD           dwOpenPrivateSlots;
    DWORD           dwFilledPublicSlots;
    DWORD           dwFilledPrivateSlots;
    DWORD           cProperties;
    DWORD           cContexts;
    PXUSER_PROPERTY pProperties;
    PXUSER_CONTEXT  pContexts;
} XSESSION_SEARCHRESULT, *PXSESSION_SEARCHRESULT;

typedef struct _XSESSION_SEARCHRESULT_HEADER
{
    DWORD dwSearchResults;
    XSESSION_SEARCHRESULT *pResults;
} XSESSION_SEARCHRESULT_HEADER, *PXSESSION_SEARCHRESULT_HEADER;

typedef struct _XSESSION_REGISTRANT
{
    ULONGLONG qwMachineID;
    DWORD bTrustworthiness;
    DWORD bNumUsers;
    XUID *rgUsers;
} XSESSION_REGISTRANT;

typedef struct _XSESSION_REGISTRATION_RESULTS
{
    DWORD wNumRegistrants;
    XSESSION_REGISTRANT *rgRegistrants;
} XSESSION_REGISTRATION_RESULTS, *PXSESSION_REGISTRATION_RESULTS;

typedef struct _XSESSION_VIEW_PROPERTIES
{
    DWORD                   dwViewId;
    DWORD                   dwNumProperties;
    XUSER_PROPERTY*         pProperties;
} XSESSION_VIEW_PROPERTIES;

#define XSESSION_CREATE_USES_MASK                       0x0000003F
#define XSESSION_CREATE_HOST                            0x00000001
#define XSESSION_CREATE_USES_PRESENCE                   0x00000002
#define XSESSION_CREATE_USES_STATS                      0x00000004
#define XSESSION_CREATE_USES_MATCHMAKING                0x00000008
#define XSESSION_CREATE_USES_ARBITRATION                0x00000010
#define XSESSION_CREATE_USES_PEER_NETWORK               0x00000020
#define XSESSION_CREATE_MODIFIERS_MASK                  0x00000F00
#define XSESSION_CREATE_INVITES_DISABLED                0x00000100
#define XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED      0x00000200
#define XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED       0x00000400
#define XSESSION_CREATE_JOIN_VIA_PRESENCE_FRIENDS_ONLY  0x00000800
#define XSESSION_CREATE_SINGLEPLAYER_WITH_STATS     (XSESSION_CREATE_USES_PRESENCE | XSESSION_CREATE_USES_STATS | XSESSION_CREATE_INVITES_DISABLED | XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED | XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED)
#define XSESSION_CREATE_LIVE_MULTIPLAYER_STANDARD   (XSESSION_CREATE_USES_PRESENCE | XSESSION_CREATE_USES_STATS | XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK)
#define XSESSION_CREATE_LIVE_MULTIPLAYER_RANKED     (XSESSION_CREATE_LIVE_MULTIPLAYER_STANDARD | XSESSION_CREATE_USES_ARBITRATION)
#define XSESSION_CREATE_SYSTEMLINK                  (XSESSION_CREATE_USES_PEER_NETWORK)
#define XSESSION_CREATE_GROUP_LOBBY                 (XSESSION_CREATE_USES_PRESENCE | XSESSION_CREATE_USES_PEER_NETWORK)
#define XSESSION_CREATE_GROUP_GAME                  (XSESSION_CREATE_USES_STATS | XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK)

#define XSESSION_MEMBER_FLAGS_PRIVATE_SLOT              0x01
#define XSESSION_MEMBER_FLAGS_ZOMBIE                    0x02

#define X_STATS_VIEW_SKILL                              0xFFFF0000

DWORD WINAPI XSessionCreate(DWORD dwFlags, DWORD dwUserIndex, DWORD dwMaxPublicSlots,
                            DWORD dwMaxPrivateSlots, ULONGLONG* pqwSessionNonce,
                            PXSESSION_INFO pSessionInfo, PXOVERLAPPED pXOverlapped, HANDLE* ph);
DWORD WINAPI XSessionDelete(HANDLE hSession, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionStart(HANDLE hSession, DWORD dwFlags, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionEnd(HANDLE hSession, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionModify(HANDLE hSession, DWORD dwFlags, DWORD dwMaxPublicSlots,
                            DWORD dwMaxPrivateSlots, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionJoinLocal(HANDLE hSession, DWORD dwUserCount, const DWORD* pdwUserIndexes,
                               const BOOL* pfPrivateSlots, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionJoinRemote(HANDLE hSession, DWORD dwXuidCount, const XUID* pXuids,
                                const BOOL* pfPrivateSlots, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionLeaveLocal(HANDLE hSession, DWORD dwUserCount, const DWORD* pdwUserIndexes,
                                PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionLeaveRemote(HANDLE hSession, DWORD dwXuidCount, const XUID* pXuids,
                                 PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionGetDetails(HANDLE hSession, DWORD* pcbResultsBuffer,
                                XSESSION_LOCAL_DETAILS* pSessionDetails, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionMigrateHost(HANDLE hSession, DWORD dwUserIndex, XSESSION_INFO* pSessionInfo,
                                 PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionSearch(DWORD dwProcedureIndex, DWORD dwUserIndex, DWORD dwNumResults,
                            WORD wNumProperties, WORD wNumContexts,
                            PXUSER_PROPERTY pSearchProperties, PXUSER_CONTEXT pSearchContexts,
                            DWORD* pcbResultsBuffer, PXSESSION_SEARCHRESULT_HEADER pSearchResults,
                            PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionSearchByID(XNKID sessionID, DWORD dwUserIndex, DWORD* pcbResultsBuffer,
                                PXSESSION_SEARCHRESULT_HEADER pSearchResults,
                                PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionArbitrationRegister(HANDLE hSession, DWORD dwFlags, ULONGLONG qwSessionNonce,
                                         DWORD* pcbResultsBuffer,
                                         PXSESSION_REGISTRATION_RESULTS pRegistrationResults,
                                         PXOVERLAPPED pXOverlapped);
DWORD WINAPI XSessionWriteStats(HANDLE hSession, XUID xuid, DWORD dwNumViews,
                                CONST XSESSION_VIEW_PROPERTIES* pViews, XOVERLAPPED* pXOverlapped);
DWORD WINAPI XSessionFlushStats(HANDLE hSession, XOVERLAPPED* pXOverlapped);

// ------------------------------------------------------------------------------------------
// Invites
// ------------------------------------------------------------------------------------------
#pragma pack(push, 1)
typedef struct _XINVITE_INFO
{
    XUID xuidInvitee;
    XUID xuidInviter;
    DWORD dwTitleID;
    XSESSION_INFO hostInfo;
    BOOL fFromGameInvite;
} XINVITE_INFO, *PXINVITE_INFO;
#pragma pack(pop)

DWORD WINAPI XInviteGetAcceptedInfo(DWORD dwUserIndex, XINVITE_INFO *pInfo);
DWORD WINAPI XInviteSend(DWORD dwUserIndex, DWORD cInvitees, const XUID *pXuidInvitees,
                         const WCHAR *pszText, XOVERLAPPED *pXOverlapped);

#ifdef __cplusplus
}
#endif

// XContent (save packages, device selector) and profile settings: <xbox.h> / <xonline.h> on the
// console, a header of their own here (save lane).  Included last: it uses the types above, and
// every route to <xtl.h> passes through here.
#include <xcontent.h>

#endif // SK8_XDK_SHIM_XONLINE_H
