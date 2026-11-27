// <xbox.h> for the PC build: the Xbox-only kernel / XAPI names the game and packages use.
//
// Each API family is implemented in port/platform/<family>.cpp, either for real or as a stub
// that logs once through SK8_STUB() (port/platform/include/sk8pc/stub.h).
//
//   family            file                    state
//   memory            platform/xmemory.cpp    real  (VirtualAlloc-backed "physical" memory)
//   threads           platform/xthread.cpp    real  (hardware-thread index -> affinity hint)
//   utility drive     platform/xstorage.cpp   stub  (no cache: partition)
//   XInput            platform/xinput.cpp     real  (XInput / SDL3 pads + keystrokes, sk8pc/input.h)
//   region / launch   platform/xsystem.cpp    real  (NA region, in-process launch data)
//   data
//
// Add declarations here as lanes need them; keep signatures identical to the XDK's so the
// calling code stays untouched.
#ifndef SK8_XDK_SHIM_XBOX_H
#define SK8_XDK_SHIM_XBOX_H

#include <stddef.h>
#if defined(_WIN32)
    #include <winsock2.h>
    #include <windows.h>
#else
    #include "sk8pc/win32_types.h"
#endif

// The XDK's <xbox.h> declares the XInput functions (XInputGetState, XInputGetKeystroke, ...).
#include <xinputdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

// ------------------------------------------------------------------------------------------
// Memory (xmemory.cpp)
// ------------------------------------------------------------------------------------------
// On the console XPhysicalAlloc returns physically contiguous memory that the GPU can address
// (addresses with the top bit set).  On PC "physical" is only a category: the memory comes
// from the OS virtual allocator and the ranges are remembered so that
// Sk8IsPhysicalAddress() can answer what the console code asked with `ptr & 0x80000000`.

#ifndef MAXULONG_PTR
    #define MAXULONG_PTR (~((ULONG_PTR)0))
#endif
#ifndef PAGE_WRITECOMBINE
    #define PAGE_WRITECOMBINE 0x400
#endif
#ifndef MEM_LARGE_PAGES
    #define MEM_LARGE_PAGES 0x20000000
#endif
#ifndef MEM_NOZERO
    #define MEM_NOZERO 0x00800000           // Xbox-only VirtualAlloc flag; ignored on PC
#endif
#ifndef MEM_16MB_PAGES
    #define MEM_16MB_PAGES 0x80000000       // Xbox-only; ignored on PC
#endif

// XPhysicalAlloc alignment selectors (the XDK values)
#define XALLOC_PHYSICAL_ALIGNMENT_DEFAULT 0x0
#define XALLOC_PHYSICAL_ALIGNMENT_4       0x2
#define XALLOC_PHYSICAL_ALIGNMENT_8       0x3
#define XALLOC_PHYSICAL_ALIGNMENT_16      0x4
#define XALLOC_PHYSICAL_ALIGNMENT_32      0x5
#define XALLOC_PHYSICAL_ALIGNMENT_64      0x6
#define XALLOC_PHYSICAL_ALIGNMENT_128     0x7
#define XALLOC_PHYSICAL_ALIGNMENT_256     0x8
#define XALLOC_PHYSICAL_ALIGNMENT_512     0x9
#define XALLOC_PHYSICAL_ALIGNMENT_1K      0xA
#define XALLOC_PHYSICAL_ALIGNMENT_2K      0xB
#define XALLOC_PHYSICAL_ALIGNMENT_4K      0xC
#define XALLOC_PHYSICAL_ALIGNMENT_8K      0xD
#define XALLOC_PHYSICAL_ALIGNMENT_16K     0xE
#define XALLOC_PHYSICAL_ALIGNMENT_32K     0xF

