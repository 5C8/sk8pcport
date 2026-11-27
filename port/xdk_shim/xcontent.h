// XContent (save-game packages, storage devices, device selector) and the profile settings of the
// XDK for the PC build.  Owner: save lane.  On the console these names are in <xbox.h> (XContent,
// XShowDeviceSelectorUI) and <xonline.h> (profile settings); here they live in their own header,
// included by <xtl.h> after <xonline.h> (they need XOVERLAPPED, XUID, XUSER_DATA).
//
// Implementation: port/platform/xcontent.cpp (packages as directories in the saves directory,
// --saves) and port/platform/xprofile.cpp (profile settings of the local user).  Behaviour:
//
//   * one storage device, XCONTENTDEVICETYPE_HDD, id 1 ("Hard Drive"): the saves directory.  Its
//     size and free space are the host volume's, capped below 4 GB (the game keeps them in 32-bit
//     fields); without a usable saves directory (--no-saves, or it cannot be created) there is no
//     device: XShowDeviceSelectorUI completes with ERROR_CANCELLED and the device calls return
//     ERROR_DEVICE_NOT_CONNECTED, as on a console without a hard drive or memory unit;
//   * the device selector shows nothing: it picks device 1 at once (cancelled when the device has
//     less free space than requested);
//   * a package is mounted under its root name ("rmcsave:"); the game's own CreateFileA /
//     FindFirstFileA calls on "<root>:\<file>" reach the package's files through the file guard
//     (sk8pc/fsguard.h).  Files opened for writing are staged and committed by XContentClose
//     (one rename per file), so a crash never leaves a half-written save behind;
//   * every call completes synchronously; with an XOVERLAPPED the call returns ERROR_IO_PENDING
//     and the overlapped is already complete (as the network lane's xonline.cpp does).
#ifndef SK8_XDK_SHIM_XCONTENT_H
#define SK8_XDK_SHIM_XCONTENT_H

#include <xonline.h>

