// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 SDK interface (Massive Incorporated in-game advertising, package massive 3.3.0.17) as the game includes it.

#ifndef MASSIVEADOBJECTSUBSCRIBER_H
#define MASSIVEADOBJECTSUBSCRIBER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "massivemediatypes.h"

namespace MassiveAdClient3 {

/// Unit of _MAD_Impression::fAngle (dot product of view and surface normal, radians or degrees).
enum __MAD_REPORT_ANGLE
{
    ANGLE_DOTPRODUCT = 0,
    ANGLE_RADIANS = 1,
    ANGLE_DEGREES = 2,
    MAD_REPORT_ANGLE_MAX = 3,
};

/// Unit of _MAD_Impression::uSize (linear screen fraction or pixels).
enum __MAD_REPORT_SIZE
{
    SIZE_LINEAR = 0,
    SIZE_PIXELS = 1,
    MAD_REPORT_SIZE_MAX = 2,
};

/// Visibility of one ad placement in the current frame, reported by the game through CMassiveAdObjectSubscriber::SetImpression.
struct _MAD_Impression
{
    __MAD_REPORT_SIZE reportSize;
    __MAD_REPORT_ANGLE reportAngle;
    bool bInView;
    short siScreenWidth;
    short siScreenHeight;
    unsigned int uSize;
    float fAngle;
    bool bPlayed;
    float fFalloff;
};

/// Error codes of the ad client, grouped by subsystem (core, zone, ad object, asset, request, network).
enum __MAD_INTERNAL_ERROR
{
    MAD_INTERNAL_SUCCESS = 0,
    MAD_INTERNAL_GENERROR = -100,
    MAD_INTERNAL_MEMORY_ERROR = -99,
    MAD_INTERNAL_INVALID_SESSION = -98,
    MAD_INTERNAL_MULTIPLE_SESSIONS_ERROR = -97,
    MAD_INTERNAL_CORE_NOT_INITIALIZED = -200,
    MAD_INTERNAL_CORE_ALREADY_INITIALIZED = -199,
    MAD_INTERNAL_CORE_INVALID_INITSTRUCT = -198,
    MAD_INTERNAL_CORE_INVALID_SKU = -197,
    MAD_INTERNAL_CORE_INVALID_SKU_VERSION = -196,
    MAD_INTERNAL_CORE_INVALID_PUBLIC_KEY = -195,
    MAD_INTERNAL_CORE_INVALID_GUID = -194,
    MAD_INTERNAL_CORE_IMPRESSION_TIME_NOT_REACHED = -193,
    MAD_INTERNAL_CORE_TICK_TIME_NOT_REACHED = -192,
    MAD_INTERNAL_CORE_NO_CURRENT_ZONE = -191,
    MAD_INTERNAL_CORE_FAILED_LOCATE_SERVICE = -190,
    MAD_INTERNAL_CORE_FAILED_OPEN_SESSION = -189,
    MAD_INTERNAL_CORE_FAILED_CLOSE_SESSION = -188,
    MAD_INTERNAL_CORE_SHUTDOWN_INVALID = -187,
    MAD_INTERNAL_CORE_SHUTDOWN_TIMEOUT = -186,
    MAD_INTERNAL_ZONE_INVALID_NAME = -300,
    MAD_INTERNAL_ZONE_FAILED_IMPUPDATE_REQUEST_CREATION = -299,
    MAD_INTERNAL_ZONE_FAILED_ENTERZONE = -298,
    MAD_INTERNAL_ZONE_FAILED_EXITZONE = -297,
    MAD_INTERNAL_MAO_INVALID_NAME = -400,
    MAD_INTERNAL_MAO_FAILED_CREATION = -399,
    MAD_INTERNAL_MAO_EXISTS = -398,
    MAD_INTERNAL_MAO_INVALID_ASSET = -397,
    MAD_INTERNAL_MAO_FAILED_ASSET_DOWNLOAD = -396,
    MAD_INTERNAL_MAO_FAILED_ROTATE = -395,
    MAD_INTERNAL_MAO_INVALID_DATA_BUFFER = -394,
    MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD = -393,
    MAD_INTERNAL_MAO_IS_PAUSED = -392,
    MAD_INTERNAL_MAO_FAILED_IMPRESSION_REPORT = -391,
    MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET = -390,
    MAD_INTERNAL_MAOSUB_INVALID_NAME = -500,
    MAD_INTERNAL_MAOSUB_EXISTS = -499,
    MAD_INTERNAL_MAOSUB_DATA_HASH_FAILED = -498,
    MAD_INTERNAL_ASSET_INVALID_ID = -600,
    MAD_INTERNAL_ASSET_EXISTS = -599,
    MAD_INTERNAL_ASSET_FAILED_DOWNLOAD = -598,
    MAD_INTERNAL_ASSET_INVALID_URL = -597,
    MAD_INTERNAL_ASSET_INVALID_HASH = -596,
    MAD_INTERNAL_ASSET_INVALID_SIZE = -595,
    MAD_INTERNAL_ASSET_INVALID_DATE = -594,
    MAD_INTERNAL_ASSET_INVALID_DATALENGTH = -593,
    MAD_INTERNAL_ASSET_FAILED_IMPRESSION_REPORT = -592,
    MAD_INTERNAL_ASSET_FAILED_IMPRESSION_SET = -591,
    MAD_INTERNAL_REQ_MAN_BAD_REQ_STATUS = -700,
    MAD_INTERNAL_REQ_MAN_NOT_WRITABLE = -699,
    MAD_INTERNAL_REQ_MAN_CANT_ADD_TO_QUEUE = -698,
    MAD_INTERNAL_REQ_MAN_CANT_FIND_REQUEST = -697,
    MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE = -696,
    MAD_INTERNAL_NETWORK_SOCKET_ERROR = -800,
    MAD_INTERNAL_NETWORK_ADDRESS_NOT_RESOLVED = -799,
    MAD_INTERNAL_NETWORK_DNS_ERROR = -798,
    MAD_INTERNAL_NETWORK_SEND_ERROR = -797,
    MAD_INTERNAL_NETWORK_RECV_ERROR = -796,
    MAD_INTERNAL_NETWORK_CONNECT_ERROR = -795,
    MAD_INTERNAL_NETWORK_DISCONNECT_ERROR = -794,
    MAD_INTERNAL_NETWORK_BAD_STATUS = -793,
    MAD_INTERNAL_TRANSACTION_NULL_REQUEST = -900,
    MAD_INTERNAL_TRANSACTION_REQ_BAD_STATE = -899,
    MAD_INTERNAL_REQ_BUILDER_CANT_ADD = -1000,
    MAD_INTERNAL_REQ_BUILDER_NOT_FOUND = -999,
    MAD_INTERNAL_REQ_BUILDER_EMPTY = -998,
    MAD_INTERNAL_REQ_INVALID_PARAMETER = -1100,
    MAD_INTERNAL_REQ_SERVER_INDEX_OUT_OF_BOUNDS = -1099,
    MAD_INTERNAL_REQ_INVALID_STATUS = -1098,
    MAD_INTERNAL_REQ_GENERAL_ERROR = -1097,
};

/// Viewing state of an ad placement as the impression tracking sees it.
enum __MAD_VIEW_STATE
{
    VIEW_STATE_INVALID = 0,
    VIEW_STATE_VIEW = 1,
    VIEW_STATE_IMPRESSION = 2,
    VIEW_STATE_OFFSCREEN = 3,
    VIEW_STATE_MAX = 4,
};

/// Flags for __MAD_MASSIVE_INIT_STRUCT::u_libraryConfigFlags.
enum __MAD_CONFIG
{
    MAD_DEFAULT_CONFIG_FLAGS = 0,
    MAD_MANUAL_MEDIABUFFER_FLUSH = 1,
    MAD_DOWNLOAD_MEDIA_IMMEDIATE = 2,
    MAD_CREATE_DEBUG_CSV = 4,
    MAD_NETWORK_FAST = 32,
    MAD_NETWORK_SMALL = 64,
};

/// Verbosity of the ad client log (file and debugger output).
enum __MASSIVE_ENUM_LOG_LEVEL
{
    LOG_LEVEL_NONE = 0,
    LOG_LEVEL_SEVERE = 1,
    LOG_LEVEL_ERROR = 2,
    LOG_LEVEL_WARNING = 3,
    LOG_LEVEL_INFO = 4,
    LOG_LEVEL_DEBUG = 5,
    LOG_LEVEL_IMPRESSION = 6,
    LOG_LEVEL_TRACE = 7,
    LOG_LEVEL_MAX = 8,
};

/// Parameters of CMassiveClientCore::Initialize: SKU, version, public key, config flags, log levels, impression flush time.
struct __MAD_MASSIVE_INIT_STRUCT
{
    char *szSku;
    char *szSkuVersion;
    unsigned char *szPublicKey;
    unsigned short u_libraryConfigFlags;
    __MASSIVE_ENUM_LOG_LEVEL eLogLevelFile;
    __MASSIVE_ENUM_LOG_LEVEL eLogLevelDebugger;
    unsigned long u_impressionFlushTime;
    char *szThirdPartyID;
    char *szThirdPartyService;
};

/// State of the ad client core, from initialization through session, zone and media download states.
enum __MAD_STATE
{
    STATE_ERROR = 0,
    STATE_INITIALIZING = 1,
    STATE_READY = 2,
    STATE_PAUSED = 3,
    STATE_SHUTDOWN = 4,
    STATE_NOT_CONNECTED = 5,
    STATE_LOCATE_SERVICE = 6,
    STATE_LOCATE_SERVICE_REQUEST = 7,
    STATE_OPEN_SESSION = 8,
    STATE_OPEN_SESSION_REQUEST = 9,
    STATE_CONNECTED = 10,
    STATE_ENTERZONE = 11,
    STATE_ENTERZONE_REQUEST = 12,
    STATE_EXITZONE = 13,
    STATE_EXITZONE_REQUEST = 14,
    STATE_MEDIA_REQUEST = 15,
    STATE_MEDIA_DOWNLOAD = 16,
    STATE_MEDIA_DOWNLOAD_COMPLETE = 17,
    STATE_MEDIA_CLEAR_BUFFER = 18,
    STATE_MEDIA_IDLE = 19,
    STATE_MEDIA_ERROR = 20,
    STATE_ROTATE_ASSET = 21,
    STATE_MAX = 22,
};

/// Kind of player interaction with an ad placement, reported through CMassiveAdObjectSubscriber::SetInteraction.
enum __MASSIVE_INTERACTION
{
    INTERACTION_NONE = 0,
    INTERACTION_USE = 1,
    INTERACTION_HOSTILE = 2,
    INTERACTION_CONSUME = 3,
    INTERACTION_PICKUP = 4,
    INTERACTION_AREA = 5,
    INTERACTION_BENEFIT = 6,
    INTERACTION_MAX = 7,
};

class CMassiveAdObject;

/// Game-side handle of one named ad placement (inventory element): receives the downloaded creative through the virtual
/// MediaDownload/MediaDownloadComplete callbacks and reports impressions and interactions. Sk8::Net::MassiveAdSubscriber derives from it.
class CMassiveAdObjectSubscriber
{
    char *m_pName;
    CMassiveAdObject *m_pMassiveAdObject;
    __MAD_INTERNAL_ERROR m_LastError;
    int m_bMediaDownloaded;
    _MAD_Impression m_CurrentImpression;
    _MAD_Impression m_CopyImpression;
    __MAD_VIEW_STATE m_eViewState;

public:
    CMassiveAdObjectSubscriber(const char *);

