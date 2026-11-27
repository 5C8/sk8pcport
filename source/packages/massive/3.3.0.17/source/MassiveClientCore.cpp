// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 client core: initialization, the per-frame tick and its connection state machine, zones,
/// multiplayer sessions and shutdown of the ad client.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).
///
/// The client state (CMassiveBaseObject::m_eState) is a __MAD_STATE, whose names come from the game's PDB; the
/// library's state machine uses the values in its own way: STATE_NOT_CONNECTED (5) and STATE_OPEN_SESSION (8) send
/// the locate service request, STATE_LOCATE_SERVICE (6) means the server asked the client to shut down, a located
/// service sets STATE_CONNECTED (10), which opens the session, an open session sets STATE_EXITZONE (13), and
/// STATE_ENTERZONE (11) / STATE_ENTERZONE_REQUEST (12) wait for a closed session to create / join a multiplayer one.

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <xtl.h>

#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "MassiveSystem.h"
#include "MassiveThread.h"
#include "MassiveListNode.h"
#include "MassiveMemoryManager.h"
#include "MassiveZoneManager.h"
#include "AddressIndexPair.h"
#include "Log.h"
#include "NetworkManager.h"
#include "RequestManager.h"
#include "RequestObject.h"
#include "RequestLocateService.h"
#include "RequestOpenSession.h"
#include "RequestCloseSession.h"

#define MASSIVE_CLIENT_VERSION "3.3.0.17"

// Address of the locate service, the first server the client talks to (index 1 of the address list).
static char *DEFAULT_LOCATE_SERVER = "locate.madserver.net";

namespace MassiveAdClient3 {

enum
{
    kMaxSkuLength = 256,                // longest SKU name or version IsInitStructValid accepts
    kLogBufferSize = 512,
    kStateMessageSize = 64,
    kMaxTickInterval = 1000,            // ms between ticks before MAX Time between Ticks is reported
    kMinTickInterval = 1,               // ms that must pass between two ticks
    kShutdownTickSleep = 10,            // ms the shutdown loop sleeps between ticks
    kShutdownTimeLimit = 10000,         // ms after which the shutdown loop gives up even without a timeout
    kDNSShutdownWait = 30,
    kMinutesToMilliseconds = 60000,
    kLocateServerIndex = 1
};

// m_InternalFlags: the server configuration options of the locate service response, plus the client's own bits.
enum
{
    kFlagServerShutdownClient = 0x0001, // server option: shut the client down
    kFlagServerNoImpressions = 0x0004,  // server option: impressions disabled
    kFlagTickTooLate = 0x0400,          // the last tick came more than kMaxTickInterval after the one before
    kFlagShutdownAborted = 0x0800       // AbortShutdown was called while the shutdown thread runs
};

CMassiveClientCore *CMassiveClientCore::m_pInstance;
CMassiveThread *CMassiveClientCore::m_pShutdownThread;

/**
 \brief The client singleton.
 \return The instance, NULL before Initialize and after shutdown.
*/
// 0x834A5340
CMassiveClientCore *CMassiveClientCore::Instance()
{
    return m_pInstance;
}

/**
 \brief Ends the shutdown: shuts down the network, request manager and system objects, deletes the shutdown thread
        and the client.
 \return The result of CMassiveSystem::Shutdown (0 if there was no client).
*/
// 0x834A5350
int CMassiveClientCore::ShutdownComplete()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Shutdown AdClient Library - Complete");

    CNetworkManager::Shutdown();
    CRequestManager::Shutdown();
    int result = CMassiveSystem::Shutdown();

    if (m_pShutdownThread != NULL)
    {
        delete m_pShutdownThread;
        m_pShutdownThread = NULL;
    }

    if (m_pInstance != NULL)
    {
        delete m_pInstance;
        m_pInstance = NULL;
    }

    return result;
}

/**
 \brief Stops a shutdown that runs in the shutdown thread (the thread sees the flag and stops ticking).
 \return 1 if a shutdown was aborted, else 0 (the error is set when no shutdown runs).
*/
// 0x834A5418
int CMassiveClientCore::AbortShutdown()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::AbortShutdown"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::AbortShutdown");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (m_pShutdownThread == NULL)
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::AbortShutdown");
        return m_pInstance->SetLastError(MAD_INTERNAL_CORE_SHUTDOWN_INVALID, "Nothing to Abort, not in shut down");
    }

    CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Aborting Shutdown");
    m_pInstance->m_InternalFlags.SetFlag(kFlagShutdownAborted);
    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::AbortShutdown");
    return 1;
}

/**
 \brief Writes a formatted line to the client log, under the client's lock.
 \param eLevel    Log level of the line.
 \param szModule  Module name shown in the line.
 \param szFormat  printf format of the message.
*/
// 0x834A5530
void CMassiveClientCore::Log(__MASSIVE_ENUM_LOG_LEVEL eLevel, char *szModule, char *szFormat, ...)
{
    if (m_pInstance == NULL)
    {
        return;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::Log"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::Log");
        return;
    }

    char szMessage[kLogBufferSize];
    va_list args;
    va_start(args, szFormat);
    vsnprintf(szMessage, kLogBufferSize, szFormat, args);
    va_end(args);

    // The formatted message goes to CLog::Log as its format.
    CLog::Log(eLevel, szModule, szMessage);
    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Log");
}

/**
 \brief Suspends the current zone and all requests (the game pauses).
 \return 1 if the client was ready and is now paused, else 0.
*/
// 0x834A55F0
int CMassiveClientCore::SuspendAll()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::SuspendAll"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::SuspendAll");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!m_pInstance->IsState(STATE_READY))
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::SuspendAll");
        return 0;
    }

    if (m_pInstance->m_pCurrentZone != NULL && !m_pInstance->m_pCurrentZone->Suspend())
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::SuspendAll");
        return 0;
    }

    int result;
    if (CRequestManager::Instance()->SuspendAll() != MAD_INTERNAL_SUCCESS)
    {
        result = 0;
    }
    else
    {
        result = 1;
        m_pInstance->SetState(STATE_PAUSED);
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::SuspendAll");
    return result;
}

