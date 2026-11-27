// xonline.cpp - the XDK user / profile / Xbox LIVE API on PC: an offline console with one local
// profile.  Owner: network lane.  Declared in port/xdk_shim/xonline.h (see the behaviour summary
// there).
//
// REAL:  the local user (user 0, signed in locally; gamertag from SK8_GAMERTAG or the Windows user
//        name, display only; one fixed offline XUID 0xE000000000000001), sign-in info,
//        privileges (all granted), the system language / locale, XOVERLAPPED completion, empty
//        enumerators, notification listeners
//        that never fire, achievements written for the local profile (logged; not stored yet).
// FAIL:  every Xbox LIVE service (sessions, friends, presence enumeration, invites, account info,
//        string verification, service info, title servers): ERROR_FUNCTION_FAILED, or an
//        XOVERLAPPED completed at once with that error (the call returns ERROR_IO_PENDING).
// NO-OP: contexts / properties, presence subscriptions, notification popups, the Guide UIs
//        (XShowSigninUI succeeds: the user is already signed in; the others report
//        ERROR_FUNCTION_FAILED because nothing is shown).
#include <xonline.h>
#include <string.h>
#include <stdio.h>

#include "sk8pc/stub.h"

#if defined(_MSC_VER) || defined(__clang__)
    #pragma comment(lib, "advapi32.lib")     // GetUserNameA
#endif

namespace {

const DWORD kLocalUser = 0;
const XUID kLocalPlayerXuid = 0xE000000000000001ull;     // the PC's one local profile

struct LocalProfile
{
    bool init;
    char name[XUSER_NAME_SIZE];
    XUID xuid;
};

LocalProfile gProfile = { false, { 0 }, 0 };

const LocalProfile& Profile()
{
    if (!gProfile.init)
    {
        char raw[256] = { 0 };
        DWORD n = GetEnvironmentVariableA("SK8_GAMERTAG", raw, sizeof(raw));
        if (n == 0 || n >= sizeof(raw))
        {
            DWORD len = sizeof(raw);
            if (!GetUserNameA(raw, &len))
                raw[0] = '\0';
        }
        // gamertags: up to 15 characters, letters, digits and spaces
        int out = 0;
        for (const char* p = raw; *p && out < XUSER_MAX_NAME_LENGTH; ++p)
        {
            char c = *p;
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ')
                gProfile.name[out++] = c;
        }
        gProfile.name[out] = '\0';
        if (out == 0)
            strcpy(gProfile.name, "Player");

        // One fixed offline XUID (0xE000... = IsOfflineXUID) for the local player, whatever the
        // gamertag: every save in the saves folder belongs to "the local player" and loads under a
        // renamed Windows account or another SK8_GAMERTAG (user decision 2026-11-21).  The gamertag
        // is the display name only.  Builds before then derived it from the name (FNV-1a of the
        // gamertag | 1 in the low 32 bits); saves stamped with such an XUID are accepted by
        // XContentGetCreator (xcontent.cpp).
        gProfile.xuid = kLocalPlayerXuid;
        gProfile.init = true;
    }
    return gProfile;
}

bool IsLocalUser(DWORD dwUserIndex)
{
    return dwUserIndex == kLocalUser || dwUserIndex == XUSER_INDEX_ANY || dwUserIndex == XUSER_INDEX_FOCUS;
}

// Completes an overlapped operation at once.  Returns what the call returns: ERROR_IO_PENDING.
DWORD Complete(PXOVERLAPPED pOverlapped, DWORD result, DWORD bytes, DWORD extendedError)
{
    pOverlapped->InternalHigh = bytes;
    pOverlapped->dwExtendedError = extendedError;
    pOverlapped->InternalLow = result;
    if (pOverlapped->hEvent)
        SetEvent(pOverlapped->hEvent);
    if (pOverlapped->pCompletionRoutine)
        pOverlapped->pCompletionRoutine(result, bytes, pOverlapped);
    return ERROR_IO_PENDING;
}

// A LIVE service that does not exist on PC.
DWORD LiveFailure(PXOVERLAPPED pOverlapped)
{
    if (pOverlapped)
        return Complete(pOverlapped, ERROR_FUNCTION_FAILED, 0, (DWORD)XONLINE_E_USER_NOT_LOGGED_ON);
    return ERROR_FUNCTION_FAILED;
}

DWORD Success(PXOVERLAPPED pOverlapped)
{
    if (pOverlapped)
        return Complete(pOverlapped, ERROR_SUCCESS, 0, 0);
    return ERROR_SUCCESS;
}

// Enumerator and listener handles are real (unsignalled) event handles so CloseHandle works.
HANDLE NewHandle()
{
    return CreateEventA(NULL, TRUE, FALSE, NULL);
}

} // namespace