    ~CMassiveAdObjectSubscriber();

    const char *GetName();

    unsigned int GetInvElementID();

    unsigned int GetCrexID();

    const char *GetCrexFileName();

    __MAD_MEDIATYPE GetCrexAssetType();

    void SetImpression(_MAD_Impression *);

    int SetInteraction(__MASSIVE_INTERACTION);

    __MAD_VIEW_STATE GetViewState()
    {
        return m_eViewState;
    }

    virtual int MediaDownload(const unsigned int);

    virtual int MediaDownloadComplete(const char *, const unsigned int, const unsigned int, const unsigned int);

    int VerifyData(const unsigned int, const unsigned int, const char *);

    virtual void Tick();

    int Suspend();

    int Resume();

    __MAD_INTERNAL_ERROR GetLastError();

    void ClearMediaBuffer();

#if defined(MASSIVE_LIBRARY)
    // Library-only members (not in the game's PDB type; names from the binary's symbols, all public).

    // 0x834A4900
    CMassiveAdObject *GetMassiveAdObject()
    {
        return m_pMassiveAdObject;
    }

    // 0x834A9D08
    void SetMassiveAdObject(CMassiveAdObject *pMassiveAdObject)
    {
        m_pMassiveAdObject = pMassiveAdObject;
    }

    // 0x834A9D28
    void MAODestroyed()
    {
        m_pMassiveAdObject = 0;
    }

