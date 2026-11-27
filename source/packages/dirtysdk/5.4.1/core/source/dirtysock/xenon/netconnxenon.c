// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 NetConn: starts XNet, XOnline and DirtySock, brings up the Xbox Live connection (ISP
/// status, service info and the security gateway, logged-on users and their account info, friends
/// lists, QoS) and answers the NetConnStatus/NetConnControl selectors.

#include <xtl.h>
#include <xonline.h>
#include <stdlib.h>
#include <string.h>

#include "dirtyaddr.h"
#include "dirtydefs.h"
#include "dirtyerr.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "netconn.h"
#include "platform/platform.h"

/*** Defines **********************************************************************************/

#define NETCONN_MEMID                   ('ncon')        //!< memory module id of the module allocations

//! maximum number of Microsoft services
#define NETCONN_MAXSERVICES             (4)

//! maximum number of local users
#define NETCONN_MAXUSERS                (4)

//! title server service id
#define NETCONN_TITLESERVER_SERVICEID   (0x45410805)

// locality codes ('locl'), as the DirtySDK's lobbylang.h defines them: two-letter language and
// country codes, the language in lower case and the country in upper case
#define LOBBYAPI_LOCALITY_UNKNOWN       ('zzZZ')
#define LOBBYAPI_LANGUAGE_UNKNOWN       ('zz')
#define LOBBYAPI_COUNTRY_UNKNOWN        ('ZZ')

/*** Macros ***********************************************************************************/

// The XDK declares XOnlineStartup() without a parameter list: unspecified arguments in C, where
// this module passes NULL (the binary loads r3 with 0); C++ reads it as taking none.
#ifdef __cplusplus
#define XOnlineStartup(pParams) XOnlineStartup()
#endif

//! toupper replacement
#define LOBBYAPI_LocalizerTokenToUpper(uCharToModify)                                       \
    ((((unsigned char)(uCharToModify) >= 'a') && ((unsigned char)(uCharToModify) <= 'z')) ? \
            (((unsigned char)(uCharToModify)) & (~32)) :                                    \
            (uCharToModify))

//! tolower replacement
#define LOBBYAPI_LocalizerTokenToLower(uCharToModify)                                       \
    ((((unsigned char)(uCharToModify) >= 'A') && ((unsigned char)(uCharToModify) <= 'Z')) ? \
            (((unsigned char)(uCharToModify)) | (32)) :                                     \
            (uCharToModify))

//! uppercase both characters of a two-character code
#define LOBBYAPI_LocalizerTokenShortToUpper(uShort)                                         \
    ((unsigned short)(((LOBBYAPI_LocalizerTokenToUpper(((uShort) >> 8) & 0xFF)) << 8) +    \
                       (LOBBYAPI_LocalizerTokenToUpper((uShort) & 0xFF))))

//! lowercase both characters of a two-character code
#define LOBBYAPI_LocalizerTokenShortToLower(uShort)                                         \
    ((unsigned short)(((LOBBYAPI_LocalizerTokenToLower(((uShort) >> 8) & 0xFF)) << 8) +    \
                       (LOBBYAPI_LocalizerTokenToLower((uShort) & 0xFF))))

//! create a localizer token from shorts representing country and language
#define LOBBYAPI_LocalizerTokenCreate(uLanguage, uCountry)  \
    (((LOBBYAPI_LocalizerTokenShortToLower(uLanguage)) << 16) + (LOBBYAPI_LocalizerTokenShortToUpper(uCountry)))

/*** Type Definitions *************************************************************************/

/// State of the account info query (_XAccountGetUserInfo) of one local user.
typedef enum NetConnUserInfoStateE
{
    ST_USERINFO_ERROR = -1,
    ST_USERINFO_IDLE = 0,
    ST_USERINFO_START = 1,
    ST_USERINFO_PROCESS = 2,
    ST_USERINFO_DONE = 3,
} NetConnUserInfoStateE;

/// One local user (controller index) signed in to Xbox Live: gamertag, XUID and account info.
typedef struct NetConnUserT
{
    char strGamertag[16];
    unsigned __int64 Xuid;
    NetConnUserInfoStateE eInfoState;
    GET_USER_INFO_RESPONSE *pUserInfo;
} NetConnUserT;

/// Friends lists of the local users (XFriendsCreateEnumerator/XEnumerate results), with a version
/// number that changes whenever one of them does.
typedef struct NetConnFriendsT
{
    XONLINE_FRIEND aFriends[4][100];
    unsigned int uNbFriends[4];
    unsigned int uVersion;
} NetConnFriendsT;

/// Module state (allocated by NetConnStartup): Xbox Live services and users, the notification
/// listener, XNet address and system link key, connection state and status code, QoS results, the
/// security gateway address map and the friends lists.
typedef struct NetConnRefT
{
    int iMemGroup;
    int iNetActiv;
    int iNetEstab;
    int iXbMemUnitState;
    int iXbMemUnitUpdate;
    XONLINE_SERVICE_INFO aServiceInfo[4];
    unsigned int uNumServices;
    NetConnUserT aUsers[4];
    unsigned int uNumUsers;
    XOVERLAPPED XOverlapped;
    XOVERLAPPED XFriendOverlapped;
    void *hListener;
    XNQOS *pXnQos;
    XNADDR XnAddr;
    XNKID XnKid;
    XNKEY XnKey;
    enum
    {
        ST_IDLE = 0,
        ST_STAR = 1,
        ST_CONN = 2,
        ST_GATE = 3,
        ST_INFO = 4,
    } eState;
    int iNetStatus;
    unsigned int uConnStatus;
    unsigned int uHostAddress;
    int iUpBitsPerSec;
    int iDnBitsPerSec;
    int iMedRttTime;
    int iNumInvitesPending;
    SocketAddrMapT SocketMap[2];
    unsigned char bSyslink;
    unsigned char bSyskey;
    unsigned char bUseGateway;
    unsigned char bIspConnected;
    unsigned char bXblConnected;
    unsigned char bSGConnected;
    unsigned char bGotMsgErr;
    unsigned char bInitiateQos;
    unsigned char bUserInfoQuery;
    unsigned char bFriendsListUpToDate[4];
    NetConnFriendsT friends;
    void *friendEnumerator;
    unsigned long uFriendEnumerateIndex;
    int uFriendEnumRate;
    unsigned int uFriendEnumLast;
    unsigned int uThreadId;
} NetConnRefT;

// C gives the enumerators of the state enum above file scope; C++ scopes them inside NetConnRefT.
#ifdef __cplusplus
#define ST_IDLE NetConnRefT::ST_IDLE
#define ST_STAR NetConnRefT::ST_STAR
#define ST_CONN NetConnRefT::ST_CONN
#define ST_GATE NetConnRefT::ST_GATE
#define ST_INFO NetConnRefT::ST_INFO
#endif

/*** Variables ********************************************************************************/

//! mapping table to map Xenon language defines to DirtySock encodings
static unsigned short _NetConn_XnLanguageMap[9][2] =
{
    { XC_LANGUAGE_ENGLISH,    'en' },
    { XC_LANGUAGE_JAPANESE,   'ja' },
    { XC_LANGUAGE_GERMAN,     'de' },
    { XC_LANGUAGE_FRENCH,     'fr' },
    { XC_LANGUAGE_SPANISH,    'es' },
    { XC_LANGUAGE_ITALIAN,    'it' },
    { XC_LANGUAGE_KOREAN,     'ko' },
    { XC_LANGUAGE_TCHINESE,   'zh' },
    { XC_LANGUAGE_PORTUGUESE, 'pt' }
};

