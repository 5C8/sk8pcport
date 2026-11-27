// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 log: the log file, debugger output and the debug CSV inventory of zones and subscribers.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "Log.h"
#include "MassivePlatform.h"
#include "MassiveSystem.h"
#include "massiveclientcore.h"

// Level names as they appear in each log line, indexed by __MASSIVE_ENUM_LOG_LEVEL.
const char *LOG_LEVEL_STRINGS[] = { "NONE", "SEVERE", "ERROR", "WARNING", "INFO", "DEBUG", "IMPRESSION", "FUNCTRACE" };

namespace MassiveAdClient3 {

CLog *CLog::m_pInstance;
int CLog::m_bInitialized;

/**
 \brief Closes the log file and frees the file name.
*/
// 0x834A7BF0
CLog::~CLog()
{
    // The file is reached through the singleton, not this: there is only ever the one instance.
    if (m_pInstance->m_pFile)
    {
        MassiveFileFlush(m_pInstance->m_pFile);
        MassiveFileClose(m_pInstance->m_pFile);
        m_pInstance->m_pFile = NULL;
    }
    if (m_szFileName)
    {
        InternalFree(m_szFileName);
        m_szFileName = NULL;
    }
    m_bInitialized = 0;
}

/**
 \brief Deletes the log.
 \return  true.
*/
// 0x834A7C88
bool CLog::Shutdown()
{
    if (m_pInstance)
    {
        delete m_pInstance;
        m_pInstance = NULL;
    }
    return true;
}

/**
 \brief Gets the level up to which messages go to the log file.
 \return  The level, LOG_LEVEL_NONE without a log.
*/
// 0x834A7CE0
__MASSIVE_ENUM_LOG_LEVEL CLog::GetLevelLog()
{
    __MASSIVE_ENUM_LOG_LEVEL eLevel = LOG_LEVEL_NONE;
    if (m_pInstance)
    {
        eLevel = m_pInstance->m_eLevelLog;
    }
    return eLevel;
}

/**
 \brief Gets the level up to which messages go to the debugger output.
 \return  The level, LOG_LEVEL_NONE without a log.
*/
// 0x834A7D00
__MASSIVE_ENUM_LOG_LEVEL CLog::GetLevelDebugWindow()
{
    __MASSIVE_ENUM_LOG_LEVEL eLevel = LOG_LEVEL_NONE;
    if (m_pInstance)
    {
        eLevel = m_pInstance->m_eLevelDebugWindow;
    }
    return eLevel;
}

/**
 \brief Sets the level up to which messages go to the log file.
 \param eLevel  The level.
*/
// 0x834A7D20
void CLog::SetLevelLog(__MASSIVE_ENUM_LOG_LEVEL eLevel)
{
    if (m_pInstance)
    {
        m_pInstance->m_eLevelLog = eLevel;
    }
}

/**
 \brief Sets the level up to which messages go to the debugger output.
 \param eLevel  The level.
*/
// 0x834A7D38
void CLog::SetLevelDebugWindow(__MASSIVE_ENUM_LOG_LEVEL eLevel)
{
    if (m_pInstance)
    {
        m_pInstance->m_eLevelDebugWindow = eLevel;
    }
}

/**
 \brief Logs a message as "<server time> <level> [<module>] <message>" to the log file and/or the debugger output,
        depending on their levels.
 \param eLevel    Level of the message.
 \param szModule  Name of the module that logs it.
 \param szFormat  printf format of the message, followed by its arguments.
*/
// 0x834A7D50
void CLog::Log(__MASSIVE_ENUM_LOG_LEVEL eLevel, char *szModule, char *szFormat, ...)
{
    if (m_pInstance && m_bInitialized)
    {
        char szTime[128];
        char szMessage[512];
        char szLine[1024];

        memset(szLine, 0, sizeof(szLine));
        unsigned __int64 uTime = CMassiveClientCore::Instance()->GetTime();
        CMassiveSystem::Instance()->GetServerTimeFormatted(uTime, szTime, sizeof(szTime));

        va_list args;
        va_start(args, szFormat);
        vsnprintf(szMessage, sizeof(szMessage), szFormat, args);
        va_end(args);

        if (eLevel <= m_pInstance->m_eLevelLog)
        {
            _snprintf(szLine, sizeof(szLine), "%s %s [%s] %s\n", szTime, LOG_LEVEL_STRINGS[eLevel], szModule, szMessage);
            // The finished line is passed as the format.
            MassiveFilePrintf(m_pInstance->m_pFile, szLine);
        }
        if (eLevel <= m_pInstance->m_eLevelDebugWindow)
        {
            // Not formatted yet when the level was too high for the file.
            if (szLine[0] == '\0')
            {
                _snprintf(szLine, sizeof(szLine), "%s %s [%s] %s\n", szTime, LOG_LEVEL_STRINGS[eLevel], szModule, szMessage);
            }
            CMassiveSystem::Instance()->OutputDebugWindow(szLine);
        }
        MassiveFileFlush(m_pInstance->m_pFile);
    }
}

/**
 \brief Logs a message as it is (no time, level or module) to the log file and/or the debugger output, depending
        on their levels.
 \param eLevel    Level of the message.
 \param szModule  Name of the module that logs it (not written).
 \param szFormat  printf format of the message, followed by its arguments.
*/
// 0x834A7EA0
void CLog::LogDump(__MASSIVE_ENUM_LOG_LEVEL eLevel, char *szModule, char *szFormat, ...)
{
    if (m_pInstance && m_bInitialized)
    {
        char szMessage[512];

        va_list args;
        va_start(args, szFormat);
        vsnprintf(szMessage, sizeof(szMessage), szFormat, args);
        va_end(args);

        if (eLevel <= m_pInstance->m_eLevelLog)
        {
            MassiveFilePrintf(m_pInstance->m_pFile, szMessage);
        }
        if (eLevel <= m_pInstance->m_eLevelDebugWindow)
        {
            CMassiveSystem::Instance()->OutputDebugWindow(szMessage);
        }
        MassiveFileFlush(m_pInstance->m_pFile);
    }
}

/**
 \brief Counts a subscriber in the current zone: an existing entry of that name (compared without case) is counted
        once more, otherwise a new one is added with a count of 1.
 \param szName  Name of the subscriber.
 \return        1 if it was counted, 0 for an empty name, no current zone or a failed append.
*/
// 0x834A7F70
int CCSVList::AddSubscriber(const char *szName)
{
    if (strlen(szName) == 0 || !m_pCurrentZone)
    {
        return 0;
    }

    for (m_pCurrentZone->m_SubscriberList.GoToStart(); m_pCurrentZone->m_SubscriberList.GetCurr();
         m_pCurrentZone->m_SubscriberList.GoToNext())
    {
        CCSVSubList *pSubscriber = (CCSVSubList *)m_pCurrentZone->m_SubscriberList.GetCurrData();
        if (CompareStrings(szName, pSubscriber->m_szName) == 0)
        {
            pSubscriber->m_iCount++;
            return 1;
        }
    }

    CCSVSubList *pSubscriber = new CCSVSubList;
    strcpy(pSubscriber->m_szName, szName);
    if (!m_pCurrentZone->m_SubscriberList.Append(new CMassiveListNode(pSubscriber)))
    {
        delete pSubscriber;
        return 0;
    }
    return 1;
}

/**
 \brief Creates the log.
 \param szFileName  Path of the log file; NULL or shorter than 2 characters selects DEFAULT_LOG_NAME.
*/
// 0x834A8088
CLog::CLog(const char *szFileName)
    : CMassiveBaseObject("CLog")
    , m_szFileName(NULL)
    , m_pFile(NULL)
    , m_eLevelLog(LOG_LEVEL_SEVERE)
    , m_eLevelDebugWindow(LOG_LEVEL_DEBUG)
{
    if (szFileName && strlen(szFileName) > 1)
    {
        unsigned int uSize = strlen(szFileName) + 1;
        m_szFileName = (char *)InternalMalloc(uSize);
        if (m_szFileName)
        {
            strncpy(m_szFileName, szFileName, uSize);
        }
    }
    else
    {
        unsigned int uSize = strlen(DEFAULT_LOG_NAME) + 1;
        m_szFileName = (char *)InternalMalloc(uSize);
        if (m_szFileName)
        {
            strncpy(m_szFileName, DEFAULT_LOG_NAME, uSize);
        }
    }
}

/**
 \brief Gets the log, creating it with the default file name when it was initialized but has none.
 \return  The log, NULL before Initialize.
*/
// 0x834A81C8
CLog *CLog::Instance()
{
    if (!m_bInitialized)
    {
        return NULL;
    }
    if (!m_pInstance)
    {
        m_pInstance = new CLog(DEFAULT_LOG_NAME);
    }
    return m_pInstance;
}

/**
 \brief Creates the log, takes the file and debugger levels from the init struct and opens the log file.
 \param pInitStruct  The client's init parameters (may be NULL: default levels).
 \param szFileName   Path of the log file (see the constructor).
 \return             true if the log was created, false if it already existed or could not be allocated.
*/
// 0x834A8240
bool CLog::Initialize(__MAD_MASSIVE_INIT_STRUCT *pInitStruct, const char *szFileName)
{
    if (m_pInstance)
    {
        return false;
    }
    m_bInitialized = 1;
    m_pInstance = new CLog(szFileName);
    if (!m_pInstance)
    {
        return false;
    }
    if (pInitStruct)
    {
        m_pInstance->m_eLevelLog = pInitStruct->eLogLevelFile;
        m_pInstance->m_eLevelDebugWindow = pInitStruct->eLogLevelDebugger;
    }
    if (!m_pInstance->m_pFile)
    {
        m_pInstance->m_pFile = MassiveFileOpen(m_pInstance->m_szFileName, "w");
    }
    return true;
}

/**
 \brief Counts a subscriber in the current zone of the debug CSV (only with MAD_CREATE_DEBUG_CSV).
 \param szName  Name of the subscriber.
 \return        CCSVList::AddSubscriber's result, 0 without a log or the flag.
*/
// 0x834A82F8
int CLog::CSVAddSubscriber(const char *szName)
{
    if (m_pInstance && CMassiveClientCore::Instance()->IsFlagSet(MAD_CREATE_DEBUG_CSV))
    {
        return m_pInstance->m_CSVList.AddSubscriber(szName);
    }
    return 0;
}

/**
 \brief Writes the inventory to <DEFAULT_SAVE_PATH><sku>InventoryElements-<sku>.csv: a header block of blank fields,
        then one "zone,subscriber,count" row per subscriber with a blank line after each zone. The zones and
        subscribers are freed as they are written, leaving the list empty.
 \return  1 if the file was written, 0 if it could not be opened.
*/
// 0x834A83B8
int CCSVList::SaveList()
{
    char szFileName[128];
    sprintf(szFileName, "%sInventoryElements-%s.csv", DEFAULT_SAVE_PATH, CMassiveClientCore::Instance()->GetSkuName());

    FILE *pFile = MassiveFileOpen(szFileName, "w");
    if (!pFile)
    {
        return 0;
    }

    MassiveFilePrintf(pFile, "Sku:,%s\n", CMassiveClientCore::Instance()->GetSkuName());
    MassiveFilePrintf(pFile, "Primary Contact:\n");
    MassiveFilePrintf(pFile, "Status:\n");
    MassiveFilePrintf(pFile, "Launch Date:\n");
    MassiveFilePrintf(pFile, "Last Modified:\n");
    MassiveFilePrintf(pFile, "Preferred Media Format:\n");
    MassiveFilePrintf(pFile, "Created:\n");
    MassiveFilePrintf(pFile, "Language:\n");
    MassiveFilePrintf(pFile, "Encryption Required:\n");
    MassiveFilePrintf(pFile, "Platform:\n");
    MassiveFilePrintf(pFile, "Signature Required:\n");
    MassiveFilePrintf(pFile, "Network:\n");
    MassiveFilePrintf(pFile, "Multiplayer Consistency:\n");
    MassiveFilePrintf(pFile, "ESRB Rating:\n");
    MassiveFilePrintf(pFile, "ESRB Contents:\n");
    MassiveFilePrintf(pFile, "Excluded Countries:\n");
    MassiveFilePrintf(pFile, "Keywords:\n");
    MassiveFilePrintf(pFile, "Description:\n");
    MassiveFilePrintf(pFile, "Approval Groups:\n");
    MassiveFilePrintf(pFile, "\n\n\n");
    MassiveFilePrintf(pFile, "Zone Name,Subscriber,Count,Height,Width,Media Format,Rotation Type,Description,Other\n");

    for (m_ZoneList.GoToStart(); m_ZoneList.GetCurr(); m_ZoneList.GoToNext())
    {
        CCSVZoneList *pZone = (CCSVZoneList *)m_ZoneList.GetCurrData();
        CMassiveList *pSubscriberList = &pZone->m_SubscriberList;

        for (pSubscriberList->GoToStart(); pSubscriberList->GetCurrData(); pSubscriberList->GoToNext())
        {
            MassiveFilePrintf(pFile, "%s,%s,%d\n", pZone->m_szName,
                              ((CCSVSubList *)pSubscriberList->GetCurrData())->m_szName,
                              ((CCSVSubList *)pSubscriberList->GetCurrData())->m_iCount);
            delete (CCSVSubList *)pSubscriberList->GetCurrData();
        }
        pSubscriberList->RemoveAll();
        MassiveFilePrintf(pFile, "\n");
        delete (CCSVZoneList *)m_ZoneList.GetCurrData();
    }
    m_ZoneList.RemoveAll();

    MassiveFileFlush(pFile);
    MassiveFileClose(pFile);
    return 1;
}

/**
 \brief Writes the debug CSV inventory (only with MAD_CREATE_DEBUG_CSV).
 \return  CCSVList::SaveList's result, 0 without a log or the flag.
*/
// 0x834A8660
int CLog::CSVSaveList()
{
    if (m_pInstance && CMassiveClientCore::Instance()->IsFlagSet(MAD_CREATE_DEBUG_CSV))
    {
        return m_pInstance->m_CSVList.SaveList();
    }
    return 0;
}

/**
 \brief Makes a zone the current one, adding it if no zone of that name (compared without case) exists yet.
 \param szName  Name of the zone.
 \return        1 if the zone was added, 0 if it existed already (it still becomes current), the name was empty or
                the append failed.
*/
// 0x834A86C0
int CCSVList::AddZone(const char *szName)
{
    if (strlen(szName) == 0)
    {
        return 0;
    }

    for (m_ZoneList.GoToStart(); m_ZoneList.GetCurr(); m_ZoneList.GoToNext())
    {
        if (CompareStrings(szName, (const char *)m_ZoneList.GetCurrData()) == 0)
        {
            m_pCurrentZone = (CCSVZoneList *)m_ZoneList.GetCurrData();
            return 0;
        }
    }

    CCSVZoneList *pZone = new CCSVZoneList;
    strcpy(pZone->m_szName, szName);
    if (!m_ZoneList.Append(new CMassiveListNode(pZone)))
    {
        delete pZone;
        return 0;
    }
    m_pCurrentZone = pZone;
    return 1;
}

/**
 \brief Makes a zone the current one of the debug CSV (only with MAD_CREATE_DEBUG_CSV).
 \param szName  Name of the zone.
 \return        CCSVList::AddZone's result, 0 without a log or the flag.
*/
// 0x834A87E0
int CLog::CSVAddZone(const char *szName)
{
    if (m_pInstance && CMassiveClientCore::Instance()->IsFlagSet(MAD_CREATE_DEBUG_CSV))
    {
        return m_pInstance->m_CSVList.AddZone(szName);
    }
    return 0;
}

} // namespace MassiveAdClient3