extern "C" {

// ------------------------------------------------------------------------------------------
// Language
// ------------------------------------------------------------------------------------------
DWORD WINAPI XGetLanguage(VOID)
{
    switch (PRIMARYLANGID(GetUserDefaultUILanguage()))
    {
        case LANG_JAPANESE:     return XC_LANGUAGE_JAPANESE;
        case LANG_GERMAN:       return XC_LANGUAGE_GERMAN;
        case LANG_FRENCH:       return XC_LANGUAGE_FRENCH;
        case LANG_SPANISH:      return XC_LANGUAGE_SPANISH;
        case LANG_ITALIAN:      return XC_LANGUAGE_ITALIAN;
        case LANG_KOREAN:       return XC_LANGUAGE_KOREAN;
        case LANG_PORTUGUESE:   return XC_LANGUAGE_PORTUGUESE;
        case LANG_POLISH:       return XC_LANGUAGE_POLISH;
        case LANG_RUSSIAN:      return XC_LANGUAGE_RUSSIAN;
        case LANG_CHINESE:
            return SUBLANGID(GetUserDefaultUILanguage()) == SUBLANG_CHINESE_SIMPLIFIED
                       ? XC_LANGUAGE_SCHINESE : XC_LANGUAGE_TCHINESE;
        default:                return XC_LANGUAGE_ENGLISH;
    }
}

DWORD WINAPI XGetLocale(VOID)
{
    // XC_LOCALE_* of <xconfig.h> for the common Windows regions; United States otherwise.
    switch (PRIMARYLANGID(GetUserDefaultLangID()))
    {
        case LANG_FRENCH:   return 12;  // XC_LOCALE_FRANCE
        case LANG_GERMAN:   return 13;  // XC_LOCALE_GERMANY
        case LANG_JAPANESE: return 20;  // XC_LOCALE_JAPAN
        case LANG_ENGLISH:
            return SUBLANGID(GetUserDefaultLangID()) == SUBLANG_ENGLISH_UK ? 35 : 36;  // GB : US
        default:            return 36;  // XC_LOCALE_UNITED_STATES
    }
}

// ------------------------------------------------------------------------------------------
// Overlapped I/O, enumeration
// ------------------------------------------------------------------------------------------
DWORD WINAPI XGetOverlappedResult(PXOVERLAPPED pOverlapped, LPDWORD pdwResult, BOOL /*bWait*/)
{
    if (!pOverlapped)
        return ERROR_INVALID_PARAMETER;
    if (pOverlapped->InternalLow == ERROR_IO_PENDING)
        return ERROR_IO_INCOMPLETE;     // never happens: every operation completes at once
    if (pdwResult)
        *pdwResult = (DWORD)pOverlapped->InternalHigh;
    return (DWORD)pOverlapped->InternalLow;
}

DWORD WINAPI XGetOverlappedExtendedError(PXOVERLAPPED pOverlapped)
{
    if (!pOverlapped)
        return (DWORD)GetLastError();
    if (pOverlapped->InternalLow == ERROR_SUCCESS)
        return ERROR_SUCCESS;
    return pOverlapped->dwExtendedError ? pOverlapped->dwExtendedError
                                        : HRESULT_FROM_WIN32((DWORD)pOverlapped->InternalLow);
}

DWORD WINAPI XCancelOverlapped(PXOVERLAPPED /*pOverlapped*/)
{
    return ERROR_SUCCESS;
}

DWORD WINAPI XEnumerate(HANDLE hEnum, PVOID pvBuffer, DWORD cbBuffer,
                        PDWORD pcItemsReturned, PXOVERLAPPED pOverlapped)
{
    // Save-game packages (XContentCreateEnumerator, save lane: xcontent.cpp).
    DWORD contentResult;
    if (Sk8XContentEnumerate(hEnum, pvBuffer, cbBuffer, pcItemsReturned, pOverlapped, &contentResult))
        return contentResult;
    // Every other enumerator of this layer is empty.
    if (pcItemsReturned)
        *pcItemsReturned = 0;
    if (pOverlapped)
        return Complete(pOverlapped, ERROR_NO_MORE_FILES, 0, HRESULT_FROM_WIN32(ERROR_NO_MORE_FILES));
    return ERROR_NO_MORE_FILES;
}

// ------------------------------------------------------------------------------------------
// Users
// ------------------------------------------------------------------------------------------
DWORD WINAPI XUserGetXUID(DWORD dwUserIndex, PXUID pxuid)
{
    if (!pxuid)
        return ERROR_INVALID_PARAMETER;
    if (dwUserIndex != kLocalUser)
    {
        *pxuid = INVALID_XUID;
        return ERROR_NO_SUCH_USER;
    }
    *pxuid = Profile().xuid;
    return ERROR_SUCCESS;
}

DWORD WINAPI XUserGetName(DWORD dwUserIndex, LPSTR szUserName, DWORD cchUserName)
{
    if (!szUserName || cchUserName == 0)
        return ERROR_INVALID_PARAMETER;
    if (dwUserIndex != kLocalUser)
    {
        szUserName[0] = '\0';
        return ERROR_NO_SUCH_USER;
    }
    strncpy(szUserName, Profile().name, cchUserName - 1);
    szUserName[cchUserName - 1] = '\0';
    return ERROR_SUCCESS;
}

XUSER_SIGNIN_STATE WINAPI XUserGetSigninState(DWORD dwUserIndex)
{
    return dwUserIndex == kLocalUser ? eXUserSigninState_SignedInLocally : eXUserSigninState_NotSignedIn;
}

FLOAT WINAPI XUserGetReputationStars(FLOAT fGamerRating)
{
    return fGamerRating / 20.0f;
}

DWORD WINAPI XUserGetSigninInfo(DWORD dwUserIndex, DWORD dwFlags, PXUSER_SIGNIN_INFO pSigninInfo)
{
    if (!pSigninInfo)
        return ERROR_INVALID_PARAMETER;
    memset(pSigninInfo, 0, sizeof(*pSigninInfo));
    if (dwUserIndex != kLocalUser)
        return ERROR_NO_SUCH_USER;
    const LocalProfile& profile = Profile();
    // a local profile has no online XUID
    pSigninInfo->xuid = (dwFlags & XUSER_GET_SIGNIN_INFO_ONLINE_XUID_ONLY) ? INVALID_XUID : profile.xuid;
    pSigninInfo->dwInfoFlags = 0;   // not LIVE enabled, not a guest
    pSigninInfo->UserSigninState = eXUserSigninState_SignedInLocally;
    pSigninInfo->dwSponsorUserIndex = XUSER_INDEX_NONE;
    strncpy(pSigninInfo->szUserName, profile.name, XUSER_NAME_SIZE - 1);
    return ERROR_SUCCESS;
}

DWORD WINAPI XUserAreUsersFriends(DWORD /*dwUserIndex*/, PXUID /*pXuids*/, DWORD dwXuidCount,
                                  PBOOL pfResult, PXOVERLAPPED pOverlapped)
{
    // No friends list without LIVE.
    if (pfResult)
        *pfResult = FALSE;
    (void)dwXuidCount;
    return Success(pOverlapped);
}

DWORD WINAPI XUserCheckPrivilege(DWORD dwUserIndex, XPRIVILEGE_TYPE /*PrivilegeType*/, PBOOL pfResult)
{
    if (!pfResult)
        return ERROR_INVALID_PARAMETER;
    if (!IsLocalUser(dwUserIndex))
    {
        *pfResult = FALSE;
        return ERROR_NO_SUCH_USER;
    }
    *pfResult = TRUE;
    return ERROR_SUCCESS;
}

DWORD WINAPI XUserMuteListQuery(DWORD /*dwUserIndex*/, XUID /*XuidRemoteTalker*/, BOOL* pfOnMuteList)
{
    if (pfOnMuteList)
        *pfOnMuteList = FALSE;
    return ERROR_SUCCESS;
}

// Contexts and properties: Xbox LIVE presence / matchmaking data; nothing reads them on PC.
DWORD WINAPI XUserGetContext(DWORD, XUSER_CONTEXT* pContext, PXOVERLAPPED pOverlapped)
{
    if (pContext)
        pContext->dwValue = 0;
    return Success(pOverlapped);
}

VOID WINAPI XUserSetContext(DWORD, DWORD, DWORD) {}

DWORD WINAPI XUserSetContextEx(DWORD, DWORD, DWORD, PXOVERLAPPED pOverlapped)
{
    return Success(pOverlapped);
}

DWORD WINAPI XUserGetProperty(DWORD, DWORD* pcbActual, XUSER_PROPERTY* pProperty, PXOVERLAPPED pOverlapped)
{
    if (pcbActual)
        *pcbActual = 0;
    if (pProperty)
        pProperty->value.type = XUSER_DATA_TYPE_NULL;
    return LiveFailure(pOverlapped);
}

VOID WINAPI XUserSetProperty(DWORD, DWORD, DWORD, CONST VOID*) {}

DWORD WINAPI XUserSetPropertyEx(DWORD, DWORD, DWORD, CONST VOID*, PXOVERLAPPED pOverlapped)
{
    return Success(pOverlapped);
}

// ------------------------------------------------------------------------------------------
// Achievements (local profile)
// ------------------------------------------------------------------------------------------
DWORD WINAPI XUserWriteAchievements(DWORD dwNumAchievements, CONST XUSER_ACHIEVEMENT* pAchievements,
                                    PXOVERLAPPED pOverlapped)
{
    SK8_STUB_MSG("achievements are accepted for the local profile but not stored yet");
    for (DWORD i = 0; pAchievements && i < dwNumAchievements; ++i)
    {
        char line[96];
        _snprintf(line, sizeof(line), "[sk8 xonline] achievement %u for user %u\n",
                  (unsigned)pAchievements[i].dwAchievementId, (unsigned)pAchievements[i].dwUserIndex);
        line[sizeof(line) - 1] = '\0';
        OutputDebugStringA(line);
    }
    return Success(pOverlapped);
}

DWORD WINAPI XUserCreateAchievementEnumerator(DWORD, DWORD dwUserIndex, XUID, DWORD, DWORD,
                                              DWORD cItem, PDWORD pcbBuffer, PHANDLE ph)
{
    if (!pcbBuffer || !ph)
        return ERROR_INVALID_PARAMETER;
    if (dwUserIndex != kLocalUser)
        return ERROR_NO_SUCH_USER;
    *pcbBuffer = cItem * (DWORD)XACHIEVEMENT_SIZE_FULL;
    *ph = NewHandle();
    return *ph ? ERROR_SUCCESS : ERROR_NOT_ENOUGH_MEMORY;
}

DWORD WINAPI XUserReadAchievementPicture(DWORD, DWORD, DWORD, PBYTE, DWORD, DWORD, PXOVERLAPPED pOverlapped)
{
    return LiveFailure(pOverlapped);
}

// ------------------------------------------------------------------------------------------
// Guide UI
// ------------------------------------------------------------------------------------------
DWORD WINAPI XShowSigninUI(DWORD, DWORD)
{
    return ERROR_SUCCESS;       // the local profile is always signed in
}

#define SK8_NO_GUIDE() do { SK8_STUB_MSG("no Xbox Guide on PC"); return ERROR_FUNCTION_FAILED; } while (0)

// Guide custom actions: registering and setting them succeeds (nothing shows them); no gamer
// card is open and no action is ever pressed.
VOID WINAPI XCustomSetAction(DWORD, LPCWSTR, DWORD) {}
VOID WINAPI XCustomRegisterDynamicActions(VOID) {}
VOID WINAPI XCustomUnregisterDynamicActions(VOID) {}
BOOL WINAPI XCustomGetCurrentGamercard(DWORD *, XUID *) { return FALSE; }
DWORD WINAPI XCustomSetDynamicActions(DWORD, XUID, CONST XCUSTOMACTION *, WORD) { return ERROR_SUCCESS; }
BOOL WINAPI XCustomGetLastActionPress(DWORD *, DWORD *, XUID *) { return FALSE; }
BOOL WINAPI XCustomGetLastActionPressEx(DWORD *, DWORD *, XUID *, BYTE *, WORD *) { return FALSE; }
DWORD WINAPI XShowFriendsUI(DWORD) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowPlayersUI(DWORD) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowMessagesUI(DWORD) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowMessageComposeUI(DWORD, CONST XUID*, DWORD, LPCWSTR) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowGameInviteUI(DWORD, CONST XUID*, DWORD, LPCWSTR) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowFriendRequestUI(DWORD, XUID) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowGamerCardUI(DWORD, XUID) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowAchievementsUI(DWORD) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowMarketplaceUI(DWORD, DWORD, ULONGLONG, DWORD) { SK8_NO_GUIDE(); }
DWORD WINAPI XShowPlayerReviewUI(DWORD, XUID) { SK8_NO_GUIDE(); }
#undef SK8_NO_GUIDE

// ------------------------------------------------------------------------------------------
// Notifications
// ------------------------------------------------------------------------------------------
HANDLE WINAPI XNotifyCreateListener(ULONGLONG /*qwAreas*/)
{
    return NewHandle();     // never signalled: no system notification is ever delivered
}

BOOL WINAPI XNotifyGetNext(HANDLE, DWORD, PDWORD pdwId, PULONG_PTR pParam)
{
    if (pdwId)
        *pdwId = 0;
    if (pParam)
        *pParam = 0;
    return FALSE;
}

VOID WINAPI XNotifyPositionUI(DWORD) {}

DWORD WINAPI XNotifyDelayUI(ULONG)
{
    return ERROR_SUCCESS;
}

// ------------------------------------------------------------------------------------------
// Xbox LIVE services: not available
// ------------------------------------------------------------------------------------------
DWORD WINAPI XOnlineStartup(void) { return ERROR_SUCCESS; }
DWORD WINAPI XOnlineCleanup(void) { return ERROR_SUCCESS; }

XONLINE_NAT_TYPE WINAPI XOnlineGetNatType(void)
{
    return Sk8NetworkEnabled() ? XONLINE_NAT_MODERATE : XONLINE_NAT_STRICT;
}

DWORD WINAPI XOnlineGetServiceInfo(DWORD, PXONLINE_SERVICE_INFO pServiceInfo)
{
    if (pServiceInfo)
        memset(pServiceInfo, 0, sizeof(*pServiceInfo));
    return ERROR_FUNCTION_FAILED;
}

DWORD WINAPI XTitleServerCreateEnumerator(LPCSTR, DWORD, PDWORD pcbBuffer, PHANDLE phEnum)
{
    if (pcbBuffer)
        *pcbBuffer = 0;
    if (phEnum)
        *phEnum = INVALID_HANDLE_VALUE;
    return ERROR_FUNCTION_FAILED;
}

DWORD WINAPI XFriendsCreateEnumerator(DWORD, DWORD, DWORD, DWORD* pcbBuffer, HANDLE* ph)
{
    if (pcbBuffer)
        *pcbBuffer = 0;
    if (ph)
        *ph = INVALID_HANDLE_VALUE;
    return ERROR_FUNCTION_FAILED;
}

DWORD WINAPI XPresenceInitialize(DWORD) { return ERROR_SUCCESS; }
DWORD WINAPI XPresenceSubscribe(DWORD, DWORD, const XUID*) { return ERROR_SUCCESS; }
DWORD WINAPI XPresenceUnsubscribe(DWORD, DWORD, const XUID*) { return ERROR_SUCCESS; }

DWORD WINAPI XPresenceCreateEnumerator(DWORD, DWORD, const XUID*, DWORD, DWORD, DWORD* pcbBuffer, HANDLE* ph)
{
    if (pcbBuffer)
        *pcbBuffer = 0;
    if (ph)
        *ph = INVALID_HANDLE_VALUE;
    return ERROR_FUNCTION_FAILED;
}

DWORD WINAPI _XAccountGetUserInfo(DWORD, DWORD, GET_USER_INFO_RESPONSE*, XOVERLAPPED* pXOverlapped)
{
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XStringVerify(DWORD, const CHAR*, DWORD, const STRING_DATA*, DWORD, STRING_VERIFY_RESPONSE*,
                           XOVERLAPPED* pXOverlapped)
{
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XInviteGetAcceptedInfo(DWORD, XINVITE_INFO* pInfo)
{
    if (pInfo)
        memset(pInfo, 0, sizeof(*pInfo));
    return ERROR_FUNCTION_FAILED;
}

DWORD WINAPI XInviteSend(DWORD, DWORD, const XUID*, const WCHAR*, XOVERLAPPED* pXOverlapped)
{
    return LiveFailure(pXOverlapped);
}

// Sessions
DWORD WINAPI XSessionCreate(DWORD, DWORD, DWORD, DWORD, ULONGLONG* pqwSessionNonce, PXSESSION_INFO pSessionInfo,
                            PXOVERLAPPED pXOverlapped, HANDLE* ph)
{
    if (pqwSessionNonce)
        *pqwSessionNonce = 0;
    if (pSessionInfo)
        memset(pSessionInfo, 0, sizeof(*pSessionInfo));
    if (ph)
        *ph = NewHandle();      // closed by the caller with CloseHandle / XSessionDelete
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XSessionDelete(HANDLE, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionStart(HANDLE, DWORD, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionEnd(HANDLE, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionModify(HANDLE, DWORD, DWORD, DWORD, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionJoinLocal(HANDLE, DWORD, const DWORD*, const BOOL*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionJoinRemote(HANDLE, DWORD, const XUID*, const BOOL*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionLeaveLocal(HANDLE, DWORD, const DWORD*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionLeaveRemote(HANDLE, DWORD, const XUID*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionGetDetails(HANDLE, DWORD*, XSESSION_LOCAL_DETAILS*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }
DWORD WINAPI XSessionMigrateHost(HANDLE, DWORD, XSESSION_INFO*, PXOVERLAPPED pXOverlapped) { return LiveFailure(pXOverlapped); }

DWORD WINAPI XSessionSearch(DWORD, DWORD, DWORD, WORD, WORD, PXUSER_PROPERTY, PXUSER_CONTEXT,
                            DWORD* pcbResultsBuffer, PXSESSION_SEARCHRESULT_HEADER pSearchResults,
                            PXOVERLAPPED pXOverlapped)
{
    if (pSearchResults && pcbResultsBuffer && *pcbResultsBuffer >= sizeof(*pSearchResults))
        memset(pSearchResults, 0, sizeof(*pSearchResults));
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XSessionSearchByID(XNKID, DWORD, DWORD* pcbResultsBuffer, PXSESSION_SEARCHRESULT_HEADER pSearchResults,
                                PXOVERLAPPED pXOverlapped)
{
    if (pSearchResults && pcbResultsBuffer && *pcbResultsBuffer >= sizeof(*pSearchResults))
        memset(pSearchResults, 0, sizeof(*pSearchResults));
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XSessionArbitrationRegister(HANDLE, DWORD, ULONGLONG, DWORD* pcbResultsBuffer,
                                         PXSESSION_REGISTRATION_RESULTS pRegistrationResults,
                                         PXOVERLAPPED pXOverlapped)
{
    if (pRegistrationResults && pcbResultsBuffer && *pcbResultsBuffer >= sizeof(*pRegistrationResults))
        memset(pRegistrationResults, 0, sizeof(*pRegistrationResults));
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XSessionWriteStats(HANDLE, XUID, DWORD, CONST XSESSION_VIEW_PROPERTIES*, XOVERLAPPED* pXOverlapped)
{
    return LiveFailure(pXOverlapped);
}

DWORD WINAPI XSessionFlushStats(HANDLE, XOVERLAPPED* pXOverlapped)
{
    return LiveFailure(pXOverlapped);
}

} // extern "C"