/**
 \brief Resumes the current zone and all requests after SuspendAll.
 \return 1 if the client was paused and is now ready, else 0.
*/
// 0x834A56F8
int CMassiveClientCore::ResumeAll()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::ResumeAll"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::ResumeAll");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!m_pInstance->IsState(STATE_PAUSED))
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::ResumeAll");
        return 0;
    }

    if (m_pInstance->m_pCurrentZone != NULL && !m_pInstance->m_pCurrentZone->Resume())
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::ResumeAll");
        return 0;
    }

    int result;
    if (CRequestManager::Instance()->ResumeAll() != MAD_INTERNAL_SUCCESS)
    {
        result = 0;
    }
    else
    {
        result = 1;
        m_pInstance->SetState(STATE_READY);
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::ResumeAll");
    return result;
}

/**
 \brief Checks the init struct: present, with a SKU name and version of at most kMaxSkuLength characters.
 \param pInitStruct  The game's init struct.
 \return             1 if valid, else 0 (and the error is set).
*/
// 0x834A5800
int CMassiveClientCore::IsInitStructValid(__MAD_MASSIVE_INIT_STRUCT *pInitStruct)
{
    __MAD_INTERNAL_ERROR eError;

    if (pInitStruct == NULL)
    {
        eError = SetLastError(MAD_INTERNAL_CORE_INVALID_INITSTRUCT, "InitStruct: NULL\n");
    }
    else if (pInitStruct->szSku == NULL || !IsValidString(pInitStruct->szSku)
             || strlen(pInitStruct->szSku) > kMaxSkuLength)
    {
        eError = SetLastError(MAD_INTERNAL_CORE_INVALID_SKU, "InitStruct: Invalid SKU\n");
    }
    else if (pInitStruct->szSkuVersion == NULL || !IsValidString(pInitStruct->szSkuVersion)
             || strlen(pInitStruct->szSkuVersion) > kMaxSkuLength)
    {
        eError = SetLastError(MAD_INTERNAL_CORE_INVALID_SKU_VERSION, "InitStruct: Invalid SKU Version\n");
    }
    else
    {
        return 1;
    }

    return eError == MAD_INTERNAL_SUCCESS;
}

/**
 \brief Finds the zone manager of a zone.
 \param szZoneName  Name of the zone.
 \return            The zone manager, NULL if there is none (or the name is invalid).
*/
// 0x834A58D8
CMassiveZoneManager *CMassiveClientCore::ZoneManagerFind(const char *szZoneName)
{
    if (!IsValidString(szZoneName))
    {
        SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        return NULL;
    }

    // The length is computed and not used.
    strlen(szZoneName);

    for (m_ZoneManagers.GoToStart(); m_ZoneManagers.GetCurr() != NULL; m_ZoneManagers.GoToNext())
    {
        if (CompareStrings(szZoneName, ((CMassiveZoneManager *)m_ZoneManagers.GetCurrData())->GetName()) == 0)
        {
            return (CMassiveZoneManager *)m_ZoneManagers.GetCurrData();
        }
    }

    return NULL;
}

/**
 \brief Creates the zone manager of a zone, adds it to the list and makes it the current zone.
 \param szZoneName  Name of the zone.
 \return            MAD_INTERNAL_SUCCESS, MAD_INTERNAL_ZONE_INVALID_NAME or MAD_INTERNAL_MEMORY_ERROR.
*/
// 0x834A5970
__MAD_INTERNAL_ERROR CMassiveClientCore::ZoneManagerAdd(const char *szZoneName)
{
    if (!IsValidString(szZoneName))
    {
        SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        return MAD_INTERNAL_ZONE_INVALID_NAME;
    }

    CMassiveZoneManager *pZoneManager = new CMassiveZoneManager(szZoneName);
    if (pZoneManager == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CMassiveZoneManager.  Zone: %s",
                  szZoneName);
        m_pInstance->SetState(STATE_ERROR);
        return MAD_INTERNAL_MEMORY_ERROR;
    }

    m_ZoneManagers.Append(new CMassiveListNode(pZoneManager));
    m_pCurrentZone = pZoneManager;
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Removes a zone manager from the list and deletes it.
 \param pZoneManager  The zone manager.
 \return              MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_ZONE_INVALID_NAME if it is not listed.
*/
// 0x834A5A48
__MAD_INTERNAL_ERROR CMassiveClientCore::ZoneManagerRemove(CMassiveZoneManager *pZoneManager)
{
    if (pZoneManager != NULL)
    {
        if (pZoneManager == m_pCurrentZone)
        {
            m_pCurrentZone = NULL;
        }

        for (m_ZoneManagers.GoToStart(); m_ZoneManagers.GetCurr() != NULL; m_ZoneManagers.GoToNext())
        {
            if (m_ZoneManagers.GetCurrData() == pZoneManager)
            {
                m_ZoneManagers.Remove(m_ZoneManagers.GetCurrData(), 1);
                delete pZoneManager;
                return MAD_INTERNAL_SUCCESS;
            }
        }
    }

    return SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
}

/**
 \brief The library version.
 \return "3.3.0.17".
*/
// 0x834A5B08
const char *CMassiveClientCore::GetVersion()
{
    return MASSIVE_CLIENT_VERSION;
}

/**
 \brief The client's last error.
 \return The error, MAD_INTERNAL_CORE_NOT_INITIALIZED without a client.
*/
// 0x834A5B18
const __MAD_INTERNAL_ERROR CMassiveClientCore::GetLastError()
{
    if (m_pInstance != NULL)
    {
        return m_pInstance->m_LastError;
    }
    return MAD_INTERNAL_CORE_NOT_INITIALIZED;
}

/**
 \brief The client's state.
 \return The state, STATE_ERROR without a client.
*/
// 0x834A5B38
const __MAD_STATE CMassiveClientCore::GetState()
{
    if (m_pInstance != NULL)
    {
        return m_pInstance->m_eState;
    }
    return STATE_ERROR;
}

// 0x834A5B58
const unsigned int CMassiveClientCore::GetMassivePlayerID()
{
    return CRequestObject::GetMassivePlayerID();
}

// 0x834A5B68
const char *CMassiveClientCore::GetSkuName()
{
    return m_szSkuName;
}

/**
 \brief Tests __MAD_CONFIG flags the game passed to Initialize.
 \param uFlag  The flags.
 \return       Nonzero if any of them is set.
*/
// 0x834A5B70
const int CMassiveClientCore::IsFlagSet(unsigned short uFlag)
{
    return m_ConfigFlags.IsFlag(uFlag);
}