//! mapping table to map Xenon country definitions to DirtySock encodings (108 countries in a
//! 110-entry table: the last two entries are zero)
static unsigned short _NetConn_XnCountryMap[110][2] =
{
    { XONLINE_COUNTRY_UNITED_ARAB_EMIRATES, 'AE' },
    { XONLINE_COUNTRY_ALBANIA,              'AL' },
    { XONLINE_COUNTRY_ARMENIA,              'AM' },
    { XONLINE_COUNTRY_ARGENTINA,            'AR' },
    { XONLINE_COUNTRY_AUSTRIA,              'AT' },
    { XONLINE_COUNTRY_AUSTRALIA,            'AU' },
    { XONLINE_COUNTRY_AZERBAIJAN,           'AZ' },
    { XONLINE_COUNTRY_BELGIUM,              'BE' },
    { XONLINE_COUNTRY_BULGARIA,             'BG' },
    { XONLINE_COUNTRY_BAHRAIN,              'BH' },
    { XONLINE_COUNTRY_BRUNEI_DARUSSALAM,    'BN' },
    { XONLINE_COUNTRY_BOLIVIA,              'BO' },
    { XONLINE_COUNTRY_BRAZIL,               'BR' },
    { XONLINE_COUNTRY_BELARUS,              'BY' },
    { XONLINE_COUNTRY_BELIZE,               'BZ' },
    { XONLINE_COUNTRY_CANADA,               'CA' },
    { XONLINE_COUNTRY_SWITZERLAND,          'CH' },
    { XONLINE_COUNTRY_CHILE,                'CL' },
    { XONLINE_COUNTRY_CHINA,                'CN' },
    { XONLINE_COUNTRY_COLOMBIA,             'CO' },
    { XONLINE_COUNTRY_COSTA_RICA,           'CR' },
    { XONLINE_COUNTRY_CZECH_REPUBLIC,       'CZ' },
    { XONLINE_COUNTRY_GERMANY,              'DE' },
    { XONLINE_COUNTRY_DENMARK,              'DK' },
    { XONLINE_COUNTRY_DOMINICAN_REPUBLIC,   'DO' },
    { XONLINE_COUNTRY_ALGERIA,              'DZ' },
    { XONLINE_COUNTRY_ECUADOR,              'EC' },
    { XONLINE_COUNTRY_ESTONIA,              'EE' },
    { XONLINE_COUNTRY_EGYPT,                'EG' },
    { XONLINE_COUNTRY_SPAIN,                'ES' },
    { XONLINE_COUNTRY_FINLAND,              'FI' },
    { XONLINE_COUNTRY_FAROE_ISLANDS,        'FO' },
    { XONLINE_COUNTRY_FRANCE,               'FR' },
    { XONLINE_COUNTRY_GREAT_BRITAIN,        'GB' },
    { XONLINE_COUNTRY_GEORGIA,              'GE' },
    { XONLINE_COUNTRY_GREECE,               'GR' },
    { XONLINE_COUNTRY_GUATEMALA,            'GT' },
    { XONLINE_COUNTRY_HONG_KONG,            'HK' },
    { XONLINE_COUNTRY_HONDURAS,             'HN' },
    { XONLINE_COUNTRY_CROATIA,              'HR' },
    { XONLINE_COUNTRY_HUNGARY,              'HU' },
    { XONLINE_COUNTRY_INDONESIA,            'ID' },
    { XONLINE_COUNTRY_IRELAND,              'IE' },
    { XONLINE_COUNTRY_ISRAEL,               'IL' },
    { XONLINE_COUNTRY_INDIA,                'IN' },
    { XONLINE_COUNTRY_IRAQ,                 'IQ' },
    { XONLINE_COUNTRY_IRAN,                 'IR' },
    { XONLINE_COUNTRY_ICELAND,              'IS' },
    { XONLINE_COUNTRY_ITALY,                'IT' },
    { XONLINE_COUNTRY_JAMAICA,              'JM' },
    { XONLINE_COUNTRY_JORDAN,               'JO' },
    { XONLINE_COUNTRY_JAPAN,                'JP' },
    { XONLINE_COUNTRY_KENYA,                'KE' },
    { XONLINE_COUNTRY_KYRGYZSTAN,           'KG' },
    { XONLINE_COUNTRY_KOREA,                'KR' },
    { XONLINE_COUNTRY_KUWAIT,               'KW' },
    { XONLINE_COUNTRY_KAZAKHSTAN,           'KZ' },
    { XONLINE_COUNTRY_LEBANON,              'LB' },
    { XONLINE_COUNTRY_LIECHTENSTEIN,        'LI' },
    { XONLINE_COUNTRY_LITHUANIA,            'LT' },
    { XONLINE_COUNTRY_LUXEMBOURG,           'LU' },
    { XONLINE_COUNTRY_LATVIA,               'LV' },
    { XONLINE_COUNTRY_LIBYA,                'LY' },
    { XONLINE_COUNTRY_MOROCCO,              'MA' },
    { XONLINE_COUNTRY_MONACO,               'MC' },
    { XONLINE_COUNTRY_MACEDONIA,            'MK' },
    { XONLINE_COUNTRY_MONGOLIA,             'MN' },
    { XONLINE_COUNTRY_MACAU,                'MO' },
    { XONLINE_COUNTRY_MALDIVES,             'MV' },
    { XONLINE_COUNTRY_MEXICO,               'MX' },
    { XONLINE_COUNTRY_MALAYSIA,             'MY' },
    { XONLINE_COUNTRY_NICARAGUA,            'NI' },
    { XONLINE_COUNTRY_NETHERLANDS,          'NL' },
    { XONLINE_COUNTRY_NORWAY,               'NO' },
    { XONLINE_COUNTRY_NEW_ZEALAND,          'NZ' },
    { XONLINE_COUNTRY_OMAN,                 'OM' },
    { XONLINE_COUNTRY_PANAMA,               'PA' },
    { XONLINE_COUNTRY_PERU,                 'PE' },
    { XONLINE_COUNTRY_PHILIPPINES,          'PH' },
    { XONLINE_COUNTRY_PAKISTAN,             'PK' },
    { XONLINE_COUNTRY_POLAND,               'PL' },
    { XONLINE_COUNTRY_PUERTO_RICO,          'PR' },
    { XONLINE_COUNTRY_PORTUGAL,             'PT' },
    { XONLINE_COUNTRY_PARAGUAY,             'PY' },
    { XONLINE_COUNTRY_QATAR,                'QA' },
    { XONLINE_COUNTRY_ROMANIA,              'RO' },
    { XONLINE_COUNTRY_RUSSIAN_FEDERATION,   'RU' },
    { XONLINE_COUNTRY_SAUDI_ARABIA,         'SA' },
    { XONLINE_COUNTRY_SWEDEN,               'SE' },
    { XONLINE_COUNTRY_SINGAPORE,            'SG' },
    { XONLINE_COUNTRY_SLOVENIA,             'SI' },
    { XONLINE_COUNTRY_SLOVAK_REPUBLIC,      'SK' },
    { XONLINE_COUNTRY_EL_SALVADOR,          'SV' },
    { XONLINE_COUNTRY_SYRIA,                'SY' },
    { XONLINE_COUNTRY_THAILAND,             'TH' },
    { XONLINE_COUNTRY_TUNISIA,              'TN' },
    { XONLINE_COUNTRY_TURKEY,               'TR' },
    { XONLINE_COUNTRY_TRINIDAD_AND_TOBAGO,  'TT' },
    { XONLINE_COUNTRY_TAIWAN,               'TW' },
    { XONLINE_COUNTRY_UKRAINE,              'UA' },
    { XONLINE_COUNTRY_UNITED_STATES,        'US' },
    { XONLINE_COUNTRY_URUGUAY,              'UY' },
    { XONLINE_COUNTRY_UZBEKISTAN,           'UZ' },
    { XONLINE_COUNTRY_VENEZUELA,            'VE' },
    { XONLINE_COUNTRY_VIET_NAM,             'VN' },
    { XONLINE_COUNTRY_YEMEN,                'YE' },
    { XONLINE_COUNTRY_SOUTH_AFRICA,         'ZA' },
    { XONLINE_COUNTRY_ZIMBABWE,             'ZW' }
};

//! module state
static NetConnRefT *_NetConn_pRef;

/*** Private Functions ************************************************************************/

/**
  \brief Initialize the Xbox network stack (XNetStartup). In insecure mode security is bypassed
         and the security gateway is not used.
  \param pRef        Module state.
  \param iKeyRegMax  Maximum number of simultaneously registered keys.
  \param bInsecure   TRUE if security should be disabled, else FALSE.
  \return            S_OK on success, E_FAIL on failure.
*/
// 0x83204200
static HRESULT _NetConnXnetInit(NetConnRefT *pRef, int iKeyRegMax, unsigned int bInsecure)
{
    XNetStartupParams XNetParams;
    int iResult;

    // set up XNet parameters
    ZeroMemory(&XNetParams, sizeof(XNetParams));
    XNetParams.cfgSizeOfStruct = sizeof(XNetParams);
    XNetParams.cfgKeyRegMax = iKeyRegMax;
    if (bInsecure == TRUE)
    {
        XNetParams.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
        pRef->bUseGateway = FALSE;
        NetPrintfCode("netconnxenon: starting up in insecure mode\n");
    }

    // start XNet
    if ((iResult = XNetStartup(&XNetParams)) != NO_ERROR)
    {
        NetPrintfCode("netconnxenon: unable to start xnet (err=%s)\n", DirtyErrGetName(iResult));
        return(E_FAIL);
    }

    return(S_OK);
}