#ifdef __cplusplus
extern "C" {
#endif

// ==========================================================================================
// <xbox.h>: XContent
// ==========================================================================================
#define XCONTENTTYPE_SAVEDGAME                      0x00000001
#define XCONTENTTYPE_MARKETPLACE                    0x00000002
#define XCONTENTTYPE_PUBLISHER                      0x00000003

#define XCONTENTFLAG_NONE                           0x00000000
#define XCONTENTFLAG_CREATENEW                      CREATE_NEW
#define XCONTENTFLAG_CREATEALWAYS                   CREATE_ALWAYS
#define XCONTENTFLAG_OPENEXISTING                   OPEN_EXISTING
#define XCONTENTFLAG_OPENALWAYS                     OPEN_ALWAYS
#define XCONTENTFLAG_TRUNCATEEXISTING               TRUNCATE_EXISTING

#define XCONTENTFLAG_NOPROFILE_TRANSFER             0x00000010
#define XCONTENTFLAG_NODEVICE_TRANSFER              0x00000020
#define XCONTENTFLAG_STRONG_SIGNED                  0x00000040
#define XCONTENTFLAG_ALLOWPROFILE_TRANSFER          0x00000080
#define XCONTENTFLAG_MOVEONLY_TRANSFER              0x00000800

#define XCONTENTFLAG_MANAGESTORAGE                  0x00000100
#define XCONTENTFLAG_FORCE_SHOW_UI                  0x00000200

#define XCONTENTFLAG_ENUM_EXCLUDECOMMON             0x00001000

#define XCONTENT_MAX_DISPLAYNAME_LENGTH 128
#define XCONTENT_MAX_FILENAME_LENGTH    42
#define XCONTENTDEVICE_MAX_NAME_LENGTH  27

typedef DWORD                           XCONTENTDEVICEID, *PXCONTENTDEVICEID;

#define XCONTENTDEVICE_ANY              ((XCONTENTDEVICEID)0)

typedef struct _XCONTENT_DATA
{
    XCONTENTDEVICEID                    DeviceID;
    DWORD                               dwContentType;
    WCHAR                               szDisplayName[XCONTENT_MAX_DISPLAYNAME_LENGTH];
    CHAR                                szFileName[XCONTENT_MAX_FILENAME_LENGTH];
} XCONTENT_DATA, *PXCONTENT_DATA;

typedef DWORD                           XCONTENTDEVICETYPE, *PXCONTENTDEVICETYPE;

#define XCONTENTDEVICETYPE_HDD          ((XCONTENTDEVICETYPE)1)
#define XCONTENTDEVICETYPE_MU           ((XCONTENTDEVICETYPE)2)

typedef struct _XDEVICE_DATA
{
    XCONTENTDEVICEID                    DeviceID;
    XCONTENTDEVICETYPE                  DeviceType;
    ULONGLONG                           ulDeviceBytes;
    ULONGLONG                           ulDeviceFreeBytes;
    WCHAR                               wszFriendlyName[XCONTENTDEVICE_MAX_NAME_LENGTH];
} XDEVICE_DATA, *PXDEVICE_DATA;

#define XCONTENT_NONE                   0x00000000
#define XCONTENT_CREATED_NEW            0x00000001
#define XCONTENT_OPENED_EXISTING        0x00000002

DWORD WINAPI XContentCreate(DWORD dwUserIndex, LPCSTR szRootName, CONST XCONTENT_DATA* pContentData,
                            DWORD dwContentFlags, PDWORD pdwDisposition, PDWORD pdwLicenseMask,
                            PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentCreateEx(DWORD dwUserIndex, LPCSTR szRootName, CONST XCONTENT_DATA* pContentData,
                              DWORD dwContentFlags, PDWORD pdwDisposition, PDWORD pdwLicenseMask,
                              SIZE_T dwFileCacheSize, ULARGE_INTEGER uliContentSize,
                              PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentDelete(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentClose(LPCSTR szRootName, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentFlush(LPCSTR szRootName, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentSetThumbnail(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData,
                                  CONST BYTE* pbThumbnail, DWORD cbThumbnail, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentGetThumbnail(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData,
                                  PBYTE pbThumbnail, PDWORD pcbThumbnail, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentGetCreator(DWORD dwUserIndex, CONST XCONTENT_DATA* pContentData,
                                PBOOL pfUserIsCreator, PXUID pxuid, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentGetLicenseMask(PDWORD pdwLicenseMask, PXOVERLAPPED pOverlapped);
ULONGLONG WINAPI XContentCalculateSize(ULONGLONG cbData, DWORD cDirectories);
DWORD WINAPI XContentGetDeviceState(XCONTENTDEVICEID DeviceID, PXOVERLAPPED pOverlapped);
DWORD WINAPI XContentGetDeviceData(XCONTENTDEVICEID DeviceID, PXDEVICE_DATA pDeviceData);
DWORD WINAPI XContentGetDeviceName(XCONTENTDEVICEID DeviceID, LPWSTR wszName, DWORD cchName);
DWORD WINAPI XContentCreateEnumerator(DWORD dwUserIndex, XCONTENTDEVICEID DeviceID, DWORD dwContentType,
                                      DWORD dwContentFlags, DWORD cItem, PDWORD pcbBuffer, PHANDLE phEnum);

DWORD WINAPI XShowDeviceSelectorUI(DWORD dwUserIndex, DWORD dwContentType, DWORD dwContentFlags,
                                   ULARGE_INTEGER uliBytesRequested, PXCONTENTDEVICEID pDeviceID,
                                   PXOVERLAPPED pOverlapped);

// PC-only: XEnumerate (xonline.cpp) hands content enumerators to this first.  Returns nonzero and
// sets *pResult when hEnum is an XContentCreateEnumerator handle.
int Sk8XContentEnumerate(HANDLE hEnum, PVOID pvBuffer, DWORD cbBuffer, PDWORD pcItemsReturned,
                         PXOVERLAPPED pOverlapped, DWORD* pResult);

// ==========================================================================================
// <xonline.h>: profile settings
// ==========================================================================================
#define XPROFILE_SETTING_MAX_SIZE               1000
#define XPROFILE_SETTING_MAX_PICTURE_KEY_PATH   100
#define XPROFILE_SETTING_MAX_GAMERCARD_MOTTO    (22 * sizeof(WCHAR))

#define XPROFILEID(type, size, id)              (((type & 0xf) << 28) | ((size & 0xfff) << 16) | (id & 0x3fff))

// readable and writable by titles
#define XPROFILE_OPTION_CONTROLLER_VIBRATION                XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          3)
#define XPROFILE_TITLE_SPECIFIC1                            XPROFILEID( XUSER_DATA_TYPE_BINARY,     XPROFILE_SETTING_MAX_SIZE,  0x3FFF)
#define XPROFILE_TITLE_SPECIFIC2                            XPROFILEID( XUSER_DATA_TYPE_BINARY,     XPROFILE_SETTING_MAX_SIZE,  0x3FFE)
#define XPROFILE_TITLE_SPECIFIC3                            XPROFILEID( XUSER_DATA_TYPE_BINARY,     XPROFILE_SETTING_MAX_SIZE,  0x3FFD)

// readable by titles
#define XPROFILE_GAMER_YAXIS_INVERSION                      XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          2)
#define XPROFILE_GAMERCARD_ZONE                             XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          4)
#define XPROFILE_GAMERCARD_REGION                           XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          5)
#define XPROFILE_GAMERCARD_CRED                             XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          6)
#define XPROFILE_GAMERCARD_REP                              XPROFILEID( XUSER_DATA_TYPE_FLOAT,      sizeof(DWORD),          11)
#define XPROFILE_OPTION_VOICE_MUTED                         XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          12)
#define XPROFILE_OPTION_VOICE_THRU_SPEAKERS                 XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          13)
#define XPROFILE_OPTION_VOICE_VOLUME                        XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          14)
#define XPROFILE_GAMERCARD_PICTURE_KEY                      XPROFILEID( XUSER_DATA_TYPE_UNICODE,    XPROFILE_SETTING_MAX_PICTURE_KEY_PATH,  15)
#define XPROFILE_GAMERCARD_MOTTO                            XPROFILEID( XUSER_DATA_TYPE_UNICODE,    XPROFILE_SETTING_MAX_GAMERCARD_MOTTO,   17)
#define XPROFILE_GAMERCARD_TITLES_PLAYED                    XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          18)
#define XPROFILE_GAMERCARD_ACHIEVEMENTS_EARNED              XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          19)
#define XPROFILE_GAMER_DIFFICULTY                           XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          21)
#define XPROFILE_GAMER_CONTROL_SENSITIVITY                  XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          24)
#define XPROFILE_GAMER_PREFERRED_COLOR_FIRST                XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          29)
#define XPROFILE_GAMER_PREFERRED_COLOR_SECOND               XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          30)
#define XPROFILE_GAMER_ACTION_AUTO_AIM                      XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          34)
#define XPROFILE_GAMER_ACTION_AUTO_CENTER                   XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          35)
#define XPROFILE_GAMER_ACTION_MOVEMENT_CONTROL              XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          36)
#define XPROFILE_GAMER_RACE_TRANSMISSION                    XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          38)
#define XPROFILE_GAMER_RACE_CAMERA_LOCATION                 XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          39)
#define XPROFILE_GAMER_RACE_BRAKE_CONTROL                   XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          40)
#define XPROFILE_GAMER_RACE_ACCELERATOR_CONTROL             XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          41)
#define XPROFILE_GAMERCARD_TITLE_CRED_EARNED                XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          56)
#define XPROFILE_GAMERCARD_TITLE_ACHIEVEMENTS_EARNED        XPROFILEID( XUSER_DATA_TYPE_INT32,      sizeof(DWORD),          57)

#define XUserGetProfileSettingMaxSize(dwSettingId)  ((dwSettingId & 0x0fff0000) >> 16)
#define XUserGetProfileSettingType(dwSettingId)     ((BYTE)((dwSettingId & 0xf0000000) >> 28))
#define XUserGetProfileSettingId(dwSettingId)       ((dwSettingId) & 0x3fff)

typedef enum _XUSER_PROFILE_SOURCE
{
    XSOURCE_NO_VALUE = 0,
    XSOURCE_DEFAULT,
    XSOURCE_TITLE,
    XSOURCE_PERMISSION_DENIED,
} XUSER_PROFILE_SOURCE;

typedef struct _XUSER_PROFILE_SETTING
{
    XUSER_PROFILE_SOURCE    source;
    union
    {
        DWORD               dwUserIndex;    // after a local read
        XUID                xuid;           // after an online read
    } user;
    DWORD                   dwSettingId;
    XUSER_DATA              data;
} XUSER_PROFILE_SETTING, *PXUSER_PROFILE_SETTING;

typedef struct _XUSER_READ_PROFILE_SETTING_RESULT
{
    DWORD                  dwSettingsLen;
    XUSER_PROFILE_SETTING *pSettings;
} XUSER_READ_PROFILE_SETTING_RESULT, *PXUSER_READ_PROFILE_SETTING_RESULT;

DWORD WINAPI XUserWriteProfileSettings(DWORD dwUserIndex, DWORD dwNumSettings,
                                       const PXUSER_PROFILE_SETTING pSettings, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XUserReadProfileSettings(DWORD dwTitleId, DWORD dwUserIndex, DWORD dwNumSettingIds,
                                      const DWORD* pdwSettingIds, DWORD* pcbResults,
                                      PXUSER_READ_PROFILE_SETTING_RESULT pResults, PXOVERLAPPED pXOverlapped);
DWORD WINAPI XUserReadProfileSettingsByXuid(DWORD dwTitleId, DWORD dwUserIndexRequester, DWORD dwNumFor,
                                            const XUID* pxuidFor, DWORD dwNumSettingIds,
                                            const DWORD* pdwSettingIds, DWORD* pcbResults,
                                            PXUSER_READ_PROFILE_SETTING_RESULT pResults,
                                            PXOVERLAPPED pXOverlapped);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XCONTENT_H