/**
 \brief Tests server configuration / internal flags.
 \param uFlag  The flags.
 \return       Nonzero if any of them is set.
*/
// 0x834A5B90
const int CMassiveClientCore::IsFlagSetInternal(unsigned short uFlag)
{
    return m_InternalFlags.IsFlag(uFlag);
}

/**
 \brief The client clock (server time).
 \return Milliseconds.
*/
// 0x834A5BB0
const unsigned __int64 CMassiveClientCore::GetTime()
{
    return m_Time.GetTime();
}

// 0x834A5BB8
const unsigned __int64 CMassiveClientCore::GetTimeTickLast()
{
    return m_uTimeTickLast;
}

// 0x834A5BC0
const unsigned __int64 CMassiveClientCore::GetTimeTickStart()
{
    return m_uTimeTickStart;
}

// 0x834A5BC8
CMassiveZoneManager *CMassiveClientCore::GetCurrentZone()
{
    return m_pCurrentZone;
}

// 0x834A5BD0
void CMassiveClientCore::ClearCurrentZone()
{
    m_pCurrentZone = NULL;
}

/**
 \brief Adds a completed download to the benchmark totals.
 \param uSize  Data length of the download.
 \param uTime  Download time.
*/
// 0x834A5BE0
void CMassiveClientCore::AddBenchmarkData(unsigned int uSize, unsigned int uTime)
{
    m_Benchmark.AddData(uSize, uTime);
}

// 0x834A5BE8
void CMassiveClientCore::ResetBenchmarkData()
{
    m_Benchmark.Reset();
}

/**
 \brief Finds a zone name in the list of zones the game may enter.
 \param szZoneName  Name of the zone (case is ignored).
 \return            The listed copy of the name, NULL if not listed.
*/
// 0x834A5BF0
const char *CMassiveClientCore::ZoneNameFind(const char *szZoneName)
{
    if (szZoneName != NULL)
    {
        // The length is computed and not used.
        strlen(szZoneName);

        for (m_ZoneNames.GoToStart(); m_ZoneNames.GetCurr() != NULL; m_ZoneNames.GoToNext())
        {
            if (CompareStrings(szZoneName, (const char *)m_ZoneNames.GetCurrData()) == 0)
            {
                return (const char *)m_ZoneNames.GetCurrData();
            }
        }
    }

    return NULL;
}

/**
 \brief Adds a copy of a zone name to the list of zones the game may enter.
 \param szZoneName  Name of the zone.
 \return            1 if added, 0 if already listed or out of memory.
*/
// 0x834A5C68
int CMassiveClientCore::ZoneNameAdd(const char *szZoneName)
{
    if (ZoneNameFind(szZoneName) != NULL)
    {
        return 0;
    }

    unsigned int uSize = strlen(szZoneName) + 1;
    char *szName = (char *)InternalMalloc(uSize);
    if (szName == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, NULL, "ALLOCATION Failed for pName");
        SetLastError(MAD_INTERNAL_MEMORY_ERROR);
        SetState(STATE_ERROR);
        return 0;
    }

    strncpy(szName, szZoneName, uSize);
    m_ZoneNames.Append(new CMassiveListNode(szName));
    return 1;
}

/**
 \brief Removes a zone name from the list and frees its copy.
 \param szZoneName  Name of the zone (case is ignored).
 \return            1 if removed, 0 if not listed.
*/
// 0x834A5D38
int CMassiveClientCore::ZoneNameRemove(const char *szZoneName)
{
    // The length is computed and not used.
    strlen(szZoneName);

    for (m_ZoneNames.GoToStart(); m_ZoneNames.GetCurr() != NULL; m_ZoneNames.GoToNext())
    {
        if (CompareStrings(szZoneName, (const char *)m_ZoneNames.GetCurrData()) == 0)
        {
            InternalFree(m_ZoneNames.GetCurrData());
            m_ZoneNames.Remove(m_ZoneNames.GetCurr(), 1);
            return 1;
        }
    }

    return 0;
}

/**
 \brief Limits the network send rate.
 \param uKBPS  Kilobytes per second.
*/
// 0x834A5DD0
void CMassiveClientCore::SetMaxSendKBPS(unsigned short uKBPS)
{
    if (m_pInstance != NULL)
    {
        CNetworkManager::Instance()->SetMaxSendKBPS(uKBPS);
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Setting Max Send KBPS: %d", uKBPS);
    }
}

/**
 \brief Limits the network receive rate.
 \param uKBPS  Kilobytes per second.
*/
// 0x834A5E10
void CMassiveClientCore::SetMaxReceiveKBPS(unsigned short uKBPS)
{
    if (m_pInstance != NULL)
    {
        CNetworkManager::Instance()->SetMaxReceiveKBPS(uKBPS);
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Setting Max Receive KBPS: %d", uKBPS);
    }
}

/**
 \brief Sends the impressions of the current zone to the server.
 \return 1 if the zone reported them, else 0 (impressions disabled by the server, client not ready or shutting
         down, no zone, or the zone not ready).
*/
// 0x834A5E50
int CMassiveClientCore::FlushImpressions()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::FlushImpressions"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::FlushImpressions");
        return 0;
    }

    if (m_pInstance->m_InternalFlags.IsFlag(kFlagServerNoImpressions))
    {
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Server Configuration: Impressions Disabled");
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::FlushImpressions");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (m_pInstance->m_eState != STATE_READY && m_pInstance->m_eState != STATE_SHUTDOWN)
    {
        CLog::Log(LOG_LEVEL_WARNING, m_pInstance->m_szModuleName, "Failed Impression Flush: Invalid Client State: %d",
                  m_pInstance->m_eState);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::FlushImpressions");
        return 0;
    }

    if (m_pInstance->m_pCurrentZone == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "Failed Impression Flush: Invalid Zone");
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::FlushImpressions");
        return 0;
    }

    int result;
    if (m_pInstance->m_pCurrentZone->GetState() != STATE_READY)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "Failed Impression Flush: Invalid Zone State: %d",
                  m_pInstance->m_pCurrentZone->GetState());
        result = 0;
    }
    else
    {
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Flushing Impressions");
        m_pInstance->m_pCurrentZone->ReportImpressions();
        result = 1;
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::FlushImpressions");
    return result;
}