/**
  \brief Update the status of the connection to the ISP.
  \param pRef        Module state.
  \param iNetStatus  Current network status as returned by XNetGetTitleXnAddr.
  \return            Four-byte status code ('+isp' when the ISP connection is up).
*/
// 0x832049B0
static unsigned int _NetConnUpdateIspStatus(NetConnRefT *pRef, int iNetStatus)
{
    // if we're system link, all we need is an ethernet cable plugged in
    if ((pRef->bSyslink) && (XNetGetEthernetLinkStatus() != 0))
    {
        pRef->bIspConnected = TRUE;
        return('+isp');
    }

    // check for initial condition
    if (iNetStatus == 0)
    {
        return('~ini');
    }

    // check first for an error condition
    if (iNetStatus & XNET_GET_XNADDR_NONE)
    {
        return('-ini');
    }
    if (iNetStatus & XNET_GET_XNADDR_TROUBLESHOOT)
    {
        return('-trb');
    }

    // is the system interface up and ready yet?
    if (iNetStatus & (XNET_GET_XNADDR_GATEWAY|XNET_GET_XNADDR_DNS))
    {
        pRef->bIspConnected = TRUE;
        return('+isp');
    }

    // check progress (XNET_GET_XNADDR_PENDING is zero: this test is never true)
    if (iNetStatus & XNET_GET_XNADDR_PENDING)
    {
        return('~pnd');
    }
    if (iNetStatus & XNET_GET_XNADDR_ETHERNET)
    {
        return('~eth');
    }
    if (iNetStatus & XNET_GET_XNADDR_DNS)
    {
        return('~dns');
    }
    if (iNetStatus & XNET_GET_XNADDR_STATIC)
    {
        return('~sta');
    }
    if (iNetStatus & XNET_GET_XNADDR_DHCP)
    {
        return('~dhp');
    }
    if (iNetStatus & XNET_GET_XNADDR_PPPOE)
    {
        return('~ppp');
    }

    // unknown status (with the escapes, this compiler builds the constant as '??-?', 0x3f3f2d3f)
    return('-\?\?\?');
}

/**
  \brief Parse a service ID from a string.
  \param pServiceStr  "dev", "prod", or a string-encoded hex 32-bit number.
  \return             Zero=failure, else service ID.
*/
// 0x83205C98
static int _NetConnParseServiceID(const char *pServiceStr)
{
    // map common environments to service IDs
    if ((pServiceStr == NULL) || strstr(pServiceStr, "dev"))
    {
        return(0x45410000);
    }
    if (strstr(pServiceStr, "prod"))
    {
        return(0x45410004);
    }

    // assume it is just a string-encoded hex number
    return(strtol(pServiceStr, NULL, 16));
}

/**
  \brief Get the service info of the services in the service list. When the security gateway
         (service 0) is available, all connections are redirected to it ('xmap') and host name
         lookups are disabled ('xdns').
  \param pRef  Module state.
  \return      Zero=success, negative=the security gateway is not available.
*/
// 0x83205210
static int _NetConnGetServiceInfo(NetConnRefT *pRef)
{
    unsigned int uService;
    HRESULT hResult;

    // get service info
    for (uService = 0; uService < pRef->uNumServices; uService++)
    {
        // ref service
        XONLINE_SERVICE_INFO *pService = &pRef->aServiceInfo[uService];

        // get service info
        if ((hResult = XOnlineGetServiceInfo(pService->dwServiceID, pService)) != S_OK)
        {
            NetPrintfCode("netconnxenon: error %s getting service info for service #%d (id=0x%08x)\n", DirtyErrGetName(hResult), uService, pService->dwServiceID);
        }
        else
        {
            NetPrintfCode("netconnxenon: service 0x%08x is available\n", pService->dwServiceID);
        }
    }

    // special handling for security gateway service
    if (pRef->aServiceInfo[0].serviceIP.s_addr != 0)
    {
        NetPrintfCode("netconnxenon: sg serviceID: 0x%08x\n", pRef->aServiceInfo[0].dwServiceID);
        NetPrintfCode("netconnxenon: sg secureIP: %s\n", SocketInAddrGetText(pRef->aServiceInfo[0].serviceIP.s_addr));

        // set up initial address mapping to redirect all connection attempts to the SG
        memset(pRef->SocketMap, 0, sizeof(pRef->SocketMap));
        pRef->SocketMap[0].uAddr = 0;
        pRef->SocketMap[0].uMask = 0;
        pRef->SocketMap[0].uRemap = pRef->aServiceInfo[0].serviceIP.s_addr;
        SocketControl(NULL, 'xmap', 1, &pRef->SocketMap, NULL);
        SocketControl(NULL, 'xdns', 0x7f000001, NULL, NULL);
        return(0);
    }
    else
    {
        return(-1);
    }
}

/**
  \brief Start an account information query for a user.
  \param pRef   Module state.
  \param pUser  User to get info for.
  \param iUser  Index of the user.
*/
// 0x83204C18
static void _NetConnGetAccountInfoStart(NetConnRefT *pRef, NetConnUserT *pUser, int iUser)
{
    int iUserInfoSize = XAccountGetUserInfoResponseSize();
    int iResult;

    // allocate user info if we haven't yet
    if (pUser->pUserInfo == NULL)
    {
        pUser->pUserInfo = (GET_USER_INFO_RESPONSE *)DirtyMemAlloc(iUserInfoSize, NETCONN_MEMID, pRef->iMemGroup);
        if (pUser->pUserInfo == NULL)
        {
            NetPrintfCode("netconnxenon: could not allocate user info buffer\n");
            pUser->eInfoState = ST_USERINFO_ERROR;
            return;
        }
    }

    // get user info
    memset(&pRef->XOverlapped, 0, sizeof(pRef->XOverlapped));
    memset(pUser->pUserInfo, 0, iUserInfoSize);
    if ((iResult = _XAccountGetUserInfo(iUser, iUserInfoSize, pUser->pUserInfo, &pRef->XOverlapped)) == ERROR_IO_PENDING)
    {
        pUser->eInfoState = ST_USERINFO_PROCESS;
        pRef->bUserInfoQuery = TRUE;
    }
    else
    {
        NetPrintfCode("netconnxenon: _XAccountGetUserInfo() failed for user %d: error=%s\n", iUser,
            DirtyErrGetName(XGetOverlappedExtendedError(&pRef->XOverlapped)));
        DirtyMemFree(pUser->pUserInfo, NETCONN_MEMID, pRef->iMemGroup);
        pUser->pUserInfo = NULL;
        pUser->eInfoState = ST_USERINFO_ERROR;
        pRef->bUserInfoQuery = FALSE;
    }
}

/**
  \brief Update an ongoing account information query; when it completed, print the user info.
  \param pRef   Module state.
  \param pUser  User info is being queried for.
  \param iUser  Index of the user.
*/
// 0x83204DB0
static void _NetConnGetAccountInfoProcess(NetConnRefT *pRef, NetConnUserT *pUser, int iUser)
{
    int iResult;

    // fast check to see if operation has completed
    if (XHasOverlappedIoCompleted(&pRef->XOverlapped) == 0)
    {
        return;
    }
    pRef->bUserInfoQuery = FALSE;

    // get the result
    if ((iResult = XGetOverlappedExtendedError(&pRef->XOverlapped)) == ERROR_SUCCESS)
    {
        NetPrintfCode("netconnxenon: acquired user info for user [%d] %s\n", iUser, pUser->strGamertag);
        NetPrintfCode("   firstName:    %S\n", pUser->pUserInfo->wszFirstName);
        NetPrintfCode("   lastName:     %S\n", pUser->pUserInfo->wszLastName);
        NetPrintfCode("   street1:      %S\n", pUser->pUserInfo->addressInfo.wszStreet1);
        NetPrintfCode("   city:         %S\n", pUser->pUserInfo->addressInfo.wszCity);
        NetPrintfCode("   state:        %S\n", pUser->pUserInfo->addressInfo.wszState);
        NetPrintfCode("   postalCode:   %S\n", pUser->pUserInfo->addressInfo.wszPostalCode);
        NetPrintfCode("   email:        %S\n", pUser->pUserInfo->wszEmail);
        NetPrintfCode("   wLanguageId:  %d\n", pUser->pUserInfo->wLanguageId);
        NetPrintfCode("   bCountryId:   %d\n", pUser->pUserInfo->bCountryId);
        NetPrintfCode("   bParterOptIn: %d\n", pUser->pUserInfo->bParterOptIn);
        NetPrintfCode("   bAge:         %d\n", pUser->pUserInfo->bAge);
        pUser->eInfoState = ST_USERINFO_DONE;
    }
    else
    {
        NetPrintfCode("netconnxenon: _XAccountGetUserInfo() failed: error=%s\n", DirtyErrGetName(iResult));
        DirtyMemFree(pUser->pUserInfo, NETCONN_MEMID, pRef->iMemGroup);
        pUser->pUserInfo = NULL;
        pUser->eInfoState = ST_USERINFO_ERROR;
    }
}