// XMemAlloc attribute word: the XDK bit layout (dwObjectType:13, dwHeapTracksAttributes:1,
// dwMustSucceed:1, dwFixedSize:1, dwAllocatorId:8, dwAlignment:4, dwMemoryProtect:2,
// dwZeroInitialize:1, dwMemoryType:1), built with MAKE_XALLOC_ATTRIBUTES.
#define XALLOC_MEMTYPE_HEAP_CACHEALIGNED 0
#define XALLOC_MEMTYPE_PHYSICAL          1
#define XALLOC_MEMPROTECT_WRITECOMBINE_LARGE_PAGES 0
#define XALLOC_MEMPROTECT_NOCACHE        1
#define XALLOC_MEMPROTECT_READWRITE      2
#define XALLOC_MEMPROTECT_WRITECOMBINE   3
#define XALLOC_ALIGNMENT_DEFAULT         0x0
#define XALLOC_ALIGNMENT_4               0x2
#define XALLOC_ALIGNMENT_8               0x3
#define XALLOC_ALIGNMENT_16              0x4
#define MAKE_XALLOC_ATTRIBUTES(ObjectType, HeapTracksAttributes, MustSucceed, FixedSize,     \
                               AllocatorId, Alignment, MemoryProtect, ZeroInitialize,        \
                               MemoryType)                                                    \
    ((DWORD)(((ObjectType) & 0x1FFF) | (((HeapTracksAttributes) & 1) << 13) |                 \
             (((MustSucceed) & 1) << 14) | (((FixedSize) & 1) << 15) |                        \
             (((AllocatorId) & 0xFF) << 16) | (((Alignment) & 0xF) << 24) |                   \
             (((MemoryProtect) & 3) << 28) | (((ZeroInitialize) & 1) << 30) |                 \
             (((DWORD)(MemoryType) & 1) << 31)))

// XMemAlloc allocator ids (dwAllocatorId field), the XDK values.
typedef enum _XALLOC_ALLOCATOR_IDS
{
    eXALLOCAllocatorId_GameMin = 0,
    eXALLOCAllocatorId_GameMax = 127,
    eXALLOCAllocatorId_MsReservedMin = 128,
    eXALLOCAllocatorId_D3D = 128,
    eXALLOCAllocatorId_D3DX,
    eXALLOCAllocatorId_XAUDIO,
    eXALLOCAllocatorId_XAPI,
    eXALLOCAllocatorId_XACT,
    eXALLOCAllocatorId_XBOXKERNEL,
    eXALLOCAllocatorId_XBDM,
    eXALLOCAllocatorId_XGRAPHICS,
    eXALLOCAllocatorId_XONLINE,
    eXALLOCAllocatorId_XVOICE,
    eXALLOCAllocatorId_XHV,
    eXALLOCAllocatorId_USB,
    eXALLOCAllocatorId_XMV,
    eXALLOCAllocatorId_SHADERCOMPILER,
    eXALLOCAllocatorId_XUI,
    eXALLOCAllocatorId_XASYNC,
    eXALLOCAllocatorId_XCAM,
    eXALLOCAllocatorId_XVIS,
    eXALLOCAllocatorId_XIME,
    eXALLOCAllocatorId_XFILECACHE,
    eXALLOCAllocatorId_XRN,
    eXALLOCAllocatorId_XMCORE,
    eXALLOCAllocatorId_XMASSIVE,
    eXALLOCAllocatorId_XAUDIO2,
    eXALLOCAllocatorId_XAVATAR,
    eXALLOCAllocatorId_XLSP,
    eXALLOCAllocatorId_D3DAlloc,
    eXALLOCAllocatorId_NUI,
    eXALLOCAllocatorId_MsReservedMax = 191,
    eXALLOCAllocatorId_MiddlewareReservedMin = 192,
    eXALLOCAllocatorId_MiddlewareReservedMax = 255
} XALLOC_ALLOCATOR_IDS;

LPVOID WINAPI XPhysicalAlloc(SIZE_T dwSize, ULONG_PTR ulPhysicalAddress, ULONG_PTR ulAlignment,
                             DWORD flProtect);