/**
 \brief Creates and submits the close session request.
 \return MAD_INTERNAL_SUCCESS, or the error (also set when there is no session or no memory).
*/
// 0x834A5FB0
__MAD_INTERNAL_ERROR CMassiveClientCore::RequestSessionClose()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (CRequestObject::GetMassiveSessionID() == 0)
    {
        return m_pInstance->SetLastError(MAD_INTERNAL_CORE_FAILED_CLOSE_SESSION, "No Session to Close");
    }

    CRequestCloseSession *pRequest = new CRequestCloseSession();
    if (pRequest == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CRequestCloseSession");
        m_pInstance->SetState(STATE_ERROR);
        return m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
    }

    __MAD_INTERNAL_ERROR eError = pRequest->CreateRequest(this);
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Create CloseSession Request: %d", eError);
    }

    eError = pRequest->Submit();
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Submit CloseSession Request: %d", eError);
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Creates and submits the locate service request (SKU name and version).
 \return MAD_INTERNAL_SUCCESS, or the error.
*/
// 0x834A60D8
__MAD_INTERNAL_ERROR CMassiveClientCore::RequestLocateService()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    CRequestLocateService *pRequest = new CRequestLocateService();
    if (pRequest == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CRequestLocateService");
        m_pInstance->SetState(STATE_ERROR);
        return m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
    }

    __MAD_INTERNAL_ERROR eError = pRequest->CreateRequest(this, m_szSkuName, m_szSkuVersion);
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Create LocateService Request: %d", eError);
    }

    eError = pRequest->Submit();
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Submit LocateService Request: %d", eError);
    }

    SetState(STATE_OPEN_SESSION);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief A locate service or session request failed: logs it and puts the client in the error state.
 \param pRequest  The request.
 \param eError    Why it failed.
*/
// 0x834A61E8
void CMassiveClientCore::HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    switch (pRequest->GetRequestType())
    {
    case REQUEST_TYPE_LOCATE_SERVICE:
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Failed To Locate Service with Server!");
        SetLastError(MAD_INTERNAL_CORE_FAILED_LOCATE_SERVICE);
        SetState(STATE_ERROR);
        break;

    case REQUEST_TYPE_OPEN_SESSION:
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Failed To Open Session with Server!");
        SetLastError(MAD_INTERNAL_CORE_FAILED_OPEN_SESSION);
        SetState(STATE_ERROR);
        break;

    case REQUEST_TYPE_CLOSE_SESSION:
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Failed To Close Session with Server!");
        SetLastError(MAD_INTERNAL_CORE_FAILED_CLOSE_SESSION);
        SetState(STATE_ERROR);
        break;
    }

    RemoveFromRequestCollection(pRequest);
}

/**
 \brief Replaces the allocation hooks every library class allocates through.
 \param pMalloc  Allocation function.
 \param pFree    Free function.
*/
// 0x834A6318
void CMassiveClientCore::SetCustomMemoryFunctions(void *(*pMalloc)(unsigned int), void (*pFree)(void *))
{
    InternalMalloc = pMalloc;
    InternalFree = pFree;
}

/**
 \brief Makes the library allocate from a buffer of the game's (only before Initialize).
 \param pBuffer  The buffer.
 \param iSize    Its size in bytes.
 \return         The result of CMassiveMemoryManager::Initialize, 0 if the client already exists.
*/
// 0x834A6330
int CMassiveClientCore::SetCustomMemoryBuffer(signed char *pBuffer, int iSize)
{
    if (m_pInstance != NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName,
                  "Already initialized, can't SetCustomMemoryBuffer.  Using global heap for all allocations...");
        return 0;
    }

    return CMassiveMemoryManager::Initialize(pBuffer, iSize);
}

// 0x834A6380
int CMassiveClientCore::ReleaseCustomMemoryBuffer()
{
    return CMassiveMemoryManager::Shutdown();
}

/**
 \brief Creates the client: opens the log, checks and keeps the init struct's settings and starts the clock.
 \param pInitStruct  The game's init struct.
*/
// 0x834A63D8
CMassiveClientCore::CMassiveClientCore(__MAD_MASSIVE_INIT_STRUCT *pInitStruct)
    : CRequestBuilder("CMassiveClientCore")
    , m_CriticalSection("CMassiveClientCore")
{
    m_uTimeLastFlush = 0;
    m_uTimeTickLast = 0;
    m_uTimeTickStart = 0;
    m_iUnused = 0;
    m_uImpressionFlushTime = 0;
    m_szSkuName = NULL;
    m_szSkuVersion = NULL;
    m_pCurrentZone = NULL;
    m_pInstance = this;
    m_InternalFlags.ResetFlags();
    m_ConfigFlags.ResetFlags();

    CLog::Initialize(pInitStruct, DEFAULT_LOG_NAME);

    if (pInitStruct != NULL && pInitStruct->eLogLevelFile > LOG_LEVEL_NONE)
    {
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Initialized AdClient library Version: %s", MASSIVE_CLIENT_VERSION);
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Startup flags are 0x%x", pInitStruct->u_libraryConfigFlags);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Log Initialized");
    }

    if (!IsInitStructValid(pInitStruct))
    {
        SetState(STATE_ERROR);
    }
    else
    {
        m_ConfigFlags.SetFlag(pInitStruct->u_libraryConfigFlags);
        m_szSkuName = pInitStruct->szSku;
        m_szSkuVersion = pInitStruct->szSkuVersion;
        m_uImpressionFlushTime = pInitStruct->u_impressionFlushTime;
        if (pInitStruct->u_impressionFlushTime == 0)
        {
            CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Automatic Impression Flush Disabled");
        }

        CRequestObject::SetThirdPartyID(pInitStruct->szThirdPartyID);
        CRequestObject::SetThirdPartyService(pInitStruct->szThirdPartyService);
        CRequestObject::SetPublicKey(pInitStruct->szPublicKey);

        // Until the locate service reports the server time, the client clock is the local one.
        m_Time.SetTimeServer(0);
        m_Time.SetTimeClient(m_Time.GetTimeLocal());
        SetState(STATE_NOT_CONNECTED);
    }
}