/**
  \brief Get account information if required: start or update the query of the first user that
         needs one (one query at a time).
  \param pRef  Module state.
  \return      TRUE if all account info processing is complete, else FALSE.
*/
// 0x83204B30
static int _NetConnUpdateAccountInfo(NetConnRefT *pRef)
{
    NetConnUserT *pUser;
    int iUser;

    // get user info for all logged in users
    for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
    {
        pUser = &pRef->aUsers[iUser];
        if ((pUser->eInfoState == ST_USERINFO_START) && (pRef->bUserInfoQuery == FALSE))
        {
            _NetConnGetAccountInfoStart(pRef, pUser, iUser);
            break;
        }
        else if (pUser->eInfoState == ST_USERINFO_PROCESS)
        {
            _NetConnGetAccountInfoProcess(pRef, pUser, iUser);
            break;
        }
    }

    // return if we are done or not
    return(iUser == NETCONN_MAXUSERS);
}

/**
  \brief Get the XUID and gamertag of the user at the given index; when either changed, store them
         and mark the user as needing its account info.
  \param pUser  [out] Storage for user info.
  \param iUser  Index of the user to get info for.
*/
// 0x83205088
static void _NetConnGetUserInfo(NetConnUserT *pUser, int iUser)
{
    char strTempGamertag[16];
    XUID Xuid;

    // get XUID and name for given user index
    XUserGetXUID(iUser, &Xuid);
    XUserGetName(iUser, strTempGamertag, sizeof(strTempGamertag));

    // if they haven't changed, skip update
    if ((pUser->Xuid == Xuid) && (strcmp(pUser->strGamertag, strTempGamertag) == 0))
    {
        return;
    }
    NetPrintfCode("netconnxenon: user index %d has changed\n", iUser);

    // save updated xuid and/or gamertag
    pUser->Xuid = Xuid;
    ds_strnzcpy(pUser->strGamertag, strTempGamertag, sizeof(pUser->strGamertag));

    // mark as needing to get account info
    pUser->eInfoState = ST_USERINFO_START;

    // print out xuid and name
    {
        DirtyAddrT DirtyAddr;
        DirtyAddrFromHostAddr(&DirtyAddr, &pUser->Xuid);
        NetPrintfCode("netconnxenon: %s=%s\n", pUser->strGamertag, DirtyAddr.strMachineAddr);
    }
}

/**
  \brief Get the logged-on users: update the users signed in to Xbox Live, clear the others.
  \param pRef  Module state.
*/
// 0x83204FB8
static void _NetConnGetLogonUsers(NetConnRefT *pRef)
{
    int iUser;

    // get user info for all logged in users
    for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
    {
        NetConnUserT *pUser = &pRef->aUsers[iUser];

        if (XUserGetSigninState(iUser) == eXUserSigninState_SignedInToLive)
        {
            _NetConnGetUserInfo(pUser, iUser);
        }
        else
        {
            if (pUser->pUserInfo != NULL)
            {
                DirtyMemFree(pUser->pUserInfo, NETCONN_MEMID, pRef->iMemGroup);
            }
            memset(pUser, 0, sizeof(*pUser));
        }
    }
}

/**
  \brief Update the status of the connection to Xbox Live: with a link, the service info (when the
         security gateway is used) and the logged-on users, the connection is up.
  \param pRef        Module state.
  \param iNetStatus  Current network status as returned by XNetGetTitleXnAddr.
  \return            Four-byte status code ('+xbl' when connected).
*/
// 0x83205180
static unsigned int _NetConnUpdateXblStatus(NetConnRefT *pRef, int iNetStatus)
{
    // check link status - takes ~2-3 milliseconds according to microsoft
    if ((XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) == 0)
    {
        return('-svc');
    }

    // if using the security gateway, get service info
    if (pRef->bUseGateway == TRUE)
    {
        if (_NetConnGetServiceInfo(pRef) < 0)
        {
            return('-svc');
        }
    }

    /* get initial state of logged on users.  we should be able to rely
       on the notification listener for this, but if multiple listeners
       are created only the first listener gets the initial sign-in
       message, and netconn could therefore miss the event */
    _NetConnGetLogonUsers(pRef);

    // mark as connected
    pRef->bXblConnected = TRUE;
    return('+xbl');
}

/**
  \brief Return whether we are connected to Xbox Live or not.
  \param uConnStatus  Current connection status.
  \return             TRUE if connected to Xbox Live, else FALSE.
*/
// 0x832053B8
static unsigned int _NetConnXblConnected(unsigned int uConnStatus)
{
    return((uConnStatus == '+xbl') ? TRUE : FALSE);
}

/**
  \brief Keep the friends lists up to date: mark a user's list out of date on friend notifications
         (or every uFriendEnumRate milliseconds), start the enumeration of one out-of-date list at a
         time and collect its result.
  \param pRef      Module state.
  \param uCurTick  Current millisecond tick counter.
*/
// 0x832053F8
static void _NetConnUpdateFriends(NetConnRefT *pRef, unsigned int uCurTick)
{
    ULONG ulParam;
    int iResult;
    DWORD dwNotify;
    DWORD dwBufferNeeded;
    DWORD dwEnumerationStatus;
    int iIndex;

    // if we're not in the middle of updating already, check for friend notifications
    if (!pRef->friendEnumerator)
    {
        if (XNotifyGetNext(pRef->hListener, XN_FRIENDS_FRIEND_ADDED, &dwNotify, &ulParam) != 0)
        {
            pRef->bFriendsListUpToDate[ulParam] = FALSE;
        }
        else if (XNotifyGetNext(pRef->hListener, XN_FRIENDS_FRIEND_REMOVED, &dwNotify, &ulParam) != 0)
        {
            pRef->bFriendsListUpToDate[ulParam] = FALSE;
            pRef->friends.uNbFriends[ulParam] = 0;
        }
        else if (XNotifyGetNext(pRef->hListener, XN_FRIENDS_PRESENCE_CHANGED, &dwNotify, &ulParam) != 0)
        {
            pRef->bFriendsListUpToDate[ulParam] = FALSE;
        }
        else if (pRef->uFriendEnumRate != 0)
        {
            // refresh all lists periodically
            int iDelay = uCurTick - pRef->uFriendEnumLast;
            if (iDelay > pRef->uFriendEnumRate)
            {
                for (iIndex = 0; iIndex < NETCONN_MAXUSERS; iIndex++)
                {
                    pRef->bFriendsListUpToDate[iIndex] = FALSE;
                }
            }
        }
    }

    // see if we need to create a friends enumerator for one of the signed in users
    for (iIndex = 0; iIndex < NETCONN_MAXUSERS; iIndex++)
    {
        if (!pRef->friendEnumerator && !pRef->bFriendsListUpToDate[iIndex] && (XUserGetSigninState(iIndex) == eXUserSigninState_SignedInToLive))
        {
            pRef->uFriendEnumerateIndex = iIndex;

            iResult = XFriendsCreateEnumerator(iIndex, 0, MAX_FRIENDS, &dwBufferNeeded, &pRef->friendEnumerator);

            if (iResult == ERROR_SUCCESS)
            {
                // iterate the enumerator asynchronously
                memset(&pRef->XFriendOverlapped, 0, sizeof(pRef->XFriendOverlapped));
                dwEnumerationStatus = XEnumerate(pRef->friendEnumerator, pRef->friends.aFriends[iIndex], sizeof(pRef->friends.aFriends[iIndex]), 0, &pRef->XFriendOverlapped);

                if (dwEnumerationStatus != ERROR_IO_PENDING)
                {
                    NetPrintfCode("netconnxenon: XEnumerate() of friends failed (err=%s)\n", DirtyErrGetName(dwEnumerationStatus));
                    CloseHandle(pRef->friendEnumerator);
                    pRef->friendEnumerator = 0;
                    pRef->friends.uVersion++;
                    pRef->bFriendsListUpToDate[iIndex] = TRUE;
                    pRef->friends.uNbFriends[iIndex] = 0;
                    pRef->uFriendEnumLast = uCurTick;
                }
            }
            else
            {
                NetPrintfCode("netconnxenon: XFriendsCreateEnumerator() failed (err=%s)\n", DirtyErrGetName(iResult));
                pRef->friends.uNbFriends[iIndex] = 0;
                pRef->bFriendsListUpToDate[iIndex] = TRUE;
                pRef->friends.uVersion++;
                CloseHandle(pRef->friendEnumerator);
                pRef->friendEnumerator = 0;
                pRef->uFriendEnumLast = uCurTick;
            }
            break;
        }
    }

    // update friends enumeration
    if (pRef->friendEnumerator && XHasOverlappedIoCompleted(&pRef->XFriendOverlapped))
    {
        DWORD dwCount;
        dwEnumerationStatus = XGetOverlappedResult(&pRef->XFriendOverlapped, &dwCount, TRUE);

        if (dwEnumerationStatus == ERROR_SUCCESS)
        {
            pRef->friends.uNbFriends[pRef->uFriendEnumerateIndex] = dwCount;
        }
        else
        {
            // get the real failure code
            dwEnumerationStatus = XGetOverlappedExtendedError(&pRef->XFriendOverlapped);
            if (dwEnumerationStatus != (unsigned)HRESULT_FROM_WIN32(ERROR_NO_MORE_FILES))
            {
                NetPrintfCode("netconnxenon: XGetOverlappedResult() of friends enumeration failed (err=%s)\n", DirtyErrGetName(dwEnumerationStatus));
            }
            pRef->friends.uNbFriends[pRef->uFriendEnumerateIndex] = 0;
        }
        pRef->bFriendsListUpToDate[pRef->uFriendEnumerateIndex] = TRUE;
        CloseHandle(pRef->friendEnumerator);
        pRef->friends.uVersion++;
        pRef->friendEnumerator = 0;
        pRef->uFriendEnumLast = uCurTick;
    }
}

