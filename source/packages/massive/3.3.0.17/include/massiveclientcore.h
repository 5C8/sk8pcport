// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 client core: the ad client singleton the game initializes, ticks and shuts down (package massive
/// 3.3.0.17).
/// The game's view is the PDB's: a class of 22 static functions (size 1). The library (mac3.lib, shipped without
/// debug info) compiled the same class with a base, a vtable and data members; that part, rebuilt from the binary
/// (layout, member names and the MASSIVE_LIBRARY switch are reconstructions), is compiled only with MASSIVE_LIBRARY,
/// which the library's sources get from pkgflags.json.

#ifndef MASSIVECLIENTCORE_H
#define MASSIVECLIENTCORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "massiveadobjectsubscriber.h"

#if defined(MASSIVE_LIBRARY)
    #include "RequestBuilder.h"
    #include "MassiveBenchmark.h"
    #include "MassiveCriticalSection.h"
    #include "MassiveTime.h"
    #include "MassiveList.h"
    #include "Flag.h"

    // Body of the shutdown thread (MassiveClientCore.cpp): ticks the client until the session is closed or the
    // timeout (milliseconds, passed as the parameter) expires.
    int ShutdownTick(void *pParam);
#endif

namespace MassiveAdClient3 {

#if defined(MASSIVE_LIBRARY)
class CMassiveThread;
class CMassiveZoneManager;
class CRequestObject;
#endif

/// Static interface of the ad client singleton: initialization, per-frame Tick, zones, sessions, memory hooks and
/// shutdown. In the library the singleton (296 bytes) is also the request builder of the locate service and session
/// requests and keeps the zones, the client clock and the server configuration flags.
class CMassiveClientCore
#if defined(MASSIVE_LIBRARY)
    : public CRequestBuilder
#endif
{
public:
    static CMassiveClientCore *Instance();

    static CMassiveClientCore *Initialize(__MAD_MASSIVE_INIT_STRUCT *);

    static int Shutdown(int, unsigned int);

    static int AbortShutdown();

    static const __MAD_INTERNAL_ERROR GetLastError();

    static const __MAD_STATE GetState();

    static const char *GetVersion();

    static void Log(__MASSIVE_ENUM_LOG_LEVEL, char *, char *, ...);

    static int Tick(int);

    static int SuspendAll();

    static int ResumeAll();

    static int FlushImpressions();

    static int EnterZone(const char *);

    static int ExitZone(const char *);

    static void SetMaxSendKBPS(unsigned short);

    static void SetMaxReceiveKBPS(unsigned short);

    static char *MPSessionCreate();

    static int MPSessionJoin(char *);

    static int MPSessionLeave();

    static void SetCustomMemoryFunctions(void *(*)(unsigned int), void (*)(void *));

    static int SetCustomMemoryBuffer(signed char *, int);

    static int ReleaseCustomMemoryBuffer();

#if defined(MASSIVE_LIBRARY)
    int ShutdownComplete();

    __MAD_INTERNAL_ERROR ZoneManagerRemove(CMassiveZoneManager *pZoneManager);

    const unsigned int GetMassivePlayerID();

    const char *GetSkuName();

    const int IsFlagSet(unsigned short uFlag);

    const int IsFlagSetInternal(unsigned short uFlag);

    const unsigned __int64 GetTime();

    const unsigned __int64 GetTimeTickLast();

    const unsigned __int64 GetTimeTickStart();

    CMassiveZoneManager *GetCurrentZone();

    void ClearCurrentZone();

    void AddBenchmarkData(unsigned int uSize, unsigned int uTime);

    void ResetBenchmarkData();

    const char *ZoneNameFind(const char *szZoneName);

    int ZoneNameAdd(const char *szZoneName);

    int ZoneNameRemove(const char *szZoneName);

private:
    CMassiveClientCore(__MAD_MASSIVE_INIT_STRUCT *pInitStruct);

    virtual ~CMassiveClientCore();

    int IsInitStructValid(__MAD_MASSIVE_INIT_STRUCT *pInitStruct);

    CMassiveZoneManager *ZoneManagerFind(const char *szZoneName);

    __MAD_INTERNAL_ERROR ZoneManagerAdd(const char *szZoneName);

    __MAD_INTERNAL_ERROR RequestSessionClose();

    __MAD_INTERNAL_ERROR RequestLocateService();

    __MAD_INTERNAL_ERROR RequestSessionOpen();

    __MAD_INTERNAL_ERROR HandleState();

    virtual void HandleResponse(CRequestObject *pRequest);

    virtual void HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError);

    friend int ::ShutdownTick(void *pParam);
    // CMassiveZoneManager::Tick sends m_Benchmark's totals with its zone requests (access reconstructed).
    friend class CMassiveZoneManager;

    static CMassiveClientCore *m_pInstance;
    static CMassiveThread *m_pShutdownThread;

    CMassiveBenchmark m_Benchmark;
    CMassiveCriticalSection m_CriticalSection;
    CMassiveTime m_Time;
    CFlag m_InternalFlags;                      // server configuration options and the client's own state bits
    CFlag m_ConfigFlags;                        // __MAD_CONFIG flags from the init struct
    unsigned __int64 m_uImpressionFlushTime;    // automatic impression flush period in ms, 0 = off
    unsigned __int64 m_uTimeLastFlush;
    unsigned __int64 m_uTimeTickLast;
    unsigned __int64 m_uTimeTickStart;
    char *m_szSkuName;
    char *m_szSkuVersion;
    int m_iUnused;                              // only cleared by the constructor; nothing in the binary reads it
    CMassiveList m_ZoneNames;                   // names (copies) of the zones the game may enter; empty = any
    CMassiveList m_ZoneManagers;
    CMassiveZoneManager *m_pCurrentZone;
#endif
};

} // namespace MassiveAdClient3

#endif // MASSIVECLIENTCORE_H