/**
 \brief Deletes the zone managers and zone names and closes the log.
*/
// 0x834A65C0
CMassiveClientCore::~CMassiveClientCore()
{
    m_pCurrentZone = NULL;

    m_ZoneManagers.GoToStart();
    while (m_ZoneManagers.GetCurr() != NULL)
    {
        ZoneManagerRemove((CMassiveZoneManager *)m_ZoneManagers.GetCurrData());
    }

    m_ZoneNames.GoToStart();
    while (m_ZoneNames.GetCurr() != NULL)
    {
        ZoneNameRemove((const char *)m_ZoneNames.GetCurrData());
    }

    CLog::Shutdown();
}

/**
 \brief Creates the client singleton, the request manager and the network manager (with the locate server as
        its first address).
 \param pInitStruct  The game's init struct.
 \return             The client (in STATE_ERROR when something failed), or the existing one.
*/
// 0x834A66A0
CMassiveClientCore *CMassiveClientCore::Initialize(__MAD_MASSIVE_INIT_STRUCT *pInitStruct)
{
    if (m_pInstance != NULL)
    {
        m_pInstance->SetLastError(MAD_INTERNAL_CORE_ALREADY_INITIALIZED);
        return m_pInstance;
    }

    CMassiveSystem::Initialize();
    m_pInstance = new CMassiveClientCore(pInitStruct);

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::Initialize"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::Initialize");
        return m_pInstance;
    }

    if (m_pInstance == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CMassiveClientCore", "ALLOCATION Failed for CMassiveClientCore");
    }
    else if (m_pInstance->IsState(STATE_ERROR))
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "CMassiveClientCore Failed Initialization");
    }
    else
    {
        const char *szError = NULL;

        CAddressIndexPair *pLocateServer = new CAddressIndexPair(DEFAULT_LOCATE_SERVER, kLocateServerIndex);
        if (pLocateServer == NULL)
        {
            szError = "ALLOCATION Failed for CAddressIndexPair";
        }
        else
        {
            CMassiveList *pAddresses = new CMassiveList();
            if (pAddresses == NULL)
            {
                szError = "ALLOCATION Failed for CAddressIndexPair List";
            }
            else
            {
                pAddresses->Append(new CMassiveListNode(pLocateServer));
                if (CRequestManager::Initialize() == NULL)
                {
                    szError = "ALLOCATION Failed CRequestManager";
                }
                else if (CNetworkManager::Initialize(&m_pInstance->m_ConfigFlags, pAddresses) == NULL)
                {
                    szError = "ALLOCATION Failed for CNetworkManager";
                }
            }
        }

        if (szError != NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, (char *)szError);
            m_pInstance->SetState(STATE_ERROR);
        }
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Initialize");
    return m_pInstance;
}

} // namespace MassiveAdClient3

using namespace MassiveAdClient3;

/**
 \brief Shutdown loop: ticks the client until the session is closed, the shutdown is aborted, a tick fails or the
        time runs out, then completes the shutdown. Runs in the shutdown thread, or directly when Shutdown waits.
 \param pParam  The timeout in milliseconds (0 = only the kShutdownTimeLimit limit).
 \return        The result of ShutdownComplete, 0 without a client.
*/
// 0x834A6898
int ShutdownTick(void *pParam)
{
    unsigned int uTimeout = (unsigned int)pParam;
    CMassiveClientCore *pCore = CMassiveClientCore::m_pInstance;
    if (pCore == NULL)
    {
        return 0;
    }

    // The lock is named after Initialize in the binary.
    pCore->m_CriticalSection.Enter("CMassiveClientCore::Initialize");
    unsigned int uStartTime = (unsigned int)pCore->m_Time.GetTime();

    while (CRequestObject::GetMassiveSessionID() != 0)
    {
        if (!CMassiveClientCore::Tick(0))
        {
            CLog::Log(LOG_LEVEL_ERROR, pCore->m_szModuleName, "Shutdown Tick failed. Aborting.");
            break;
        }

        if (!pCore->IsState(STATE_SHUTDOWN) || pCore->m_InternalFlags.IsFlag(kFlagShutdownAborted))
        {
            CLog::Log(LOG_LEVEL_INFO, pCore->m_szModuleName, "Shutdown Tick Aborted");
            break;
        }

        Sleep(kShutdownTickSleep);

        unsigned int uElapsed = (unsigned int)pCore->m_Time.GetTime() - uStartTime;
        if ((uTimeout != 0 && uElapsed > uTimeout) || uElapsed > kShutdownTimeLimit)
        {
            pCore->SetLastError(MAD_INTERNAL_CORE_SHUTDOWN_TIMEOUT, "Shutdown Time out at: %d ms", uElapsed);
            break;
        }
    }

    pCore->m_CriticalSection.Exit("CMassiveClientCore::Initialize");
    return pCore->ShutdownComplete();
}

namespace MassiveAdClient3 {

/**
 \brief Starts the shutdown: stops DNS, saves the CSV, flushes the impressions and closes the session (unless the
        server shut the client down), then either completes at once, runs the shutdown loop (bWait) or starts it in
        a thread.
 \param bWait     Nonzero: run the shutdown loop in this call.
 \param uTimeout  Timeout of the shutdown loop in milliseconds.
 \return          1 if the shutdown runs or is done, 0 on error.
*/
// 0x834A69B0
int CMassiveClientCore::Shutdown(int bWait, unsigned int uTimeout)
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::Shutdown"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::Shutdown");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (m_pInstance->IsState(STATE_SHUTDOWN))
    {
        m_pInstance->SetLastError(MAD_INTERNAL_CORE_NOT_INITIALIZED, "Shutdown allready in progress");
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Shutdown");
        return 0;
    }

    CNetworkManager::KillAndWaitForDNS(kDNSShutdownWait);

    int bServerShutdown = m_pInstance->m_InternalFlags.IsFlag(kFlagServerShutdownClient);
    CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Shutdown AdClient Library Begin.  Wait: %d Timeout: %d",
              bWait, uTimeout);
    CLog::CSVSaveList();
    m_pInstance->SetState(STATE_SHUTDOWN);

    if (!bServerShutdown)
    {
        FlushImpressions();
        m_pInstance->m_LastError = m_pInstance->RequestSessionClose();
        if (m_pInstance->m_LastError != MAD_INTERNAL_SUCCESS)
        {
            m_pInstance->SetLastError(m_pInstance->m_LastError);
        }
    }

    if (CRequestManager::Instance() != NULL)
    {
        CRequestManager::Instance()->PrepareForShutdown();
    }

    if (CNetworkManager::Instance() != NULL)
    {
        CNetworkManager::Instance()->PrepareForShutdown();
    }

    if (bServerShutdown)
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Shutdown");
        return m_pInstance->ShutdownComplete();
    }

    if (bWait)
    {
        // The lock stays taken: ShutdownTick deletes the client.
        ShutdownTick((void *)uTimeout);
    }
    else
    {
        m_pShutdownThread = new CMassiveThread();
        if (m_pShutdownThread == NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CMassiveThread Shutdown");
            m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Shutdown");
            return 0;
        }

        m_pShutdownThread->Create(ShutdownTick, (void *)uTimeout);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Shutdown");
    }

    return 1;
}