/**
  \brief Update the status of the NetConn module (idle function, also called by NetConnQuery and
         NetConnStatus): XNet status, invite and friends notifications, and the connection state
         machine (ISP, Xbox Live, security gateway, account info, then the idle state's Live
         connection, sign-in and profile notifications and QoS).
  \param pData     Module state.
  \param uCurTick  Current millisecond tick counter.
*/
// 0x832042F8
static void _NetConnUpdate(void *pData, unsigned int uCurTick)
{
    NetConnRefT *pRef = (NetConnRefT *)pData;
    DWORD dwNotify, dwStatus;
    ULONG ulParam;
    int iResult;

    // get XNet status
    pRef->iNetStatus = XNetGetTitleXnAddr(&pRef->XnAddr);

    // poll for notifications - these can come while offline, so always poll regardless of network state
    if (XNotifyGetNext(pRef->hListener, XN_LIVE_INVITE_ACCEPTED, &dwNotify, &ulParam) != 0)
    {
        NetPrintfCode("netconnxenon: invite accept event\n");
        pRef->iNumInvitesPending++;
    }

    // update friends status
    _NetConnUpdateFriends(pRef, uCurTick);

    // state-based update
    switch (pRef->eState)
    {
        // connecting to ISP
        case ST_STAR:
        {
            pRef->uConnStatus = _NetConnUpdateIspStatus(pRef, pRef->iNetStatus);

            // in system link mode, create and register the system link key once the ISP is up
            if ((pRef->bSyslink == TRUE) && (pRef->uConnStatus == '+isp') && (pRef->bSyskey == FALSE))
            {
                XNetCreateKey(&pRef->XnKid, &pRef->XnKey);
                XNetRegisterKey(&pRef->XnKid, &pRef->XnKey);
                pRef->bSyskey = TRUE;
            }
        }
        break;

        // connecting to xbox live
        case ST_CONN:
        {
            // only update status if we're not in an error state
            if ((pRef->uConnStatus >> 24) != '-')
            {
                pRef->uConnStatus = _NetConnUpdateXblStatus(pRef, pRef->iNetStatus);
            }

            // are we connected to XBL?
            if (_NetConnXblConnected(pRef->uConnStatus))
            {
                if (pRef->bUseGateway)
                {
                    // start connection to security gateway
                    int iErr;

                    if ((iErr = XNetConnect(pRef->aServiceInfo[0].serviceIP)) != 0)
                    {
                        NetPrintfCode("netconnxenon: error %s trying to connect to security gateway\n", DirtyErrGetName(iErr));
                        pRef->uConnStatus = '-gat';
                        pRef->eState = ST_IDLE;
                    }

                    // (overrides the idle state set on failure)
                    pRef->eState = ST_GATE;
                }
                else
                {
                    pRef->eState = ST_INFO;
                }
            }
        }
        break;

        // connecting to security gateway
        case ST_GATE:
        {
            if ((dwStatus = XNetGetConnectStatus(pRef->aServiceInfo[0].serviceIP)) == XNET_CONNECT_STATUS_CONNECTED)
            {
                pRef->eState = ST_INFO;
                pRef->bSGConnected = TRUE;
                NetPrintfCode("netconnxenon: connected to gateway\n");
            }
            else if (dwStatus == XNET_CONNECT_STATUS_LOST)
            {
                NetPrintfCode("netconnxenon: secureIP connection lost\n");
                pRef->uConnStatus = '-svc';
                pRef->eState = ST_IDLE;
            }
        }
        break;

        // getting user info
        case ST_INFO:
        {
            if ((iResult = _NetConnUpdateAccountInfo(pRef)) > 0)
            {
                // move to online state
                pRef->uConnStatus = '+onl';
            }

            // if we're done, transition to idle state
            if (iResult != 0)
            {
                pRef->eState = ST_IDLE;
            }
            else
            {
                break;
            }
        }
        // fall through: the idle update runs right away

        case ST_IDLE:
        {
            // don't do anything if we're not connected
            if (pRef->bXblConnected == FALSE)
            {
                break;
            }

            // poll for notifications
            if (XNotifyGetNext(pRef->hListener, XN_LIVE_CONNECTIONCHANGED, &dwNotify, &ulParam) != 0)
            {
                NetPrintfCode("netconnxenon: connection change->%s\n", DirtyErrGetName(ulParam));
                if (ulParam != XONLINE_S_LOGON_CONNECTION_ESTABLISHED)
                {
                    if (ulParam == XONLINE_E_LOGON_NO_NETWORK_CONNECTION)
                    {
                        pRef->uConnStatus = '-net';
                    }
                    else if ((ulParam == XONLINE_E_LOGON_CANNOT_ACCESS_SERVICE) ||
                        (ulParam == XONLINE_E_LOGON_SERVICE_NOT_REQUESTED) ||
                        (ulParam == XONLINE_E_LOGON_SERVICE_NOT_AUTHORIZED) ||
                        (ulParam == XONLINE_E_LOGON_SERVICE_TEMPORARILY_UNAVAILABLE))
                    {
                        pRef->uConnStatus = '-svc';
                    }
                    else if ((ulParam == XONLINE_E_LOGON_UPDATE_REQUIRED) ||
                        (ulParam == XONLINE_E_LOGON_FLASH_UPDATE_REQUIRED))
                    {
                        pRef->uConnStatus = '-upd';
                    }
                    else if (ulParam == XONLINE_E_LOGON_SERVERS_TOO_BUSY)
                    {
                        pRef->uConnStatus = '-bsy';
                    }
                    else if (ulParam == XONLINE_E_LOGON_CONNECTION_LOST)
                    {
                        pRef->uConnStatus = '-lst';
                    }
                    else if (ulParam == XONLINE_E_LOGON_KICKED_BY_DUPLICATE_LOGON)
                    {
                        pRef->uConnStatus = '-dup';
                    }
                    else if (ulParam == XONLINE_E_LOGON_INVALID_USER)
                    {
                        pRef->uConnStatus = '-inv';
                    }
                    else if (ulParam == XONLINE_S_LOGON_DISCONNECTED)
                    {
                        pRef->uConnStatus = '-lof';
                    }
                    else
                    {
                        pRef->uConnStatus = '-xbl';
                    }

                    // disconnected from xbox live
                    pRef->bXblConnected = FALSE;
                }
            }

            // poll for signin notifications
            if (XNotifyGetNext(pRef->hListener, XN_SYS_SIGNINCHANGED, &dwNotify, &ulParam) != 0)
            {
                NetPrintfCode("netconnxenon: signin change->0x%02x\n", ulParam);

                // update info for logged on users
                _NetConnGetLogonUsers(pRef);
            }

            // poll for profile change notifications
            if (XNotifyGetNext(pRef->hListener, XN_SYS_PROFILESETTINGCHANGED, &dwNotify, &ulParam) != 0)
            {
                NetPrintfCode("netconnxenon: profile change->0x%02x\n", ulParam);

                // update info for logged on users
                _NetConnGetLogonUsers(pRef);
            }

            // update user signins
            if (_NetConnUpdateAccountInfo(pRef) < 0)
            {
                break;
            }

            // update any outstanding QoS requests
            if (pRef->pXnQos != NULL)
            {
                // have we got any data?
                if (pRef->pXnQos->axnqosinfo[0].bFlags & (XNET_XNQOSINFO_DATA_RECEIVED|XNET_XNQOSINFO_COMPLETE))
                {
                    // update QoS info
                    pRef->iDnBitsPerSec = pRef->pXnQos->axnqosinfo[0].dwDnBitsPerSec;
                    pRef->iUpBitsPerSec = pRef->pXnQos->axnqosinfo[0].dwUpBitsPerSec;
                    pRef->iMedRttTime = pRef->pXnQos->axnqosinfo[0].wRttMedInMsecs;

                    NetPrintfCode("netconnxenon: Qos update (up=%d, dn=%d, mrtt=%d)\n",
                        pRef->iUpBitsPerSec/1024, pRef->iDnBitsPerSec/1024, pRef->iMedRttTime);
                }

                // is the QoS request complete?
                if (pRef->pXnQos->axnqosinfo[0].bFlags & XNET_XNQOSINFO_COMPLETE)
                {
                    XNetQosRelease(pRef->pXnQos);
                    pRef->pXnQos = NULL;
                }
            }
            else if (pRef->bInitiateQos == TRUE)
            {
                // if requested, issue a QoS probe
                int iResult = XNetQosServiceLookup(0, NULL, &pRef->pXnQos);
                NetPrintfCode("netconnxenon: XNetQosServiceLookup() result=%d\n", iResult);
                pRef->bInitiateQos = FALSE;
            }
        }
        default:
            break;
    }
}