LPVOID WINAPI XPhysicalAllocEx(SIZE_T dwSize, ULONG_PTR ulLowestAcceptableAddress,
                               ULONG_PTR ulHighestAcceptableAddress, ULONG_PTR ulAlignment,
                               DWORD flProtect);
VOID   WINAPI XPhysicalFree(LPVOID lpAddress);
SIZE_T WINAPI XPhysicalSize(LPVOID lpAddress);
VOID   WINAPI XPhysicalProtect(LPVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect);

LPVOID WINAPI XMemAlloc(SIZE_T dwSize, DWORD dwAllocAttributes);
VOID   WINAPI XMemFree(PVOID pAddress, DWORD dwAllocAttributes);
SIZE_T WINAPI XMemSize(PVOID pAddress, DWORD dwAllocAttributes);

// The VMX-accelerated copies of the console are plain copies here.
PVOID  WINAPI XMemCpy(PVOID dest, const VOID* src, SIZE_T count);
PVOID  WINAPI XMemCpyStreaming(PVOID dest, const VOID* src, SIZE_T count);
PVOID  WINAPI XMemCpyStreaming_Cached(PVOID dest, const VOID* src, SIZE_T count);
PVOID  WINAPI XMemCpyStreaming_WriteCombined(PVOID dest, const VOID* src, SIZE_T count);
PVOID  WINAPI XMemSet(PVOID dest, INT c, SIZE_T count);
PVOID  WINAPI XMemSet128(PVOID dest, INT c, SIZE_T count);

// PC-only: nonzero if p lies inside memory handed out by XPhysicalAlloc / XPhysicalAllocEx.
// Replaces the console's address-map test (physical addresses have bit 31 set).
int Sk8IsPhysicalAddress(const void* p);

// ------------------------------------------------------------------------------------------
// Threads (xthread.cpp)
// ------------------------------------------------------------------------------------------
// Hardware thread indices 0..5 of the Xenon CPU (3 cores x 2 threads).  On PC the index is
// folded onto the host's logical processors as an *ideal processor* hint; it never pins.
DWORD WINAPI XSetThreadProcessor(HANDLE hThread, DWORD dwHardwareThread);

// Thread create / exit notifications (JuiceConsole's thread monitor). Stub: nothing is ever
// notified on PC.
typedef VOID (WINAPI *XTHREAD_NOTIFY_PROC)(BOOL fCreate);
typedef struct _XTHREAD_NOTIFICATION {
    LIST_ENTRY                          ListEntry;
    XTHREAD_NOTIFY_PROC                 pfnNotifyRoutine;
} XTHREAD_NOTIFICATION, *PXTHREAD_NOTIFICATION;
VOID  WINAPI XRegisterThreadNotifyRoutine(PXTHREAD_NOTIFICATION pThreadNotification, BOOL fRegister);

// Reboots the console into another title (no return there). Stub: logs and returns on PC.
VOID  WINAPI XLaunchNewImage(LPCSTR szImagePath, DWORD dwFlags);

// ------------------------------------------------------------------------------------------
// Region, launch data (xsystem.cpp; platform lane).  XGetVideoMode belongs to the graphics lane.
// ------------------------------------------------------------------------------------------
// The XDK spells the language query XTLGetLanguage (XGetLanguage is a macro for it there);
// languagemanager.cpp calls XTLGetLanguage.  XGetLanguage itself is declared with the user
// names (xonline.h).
#define XTLGetLanguage XGetLanguage