/**
 \brief Enters a zone: makes its zone manager current (resuming it) or creates one, and starts connecting.
 \param szZoneName  Name of the zone.
 \return            1 on success, 0 if the name is invalid or not in the list of allowed zones.
*/
// 0x834A6BD0
int CMassiveClientCore::EnterZone(const char *szZoneName)
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::EnterZone"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::EnterZone");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CLog::CSVAddZone(szZoneName);

    if (!m_pInstance->IsValidString(szZoneName))
    {
        m_pInstance->SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        m_pInstance->SetState(STATE_ERROR);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::EnterZone");
        return 0;
    }

    // An empty name list allows every zone.
    if (m_pInstance->m_ZoneNames.GetSize() > 0 && m_pInstance->ZoneNameFind(szZoneName) == NULL)
    {
        m_pInstance->SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME, "Cannot Find Zone in List: %s", szZoneName);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::EnterZone");
        return 0;
    }

    CMassiveZoneManager *pZoneManager = m_pInstance->ZoneManagerFind(szZoneName);
    if (pZoneManager != NULL && !pZoneManager->IsState(STATE_MEDIA_DOWNLOAD))
    {
        m_pInstance->m_pCurrentZone = pZoneManager;
        pZoneManager->Resume();
    }
    else
    {
        m_pInstance->ZoneManagerAdd(szZoneName);
        if (m_pInstance->IsState(STATE_NOT_CONNECTED))
        {
            m_pInstance->SetState(STATE_OPEN_SESSION);
        }
        if (CRequestObject::GetMassiveSessionID() == 0 && m_pInstance->IsState(STATE_EXITZONE))
        {
            m_pInstance->SetState(STATE_CONNECTED);
        }
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::EnterZone");
    return 1;
}

/**
 \brief Exits a zone: flushes the impressions and lets the zone manager send its exit request.
 \param szZoneName  Name of the zone.
 \return            The zone manager's Tick result, 0 on error.
*/
// 0x834A6D78
int CMassiveClientCore::ExitZone(const char *szZoneName)
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::ExitZone"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::ExitZone");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!m_pInstance->IsValidString(szZoneName))
    {
        m_pInstance->SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::ExitZone");
        return 0;
    }

    FlushImpressions();

    int result;
    CMassiveZoneManager *pZoneManager = m_pInstance->ZoneManagerFind(szZoneName);
    if (pZoneManager == NULL || pZoneManager->IsState(STATE_ERROR))
    {
        if (pZoneManager != NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "Exit Zone Failed, Zone is in an Error State");
        }
        result = 0;
        m_pInstance->SetLastError(MAD_INTERNAL_ZONE_FAILED_EXITZONE);
    }
    else
    {
        // The zone manager sends the exit zone request on this tick.
        pZoneManager->SetState(STATE_MEDIA_DOWNLOAD_COMPLETE);
        result = pZoneManager->Tick();
        m_pInstance->m_Benchmark.Reset();
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::ExitZone");
    return result;
}

/**
 \brief Creates a multiplayer session: makes a GUID if there is none and reconnects (closing a current session
        first; the close response then calls this again).
 \return The session GUID, NULL on error.
*/
// 0x834A6EC8
char *CMassiveClientCore::MPSessionCreate()
{
    if (m_pInstance == NULL)
    {
        return NULL;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::MPSessionCreate"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::MPSessionCreate");
        return NULL;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (CMassiveSystem::Instance()->GetGuid() == NULL)
    {
        CMassiveSystem::Instance()->CreateMassiveGuid();
    }

    if (CRequestObject::GetMassiveSessionID() != 0)
    {
        __MAD_INTERNAL_ERROR eError = m_pInstance->RequestSessionClose();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            m_pInstance->SetLastError(eError);
            m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::MPSessionCreate");
            return NULL;
        }
        m_pInstance->SetState(STATE_ENTERZONE);
    }
    else
    {
        switch (GetState())
        {
        case STATE_NOT_CONNECTED:
            m_pInstance->SetState(STATE_OPEN_SESSION);
            break;

        case STATE_LOCATE_SERVICE_REQUEST:
        case STATE_OPEN_SESSION:
            // Already connecting.
            break;

        default:
            m_pInstance->SetState(STATE_CONNECTED);
            break;
        }
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::MPSessionCreate");

    if (CMassiveSystem::Instance() == NULL)
    {
        return NULL;
    }
    return CMassiveSystem::Instance()->GetGuid();
}

/**
 \brief Joins the multiplayer session of another console: takes its GUID and reconnects (closing a current
        session first; the close response then calls this again).
 \param szGuid  The session GUID (from MPSessionCreate on the host).
 \return        1 on success, 0 on error.
*/
// 0x834A7030
int CMassiveClientCore::MPSessionJoin(char *szGuid)
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::MPSessionJoin"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::MPSessionJoin");
        return 0;
    }

    if (!m_pInstance->IsValidString(szGuid))
    {
        m_pInstance->SetLastError(MAD_INTERNAL_CORE_INVALID_GUID);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::MPSessionJoin");
        return 0;
    }

    CMassiveSystem::Instance()->SetGuid(szGuid);

    int result;
    if (CRequestObject::GetMassiveSessionID() != 0)
    {
        __MAD_INTERNAL_ERROR eError = m_pInstance->RequestSessionClose();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            m_pInstance->SetLastError(eError);
            result = 0;
        }
        else
        {
            result = 1;
            m_pInstance->SetState(STATE_ENTERZONE_REQUEST);
        }
    }
    else
    {
        switch (GetState())
        {
        case STATE_NOT_CONNECTED:
            m_pInstance->SetState(STATE_OPEN_SESSION);
            break;

        case STATE_LOCATE_SERVICE_REQUEST:
        case STATE_OPEN_SESSION:
            // Already connecting.
            break;

        default:
            m_pInstance->SetState(STATE_CONNECTED);
            break;
        }
        result = 1;
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::MPSessionJoin");
    return result;
}