/*** Public functions *************************************************************************/

/**
  \brief Bring the network connection module to life: start XNet, DirtySock and (unless in system
         link mode) XOnline, register the idle function and create the notification listener.
  \param pParams  Startup parameters: -syslink (system link mode), -coop or -nosecure (bypass
                  security, no security gateway), -maxkey=<n> (maximum key registrations).
  \return         Negative=error, zero=success.
*/
// 0x83203F20
int NetConnStartup(const char *pParams)
{
    NetConnRefT *pRef = _NetConn_pRef;
    unsigned char bSyslink = FALSE, bInsecure = FALSE;
    int iKeyRegMax = 4;
    const char *pTemp;
    int iMemGroup = DirtyMemGroupQuery();

    // allow NULL params
    if (pParams == NULL)
    {
        pParams = "";
    }

    // syslink mode?
    if (strstr(pParams, "-syslink") != NULL)
    {
        NetPrintfCode("netconnxenon: starting up in syslink mode\n");
        bSyslink = TRUE;
    }

    // insecure mode?
    if (strstr(pParams, "-coop") != NULL)
    {
        bInsecure = TRUE;
    }
    if (strstr(pParams, "-nosecure") != NULL)
    {
        bInsecure = TRUE;
    }

    // set max key registrations?
    if ((pTemp = strstr(pParams, "-maxkey=")) != NULL)
    {
        iKeyRegMax = strtol(pTemp + 8, NULL, 10);
        NetPrintfCode("netconnxenon: setting maxkey=%d\n", iKeyRegMax);
    }

    // error see if already started
    if (pRef != NULL)
    {
        NetPrintfCode("netconnxenon: NetConnStartup() called while module is already active\n");
        return(-1);
    }

    // alloc and init ref
    if ((pRef = (NetConnRefT *)DirtyMemAlloc(sizeof(*pRef), NETCONN_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("netconnxenon: unable to allocate module state\n");
        return(-2);
    }
    memset(pRef, 0, sizeof(*pRef));
    pRef->iMemGroup = iMemGroup;

    // save configuration state
    pRef->bUseGateway = TRUE;
    pRef->bSyslink = bSyslink;

    // start up Xbox networking
    if (_NetConnXnetInit(pRef, iKeyRegMax, bInsecure) != S_OK)
    {
        NetPrintfCode("netconnxenon: unable to initialize network stack");
        return(-3);
    }

    // start up dirtysock
    SocketCreate(THREAD_PRIORITY_HIGHEST);

    // start XOnline
    if (pRef->bSyslink == FALSE)
    {
        XOnlineStartup(NULL);
    }

    // set initial state to starting up
    pRef->eState = ST_STAR;

    // set initial memunit state to invalid
    pRef->iXbMemUnitState = -1;

    // set initial number of services
    pRef->uNumServices = 1;

    // add netconn task handle
    NetConnIdleAdd(_NetConnUpdate, pRef);

    // create listener for live events
    if ((pRef->hListener = XNotifyCreateListener(XNOTIFY_ALL)) == 0)
    {
        NetPrintfCode("netconnxenon: unable to create live event listener\n");
        return(-4);
    }

    // refresh the friends lists every second
    pRef->uFriendEnumRate = 1000;
    pRef->uFriendEnumLast = NetTick();

    pRef->uThreadId = GetCurrentThreadId();

    // save ref
    _NetConn_pRef = pRef;
    return(0);
}

/**
  \brief Shut down the network code and return to idle state.
  \param uShutdownFlags  Shutdown configuration flags: NETCONN_SHUTDOWN_NETACTIVE leaves the network
                         up (pass it when launching to the dashboard/account management).
  \return                Zero, or -1 when the module was not started.
*/
// 0x83205990
int NetConnShutdown(unsigned int uShutdownFlags)
{
    // make sure we've been started
    if (_NetConn_pRef == NULL)
    {
        return(-1);
    }

    // destroy listener for live events
    CloseHandle(_NetConn_pRef->hListener);

    // remove netconn idle task
    NetConnIdleDel(_NetConnUpdate, _NetConn_pRef);

    // shut down idle handler
    NetConnIdleShutdown();

    // if we're not leaving the network active, take it down
    if ((uShutdownFlags & NETCONN_SHUTDOWN_NETACTIVE) == 0)
    {
        // make sure we're disconnected
        NetConnDisconnect();

        // clean up online stuff
        XOnlineCleanup();

        // shut down XNet
        XNetCleanup();

        // shut down dirtysock
        SocketDestroy(0);
    }

    // dispose of ref
    DirtyMemFree(_NetConn_pRef, NETCONN_MEMID, _NetConn_pRef->iMemGroup);
    _NetConn_pRef = NULL;
    return(0);
}

/**
  \brief Return the index of the user with the given gamertag or XUID.
  \param pGamertag  Gamertag to get the index of, or NULL.
  \param pList      XUID to get the index of (when pGamertag is NULL).
  \param iListSize  Unused.
  \return           Negative=user not logged in, else index of user.
*/
// 0x83205A68
int NetConnQuery(const char *pGamertag, NetConfigRecT *pList, int iListSize)
{
    NetConnRefT *pRef = _NetConn_pRef;
    int iUser;

    // make sure everything is up to date
    _NetConnUpdate(pRef, 0);

    // find user based on gamertag?
    if (pGamertag != NULL)
    {
        for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
        {
            if (!strcmp(pGamertag, pRef->aUsers[iUser].strGamertag))
            {
                return(iUser);
            }
        }
    }
    else if (pList != NULL)
    {
        // find user based on XUID
        for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
        {
            XUID *pXuid = &pRef->aUsers[iUser].Xuid;
            if (!memcmp(pList, pXuid, sizeof(*pXuid)) && (*pXuid != 0))
            {
                return(iUser);
            }
        }
    }

    // could not resolve user index
    return(-1);
}

/**
  \brief Start the connection to Xbox Live (the ISP connection must already be up).
  \param pConfig  Config entry to use (unused).
  \param pParms   Service ID: "dev", "prod", or a string-encoded hex service ID.
  \return         Positive=success, negative=error.
*/
// 0x83205BB0
int NetConnConnect(const NetConfigRecT *pConfig, const char *pParms)
{
    NetConnRefT *pRef = _NetConn_pRef;

    // clear connection status
    pRef->uConnStatus = 0;

    // clear QoS measurements & set to request QoS measurement
    pRef->iDnBitsPerSec = pRef->iUpBitsPerSec = pRef->iMedRttTime - 1;
    pRef->bInitiateQos = TRUE;

    // make sure ISP connection is available
    if (pRef->bIspConnected == FALSE)
    {
        return(-1);
    }

    // parse serviceID
    if ((pRef->aServiceInfo[0].dwServiceID = _NetConnParseServiceID(pParms)) == 0)
    {
        NetPrintfCode("netconnxenon: invalid serviceID '%s' passed to NetConnConnect()\n", pParms);
        return(-2);
    }

    // success
    pRef->eState = ST_CONN;
    return(1);
}

/**
  \brief Bring the network connection down: release the QoS probe, cancel the account info query,
         clear the users and unregister the key; NetConnConnect brings it back up.
  \return  Zero.
*/
// 0x83205D20
int NetConnDisconnect(void)
{
    NetConnRefT *pRef = _NetConn_pRef;
    int iUser;

    // dispose of QoS probe if it is still outstanding
    if (pRef->pXnQos != NULL)
    {
        XNetQosRelease(pRef->pXnQos);
        pRef->pXnQos = NULL;
    }

    // cancel user info query if one is ongoing
    if (pRef->bUserInfoQuery == TRUE)
    {
        XCancelOverlapped(&pRef->XOverlapped);
        pRef->bUserInfoQuery = FALSE;
    }

    // clean up user info
    for (iUser = 0; iUser < NETCONN_MAXUSERS; iUser++)
    {
        if (pRef->aUsers[iUser].pUserInfo != NULL)
        {
            DirtyMemFree(pRef->aUsers[iUser].pUserInfo, NETCONN_MEMID, pRef->iMemGroup);
        }
        memset(&pRef->aUsers[iUser], 0, sizeof(pRef->aUsers[0]));
    }

    // unregister key
    XNetUnregisterKey(&pRef->XnKid);

    // clear connection and memunit status
    pRef->uConnStatus = 0;
    pRef->iXbMemUnitState = -1;

    // reset to start state
    pRef->eState = ST_STAR;
    return(0);
}

/**
  \brief Set module behavior based on input selector.
  \param iControl  Selector: 'frrt' sets the friends list refresh period in milliseconds (iValue),
                   'serv' adds iValue to the list of Xbox Live services, 'titl'/'xlsp' add the
                   title server; others are passed through to SocketControl().
  \param iValue    Selector input.
  \param iValue2   Selector input.
  \param pValue    Selector input.
  \param pValue2   Selector input.
  \return          Selector result.
*/
// 0x83205E80
int NetConnControl(int iControl, int iValue, int iValue2, void *pValue, void *pValue2)
{
    NetConnRefT *pRef = _NetConn_pRef;

    // make sure module is started before allowing any other control calls
    if (pRef == NULL)
    {
        NetPrintfCode("netconnxenon: warning - calling NetConnControl() while module is not initialized\n");
        return(-1);
    }

    // set the friends list refresh period
    if ((iControl == 'frrt') && (pRef->uFriendEnumRate != iValue))
    {
        pRef->uFriendEnumRate = iValue;
        pRef->uFriendEnumLast = NetTick();
    }

    // handle add service request
    if (iControl == 'serv')
    {
        if (pRef->uNumServices < NETCONN_MAXSERVICES)
        {
            pRef->aServiceInfo[pRef->uNumServices++].dwServiceID = iValue;
            return(0);
        }
        else
        {
            NetPrintfCode("netconnxenon: attempt to add service %d exceeds max allowed services\n", iValue);
        }
    }

    // handle add title server request
    if ((iControl == 'titl') || (iControl == 'xlsp'))
    {
        NetConnControl('serv', NETCONN_TITLESERVER_SERVICEID, 0, NULL, NULL);
        return(0);
    }

    // pass through unhandled selectors to SocketControl()
    return(SocketControl(NULL, iControl, iValue, pValue, pValue2));
}

/**
  \brief Check general network connection status. Different selectors return different status
         attributes.
  \param iKind     Selector:
                   'addr' ip address of client; 'bbnd' TRUE (broadband);
                   'bpsd'/'bpsu' bits per second down/up, as measured by QoS at login;
                   'conn'/'star' connection status: +onl=online, ~<code>=in progress, -<err>=error;
                   'frnd' number of friends of user iData, and in pBuf an array of XONLINE_FRIEND;
                   'frnv' friends version (increases whenever a friends list changes);
                   'gate' TRUE if connected to the security gateway; 'gtag' gamertag in pBuf;
                   'host' security gateway address, or zero; 'invt' accepted invite info in pBuf;
                   'isfr' TRUE if the XUID in pBuf is a friend of user iData;
                   'locl' locality of user iData; 'macx' MAC address in pBuf;
                   'mrtt' median round trip time; 'onln' TRUE if connected to Xbox Live;
                   'open' TRUE if the module is started; 'plug' ethernet link status;
                   'sadr' service ID for secure address iData; 'secu' TRUE if the security gateway
                   is used; 'serv' service info of service (index or ID) iData in pBuf;
                   'slnk' TRUE in system link mode; 'tsrv'/'xlsp' title server service ID;
                   'type' NETCONN_IFTYPE_* bitfield; 'xadd' XNADDR in pBuf;
                   'xkey'/'xkid' system link key/key id in pBuf; 'xnfo' user info pointer in pBuf;
                   'xuid' XUID of user iData in pBuf; others are passed through to SocketInfo().
                   The indexed selectors also take the deprecated selector+index form.
  \param iData     (optional) Selector specific.
  \param pBuf      (optional) Pointer to output buffer.
  \param iBufSize  (optional) Size of output buffer.
  \return          Selector result.
*/
// 0x83206028
int NetConnStatus(int iKind, int iData, void *pBuf, int iBufSize)
{
    NetConnRefT *pRef = _NetConn_pRef;

    // see if network code is initialized
    if (iKind == 'open')
    {
        return(pRef != NULL);
    }

    // make sure module is started before allowing any other status calls
    if (pRef == NULL)
    {
        NetPrintfCode("netconnxenon: warning - calling NetConnStatus() while module is not initialized\n");
        return(-1);
    }

    if (GetCurrentThreadId() == pRef->uThreadId)
    {
        // make sure everything is up to date
        _NetConnUpdate(pRef, 0);
    }

    // return client ip address
    if (iKind == 'addr')
    {
        return(SocketGetLocalAddr());
    }

    // return broadband
    if (iKind == 'bbnd')
    {
        return(TRUE);
    }

    // return measured bandwidth in bits per second
    if (iKind == 'bpsd')
    {
        return(pRef->iDnBitsPerSec);
    }
    if (iKind == 'bpsu')
    {
        return(pRef->iUpBitsPerSec);
    }

    // return isp connection status
    if ((iKind == 'conn') || (iKind == 'star'))
    {
        return(pRef->uConnStatus);
    }

    // return friend status
    if (iKind == 'frnd')
    {
        if ((iData < 0) || (iData >= 4))
        {
            return(-1);
        }
        if (iBufSize < (signed)(sizeof(pRef->friends.aFriends[iData][0]) * pRef->friends.uNbFriends[iData]))
        {
            return(-1);
        }
        memcpy(pBuf, pRef->friends.aFriends[iData], sizeof(pRef->friends.aFriends[iData][0]) * pRef->friends.uNbFriends[iData]);
        return pRef->friends.uNbFriends[iData];
    }

    // return friends version
    if (iKind == 'frnv')
    {
        return(pRef->friends.uVersion);
    }

    // return gateway connection status
    if (iKind == 'gate')
    {
        return(pRef->bSGConnected);
    }

    // the remaining selectors take an index in iData: map the deprecated selector+index form
    // (selector+1..selector+4) to selector and index
    {
        unsigned int uKind;
        unsigned int aSelectors[7] = { 'gtag', 'invt', 'locl', 'serv', 'xnfo', 'xuid', 0 };
        int iSelector;

        for (iSelector = 0, uKind = (unsigned int)iKind; aSelectors[iSelector] != 0; iSelector++)
        {
            if ((uKind > aSelectors[iSelector]) && (uKind <= aSelectors[iSelector] + 4))
            {
                NetPrintfCode("netconnxenon: warning ---------------------------------------------\n");
                NetPrintfCode("netconnxenon: warning -- old-style selector+index usage detected!\n");
                NetPrintfCode("netconnxenon: warning -- this usage has been deprecated and will be\n");
                NetPrintfCode("netconnxenon: warning -- removed in a future SDK revision.\n");
                iData = iKind - aSelectors[iSelector];
                iKind = aSelectors[iSelector];
            }
        }
    }

    // return logged in gamertag
    if (iKind == 'gtag')
    {
        if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->aUsers[iData].strGamertag)))
        {
            memcpy(pBuf, pRef->aUsers[iData].strGamertag, sizeof(pRef->aUsers[iData].strGamertag));
            return(TRUE);
        }

        return(FALSE);
    }

    // return host address
    if (iKind == 'host')
    {
        if (pRef->bXblConnected && pRef->bUseGateway)
        {
            return(SocketNtohl(pRef->aServiceInfo[0].serviceIP.s_addr));
        }
        else
        {
            return(0);
        }
    }

    // return any pending invite info
    if (iKind == 'invt')
    {
        XINVITE_INFO XInviteInfo;
        int iResult;

        // is there an invite accept notification pending?
        if (pRef->iNumInvitesPending == 0)
        {
            return(0);
        }

        if ((iResult = XInviteGetAcceptedInfo(iData, &XInviteInfo)) == ERROR_SUCCESS)
        {
            if (pBuf != NULL)
            {
                memcpy(pBuf, &XInviteInfo, iBufSize);
            }
            pRef->iNumInvitesPending--;
            return(1);
        }
        else
        {
            return(-1);
        }
    }

    // return if specified xuid is a friend
    if (iKind == 'isfr')
    {
        unsigned int uIndex;
        XUID Xuid = *(XUID *)pBuf;

        if ((iData < 0) || (iData >= 4))
        {
            return(FALSE);
        }

        for (uIndex = 0; uIndex < pRef->friends.uNbFriends[iData]; uIndex++)
        {
            if (IsEqualXUID(pRef->friends.aFriends[iData][uIndex].xuid, Xuid) &&
                !(pRef->friends.aFriends[iData][uIndex].dwFriendState & (XONLINE_FRIENDSTATE_FLAG_SENTREQUEST | XONLINE_FRIENDSTATE_FLAG_RECEIVEDREQUEST)))
            {
                return(TRUE);
            }
        }
        return(FALSE);
    }

    // return locality code
    if (iKind == 'locl')
    {
        unsigned short uLanguage, uCountry;
        int iMap;
        NetConnUserT *pUser = &pRef->aUsers[iData];

        // if no info, return unknown
        if ((pUser->pUserInfo == NULL) || (pUser->eInfoState != ST_USERINFO_DONE))
        {
            return(LOBBYAPI_LOCALITY_UNKNOWN);
        }

        // get the language code
        for (iMap = 0, uLanguage = LOBBYAPI_LANGUAGE_UNKNOWN; iMap < (sizeof(_NetConn_XnLanguageMap)/sizeof(_NetConn_XnLanguageMap[0])); iMap++)
        {
            if (_NetConn_XnLanguageMap[iMap][0] == pUser->pUserInfo->wLanguageId)
            {
                uLanguage = _NetConn_XnLanguageMap[iMap][1];
                break;
            }
        }

        // get the country code
        for (iMap = 0, uCountry = LOBBYAPI_COUNTRY_UNKNOWN; iMap < (sizeof(_NetConn_XnCountryMap)/sizeof(_NetConn_XnCountryMap[0])); iMap++)
        {
            if (_NetConn_XnCountryMap[iMap][0] == pUser->pUserInfo->bCountryId)
            {
                uCountry = _NetConn_XnCountryMap[iMap][1];
                break;
            }
        }

        return(LOBBYAPI_LocalizerTokenCreate(uLanguage, uCountry));
    }

    // return mac address
    if (iKind == 'macx')
    {
        if (pRef->bIspConnected == TRUE)
        {
            if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->XnAddr.abEnet)))
            {
                memcpy(pBuf, pRef->XnAddr.abEnet, sizeof(pRef->XnAddr.abEnet));
                return(TRUE);
            }
        }

        return(FALSE);
    }

    // return median round-trip time
    if (iKind == 'mrtt')
    {
        return(pRef->iMedRttTime);
    }

    // see if connected to Xbox Live
    if (iKind == 'onln')
    {
        return((pRef->bXblConnected == TRUE) && (pRef->eState == ST_IDLE));
    }

    // return physical connection status
    if (iKind == 'plug')
    {
        // check link status - takes ~2-3 milliseconds according to microsoft
        return((XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) ? TRUE : FALSE);
    }

    // return serviceID with given secure address
    if (iKind == 'sadr')
    {
        int iService;
        for (iService = 0; iService < NETCONN_MAXSERVICES; iService++)
        {
            if (pRef->aServiceInfo[iService].serviceIP.s_addr == (unsigned)iData)
            {
                return(pRef->aServiceInfo[iService].dwServiceID);
            }
        }
        return(0);
    }

    // return default security gateway status (TRUE=available, FALSE=not available)
    if (iKind == 'secu')
    {
        return(pRef->bUseGateway);
    }

    // return service info
    if (iKind == 'serv')
    {
        if ((iData >= 0) && (iData < NETCONN_MAXSERVICES))
        {
            if (pRef->bXblConnected && pRef->bUseGateway)
            {
                if (pBuf != NULL)
                {
                    memcpy(pBuf, &pRef->aServiceInfo[iData], iBufSize);
                }
                return(pRef->aServiceInfo[iData].dwServiceID);
            }
            else
            {
                return(-1);
            }
        }
        else
        {
            // do a direct call to XOnlineGetServiceInfo
            if (XOnlineGetServiceInfo(iData, (XONLINE_SERVICE_INFO *)pBuf) == ERROR_SUCCESS)
            {
                // both versions return the service id.
                return(iData);
            }
            else
            {
                return(-1);
            }
        }
    }

    // return if we are in syslink mode or not
    if (iKind == 'slnk')
    {
        return(pRef->bSyslink);
    }

    // return titleserver service ID
    if ((iKind == 'tsrv') || (iKind == 'xlsp'))
    {
        return(NETCONN_TITLESERVER_SERVICEID);
    }

    // return connection type
    if (iKind == 'type')
    {
        int iReturn = -1;

        if (pRef->bIspConnected == TRUE)
        {
            iReturn = NETCONN_IFTYPE_ETHER;
            if (pRef->iNetStatus & XNET_GET_XNADDR_PPPOE)
            {
                iReturn |= NETCONN_IFTYPE_PPPOE;
            }
        }

        return(iReturn);
    }

    // return xnaddr
    if (iKind == 'xadd')
    {
        if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->XnAddr)))
        {
            memcpy(pBuf, &pRef->XnAddr, sizeof(pRef->XnAddr));
            return(0);
        }

        return(-1);
    }

    // return user info
    if (iKind == 'xnfo')
    {
        NetConnUserT *pUser = &pRef->aUsers[iData];
        if ((pBuf != NULL) && (pUser->pUserInfo != NULL) && (pUser->eInfoState == ST_USERINFO_DONE) && (iBufSize == sizeof(pRef->aUsers[iData].pUserInfo)))
        {
            memcpy(pBuf, &pRef->aUsers[iData].pUserInfo, sizeof(pRef->aUsers[iData].pUserInfo));
            return(0);
        }

        return(-1);
    }

    // return xnkey (system link only)
    if ((iKind == 'xkey') && (pRef->bSyslink == TRUE))
    {
        if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->XnKey)))
        {
            memcpy(pBuf, &pRef->XnKey, sizeof(pRef->XnKey));
            return(0);
        }

        return(-1);
    }

    // return xnkid (system link only)
    if ((iKind == 'xkid') && (pRef->bSyslink == TRUE))
    {
        if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->XnKid)))
        {
            memcpy(pBuf, &pRef->XnKid, sizeof(pRef->XnKid));
            return(0);
        }

        return(-1);
    }

    // return xuid
    if (iKind == 'xuid')
    {
        if ((pBuf != NULL) && (iBufSize >= sizeof(pRef->aUsers[iData].Xuid)))
        {
            memcpy(pBuf, &pRef->aUsers[iData].Xuid, sizeof(pRef->aUsers[iData].Xuid));
            return(0);
        }

        return(-1);
    }

    // pass through unhandled selectors to SocketInfo()
    return(SocketInfo(NULL, iKind, iData, pBuf, iBufSize));
}

/**
  \brief Sleep the application (yield thread) for some number of milliseconds.
  \param iMilliSecs  Number of milliseconds to sleep.
*/
// 0x83206EC0
void NetConnSleep(int iMilliSecs)
{
    Sleep(iMilliSecs);
}