#define XC_CONSOLE_REGION_NA            0x00
#define XC_CONSOLE_REGION_ASIA          0x01
#define XC_CONSOLE_REGION_EUROPE        0x02
#define XC_CONSOLE_REGION_RESTOFWORLD   0x03
#define XC_CONSOLE_REGION_DEVKIT        0x7F
#define XC_GAME_REGION(region, subregion) ((XC_CONSOLE_REGION_##region << 8) | (subregion))
#define XC_GAME_REGION_NA_ALL           XC_GAME_REGION(NA, 0xFF)
#define XC_GAME_REGION_ASIA_ALL         XC_GAME_REGION(ASIA, 0xFF)
#define XC_GAME_REGION_ASIA_JAPAN       XC_GAME_REGION(ASIA, 0x01)
#define XC_GAME_REGION_ASIA_CHINA       XC_GAME_REGION(ASIA, 0x02)
#define XC_GAME_REGION_ASIA_REST        XC_GAME_REGION(ASIA, 0xFC)
#define XC_GAME_REGION_EUROPE_ALL       XC_GAME_REGION(EUROPE, 0xFF)
#define XC_GAME_REGION_EUROPE_AUNZ      XC_GAME_REGION(EUROPE, 0x01)
#define XC_GAME_REGION_EUROPE_REST      XC_GAME_REGION(EUROPE, 0xFE)
#define XC_GAME_REGION_RESTOFWORLD_ALL  XC_GAME_REGION(RESTOFWORLD, 0xFF)
#define XC_GAME_REGION_DEVKIT_ALL       XC_GAME_REGION(DEVKIT, 0xFF)
#define XC_GAME_REGION_MANUFACTURING    0x8000
#define XC_GAME_REGION_REGION(region)   (((region) & 0xFF00) >> 8)

// The region of the running title: North America (the sk8_na build; SK8_REGION overrides it
// with one of na / europe / asia / japan).
DWORD WINAPI XGetGameRegion(VOID);

// Launch data survives XLaunchNewImage on the console (invite-boot, reboot into the title).  On
// PC: kept in memory for the process (nothing is ever launched with data), so the size query
// reports ERROR_NOT_FOUND at boot as on a cold start.
#define MAX_LAUNCH_DATA_SIZE            1020
#define XLAUNCH_KEYWORD_DASH            NULL
#define XLAUNCH_KEYWORD_DEFAULT_APP     ""
#define XLAUNCH_KEYWORD_DASH_ARCADE     "XLNI_DASH_ARCADE"
#define XLAUNCH_FLAG_MATCH_MIN_VERSION  0x00010000
DWORD WINAPI XSetLaunchData(PVOID pLaunchData, DWORD dwLaunchDataSize);
DWORD WINAPI XGetLaunchDataSize(LPDWORD pdwLaunchDataSize);
DWORD WINAPI XGetLaunchData(PVOID pBuffer, DWORD dwBufferSize);

// ------------------------------------------------------------------------------------------
// Video mode (xvideo.cpp, graphics lane). PC: the render size of the renderer (stage 1: 1280x720,
// 16:9, 60 Hz); the window size is the platform layer's.
// ------------------------------------------------------------------------------------------
typedef struct _XVIDEO_MODE {
    DWORD dwDisplayWidth;
    DWORD dwDisplayHeight;
    BOOL  fIsInterlaced;
    BOOL  fIsWideScreen;
    BOOL  fIsHiDef;
    float RefreshRate;
    DWORD VideoStandard;
    DWORD Reserved[5];
} XVIDEO_MODE, *PXVIDEO_MODE;
#define XC_VIDEO_STANDARD_NTSC_M 1
#define XC_VIDEO_STANDARD_NTSC_J 2
#define XC_VIDEO_STANDARD_PAL_I  3
VOID  WINAPI XGetVideoMode(PXVIDEO_MODE pVideoMode);

// ------------------------------------------------------------------------------------------
// Utility drive / file cache (xstorage.cpp)
// ------------------------------------------------------------------------------------------
// XDK signatures: both return a Win32 error code (ERROR_SUCCESS = mounted / flushed).
DWORD WINAPI XMountUtilityDrive(BOOL fFormatClean, DWORD dwBytesPerCluster, SIZE_T dwFileCacheSize);
DWORD WINAPI XFlushUtilityDrive(void);

#ifdef __cplusplus
}
#endif

#endif // SK8_XDK_SHIM_XBOX_H