/**
 \brief Leaves the multiplayer session: flushes the impressions, drops the GUID and closes the session.
 \return 1 if there was a session, else 0.
*/
// 0x834A71A8
int CMassiveClientCore::MPSessionLeave()
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::MPSessionLeave"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::MPSessionLeave");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    int result;
    if (CRequestObject::GetMassiveSessionID() == 0)
    {
        m_pInstance->SetLastError(MAD_INTERNAL_INVALID_SESSION, "No Session to Leave");
        result = 0;
    }
    else
    {
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "MP Leave Session: %s",
                  CMassiveSystem::Instance()->GetGuid());
        FlushImpressions();
        CMassiveSystem::Instance()->ClearMassiveGuid();
        m_pInstance->SetLastError(m_pInstance->RequestSessionClose());
        result = 1;
    }

    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::MPSessionLeave");
    return result;
}

/**
 \brief Creates and submits the open session request (multiplayer when a session GUID is set).
 \return MAD_INTERNAL_SUCCESS, or the error.
*/
// 0x834A72C0
__MAD_INTERNAL_ERROR CMassiveClientCore::RequestSessionOpen()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (CRequestObject::GetMassiveSessionID() != 0)
    {
        __MAD_INTERNAL_ERROR eError = RequestSessionClose();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return SetLastError(eError);
        }
    }

    _MASSIVE_ENUM_SESSION_TYPE eSessionType = SESSION_TYPE_SINGLEPLAYER;
    if (CMassiveSystem::Instance()->GetGuid() != NULL)
    {
        CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "MP Create Session: %s",
                  CMassiveSystem::Instance()->GetGuid());
        eSessionType = SESSION_TYPE_MULTIPLAYER;
    }

    CRequestOpenSession *pRequest = new CRequestOpenSession();
    if (pRequest == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CRequestOpenSession");
        m_pInstance->SetState(STATE_ERROR);
        return m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
    }

    __MAD_INTERNAL_ERROR eError = pRequest->CreateRequest(this, m_szSkuName, m_szSkuVersion, eSessionType,
                                                          CMassiveSystem::Instance()->GetGuid(), 1);
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Create OpenSession Request: %d", eError);
    }

    eError = pRequest->Submit();
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(eError, "Failed To Submit OpenSession Request: %d", eError);
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Handles the responses of the client's requests: the locate service (server addresses and ports, server
        time, heartbeat, impression flush period and configuration options), an opened session (player and session
        ids) and a closed session (continues a pending multiplayer create or join).
 \param pRequest  The completed request.
*/
// 0x834A7430
void CMassiveClientCore::HandleResponse(CRequestObject *pRequest)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pRequest->GetRequestType() == REQUEST_TYPE_LOCATE_SERVICE)
    {
        CRequestLocateService *pLocateService = (CRequestLocateService *)pRequest;

        CMassiveList *pAddresses = new CMassiveList();
        if (pAddresses == NULL)
        {
            RemoveFromRequestCollection(pRequest);
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CAddressIndexPair List");
            m_pInstance->SetState(STATE_ERROR);
            m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            return;
        }
        pLocateService->GetResponseAddressIndexPairs(pAddresses);

        CMassiveList *pPorts = new CMassiveList();
        if (pPorts == NULL)
        {
            RemoveFromRequestCollection(pRequest);
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "ALLOCATION Failed for CPortIndexPair List");
            m_pInstance->SetState(STATE_ERROR);
            m_pInstance->SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            return;
        }
        pLocateService->GetResponsePortIndexPairs(pPorts);
        MassiveSetServerPorts(pPorts);

        // The addresses are not used here: delete them and the list.
        for (pAddresses->GoToStart(); pAddresses->GetCurr() != NULL; pAddresses->GoToNext())
        {
            CAddressIndexPair *pAddress = (CAddressIndexPair *)pAddresses->GetCurrData();
            if (pAddress != NULL)
            {
                delete pAddress;
            }
        }
        pAddresses->RemoveAll();
        delete pAddresses;

        // The server sends its periods in minutes.
        if (pLocateService->WasHeartbeatPeriodSent())
        {
            CNetworkManager::Instance()->SetHeartbeatPeriod(kMinutesToMilliseconds * pLocateService->GetHeartbeatPeriod());
        }

        m_Time.SetTimeServer(pLocateService->GetResponseServerTime());
        m_Time.SetTimeClient(m_Time.GetTimeLocal());
        m_uTimeTickLast = m_uTimeLastFlush = m_Time.GetTime();

        if (pLocateService->WasAutoReportingTimeSent())
        {
            m_uImpressionFlushTime = kMinutesToMilliseconds * pLocateService->GetResponseAutoReportingTime();
            CLog::Log(LOG_LEVEL_INFO, m_pInstance->m_szModuleName, "Server Configuration: Impression Flush: %I64d",
                      m_uImpressionFlushTime);
        }

        m_InternalFlags.SetFlag(pLocateService->GetResponseServerConfigurableOptions());
        if (m_InternalFlags.IsFlag(kFlagServerShutdownClient))
        {
            // HandleState shuts the client down; the request stays in the collection.
            CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Server Configuration: Shutdown Client");
            SetState(STATE_LOCATE_SERVICE);
            return;
        }

        if (m_InternalFlags.IsFlag(kFlagServerNoImpressions))
        {
            m_pInstance->m_uImpressionFlushTime = 0;
        }

        SetState(STATE_CONNECTED);
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_OPEN_SESSION)
    {
        CRequestOpenSession *pOpenSession = (CRequestOpenSession *)pRequest;
        CRequestObject::SetMassivePlayerID(pOpenSession->GetResponseMassivePlayerID());
        CRequestObject::SetMassiveSessionID(pOpenSession->GetResponseMassiveSessionID());
        SetState(STATE_EXITZONE);
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Connected to Server %s",
                  CMassiveSystem::Instance()->GetGuid() != NULL ? "Multiplayer" : "Singleplayer");
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_CLOSE_SESSION)
    {
        CRequestObject::SetMassiveSessionID(0);
        if (IsState(STATE_ENTERZONE))
        {
            MPSessionCreate();
        }
        else if (IsState(STATE_ENTERZONE_REQUEST))
        {
            MPSessionJoin(CMassiveSystem::Instance()->GetGuid());
        }
    }

    RemoveFromRequestCollection(pRequest);
}