    // 0x834A4908
    __MAD_INTERNAL_ERROR SetLastError(__MAD_INTERNAL_ERROR eError)
    {
        m_LastError = eError;
        return eError;
    }

    // 0x834A9D10
    void SetViewState(__MAD_VIEW_STATE eViewState)
    {
        m_eViewState = eViewState;
    }

    // 0x834A9D18
    void SetMediaDownloaded(int bMediaDownloaded)
    {
        m_bMediaDownloaded = bMediaDownloaded;
    }

    // 0x834A9D20
    int HasMediaDownloaded()
    {
        return m_bMediaDownloaded;
    }

    _MAD_Impression *GetImpression(int bReset);
#endif
};

// The library defines these two inline (the game's PDB type declares them without a body: the
// game called the library's inline COMDAT copies). On PC the game sees the bodies too, since
// clang drops an inline copy the library inlined everywhere (sk8_net calls GetName).

// 0x834A48F8
inline const char *CMassiveAdObjectSubscriber::GetName()
{
    return m_pName;
}

// 0x834A9D38
inline __MAD_INTERNAL_ERROR CMassiveAdObjectSubscriber::GetLastError()
{
    return m_LastError;
}

} // namespace MassiveAdClient3

#endif // MASSIVEADOBJECTSUBSCRIBER_H