/**
 \brief Runs one step of the connection state machine (see the file comment).
 \return MAD_INTERNAL_SUCCESS, the failed request's error, or MAD_INTERNAL_CORE_NOT_INITIALIZED after a server
         requested shutdown.
*/
// 0x834A77A0
__MAD_INTERNAL_ERROR CMassiveClientCore::HandleState()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    __MAD_INTERNAL_ERROR eError = MAD_INTERNAL_SUCCESS;
    char szMessage[kStateMessageSize];
    memset(szMessage, 0, sizeof(szMessage));

    switch (m_eState)
    {
    case STATE_NOT_CONNECTED:
    case STATE_OPEN_SESSION:
        eError = RequestLocateService();
        SetState(STATE_LOCATE_SERVICE_REQUEST);
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            _snprintf(szMessage, sizeof(szMessage), "Failed to Locate Service: %d", eError);
            SetLastError(eError);
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, szMessage);
            SetState(STATE_ERROR);
        }
        break;

    case STATE_LOCATE_SERVICE:
        Shutdown(0, 0);
        return MAD_INTERNAL_CORE_NOT_INITIALIZED;

    case STATE_CONNECTED:
        eError = RequestSessionOpen();
        SetState(STATE_OPEN_SESSION_REQUEST);
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            _snprintf(szMessage, sizeof(szMessage), "Open Session Failed: %d", eError);
            SetLastError(eError);
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, szMessage);
            SetState(STATE_ERROR);
        }
        break;

    case STATE_EXITZONE_REQUEST:
        SetState(STATE_READY);
        break;
    }

    return eError;
}

/**
 \brief Per-frame update of the ad client: state machine, network, current zone and the automatic impression
        flush.
 \param bIgnoreMinInterval  Nonzero: tick even if less than kMinTickInterval passed since the last tick.
 \return                    1 if the network and the zone ticked without error, else 0.
*/
// 0x834A78D0
int CMassiveClientCore::Tick(int bIgnoreMinInterval)
{
    if (m_pInstance == NULL)
    {
        return 0;
    }

    if (!m_pInstance->m_CriticalSection.TryEnter("CMassiveClientCore::Tick"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CMassiveClientCore", "Can not obtain lock to CMassiveClientCore::Tick");
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pInstance->ClearLastError();

    if (m_pInstance->IsState(STATE_ERROR))
    {
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Tick");
        return 0;
    }

    if (m_pInstance->HandleState() != MAD_INTERNAL_SUCCESS)
    {
        // A server requested shutdown deletes the client.
        if (m_pInstance == NULL)
        {
            return 0;
        }
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Tick");
        return 0;
    }

    m_pInstance->m_uTimeTickStart = m_pInstance->m_Time.GetTime();
    unsigned __int64 uInterval = m_pInstance->m_uTimeTickStart - m_pInstance->m_uTimeTickLast;
    m_pInstance->m_InternalFlags.ClearFlag(kFlagTickTooLate);
    if (uInterval > kMaxTickInterval)
    {
        m_pInstance->m_InternalFlags.SetFlag(kFlagTickTooLate);
        CLog::Log(LOG_LEVEL_WARNING, m_pInstance->m_szModuleName, "MAX Time between Ticks");
    }

    if (!bIgnoreMinInterval && uInterval <= kMinTickInterval)
    {
        CLog::Log(LOG_LEVEL_WARNING, m_pInstance->m_szModuleName, "Minimum Time between Ticks not reached: %d",
                  uInterval);
        m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Tick");
        return 0;
    }

    CNetworkManager::Instance()->Tick();
    int bNetworkResult = 1;
    if (CNetworkManager::Instance()->GetLastError() != MAD_INTERNAL_SUCCESS)
    {
        bNetworkResult = 0;
        m_pInstance->SetLastError(CNetworkManager::Instance()->GetLastError());
    }

    int bZoneResult = 1;
    if (m_pInstance->m_pCurrentZone != NULL)
    {
        if (m_pInstance->m_pCurrentZone->IsState(STATE_ERROR))
        {
            // Drop the failed zone; with a session the client waits for the next EnterZone.
            m_pInstance->SetLastError(m_pInstance->m_pCurrentZone->GetLastError());
            bZoneResult = 0;
            m_pInstance->m_pCurrentZone = NULL;
            if (CRequestObject::GetMassiveSessionID() == 0)
            {
                m_pInstance->SetState(STATE_ERROR);
            }
            else
            {
                m_pInstance->SetState(STATE_EXITZONE);
            }
        }
        else
        {
            bZoneResult = m_pInstance->m_pCurrentZone->Tick();
        }
    }

    if (m_pInstance->m_uImpressionFlushTime > 0
        && m_pInstance->m_Time.GetTime() - m_pInstance->m_uTimeLastFlush > m_pInstance->m_uImpressionFlushTime
        && !m_pInstance->IsState(STATE_SHUTDOWN))
    {
        if (!FlushImpressions())
        {
            CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "Flush Impressions Failed");
        }
        m_pInstance->m_uTimeLastFlush = m_pInstance->m_Time.GetTime();
    }

    m_pInstance->m_uTimeTickLast = m_pInstance->m_uTimeTickStart;
    m_pInstance->m_uTimeTickStart = 0;
    m_pInstance->m_CriticalSection.Exit("CMassiveClientCore::Tick");

    return bNetworkResult && bZoneResult;
}

} // namespace MassiveAdClient3
