// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 log: the singleton that writes the client's log file, debugger output and the debug CSV lists.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef LOG_H
#define LOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

#include "massiveadobjectsubscriber.h"
#include "MassiveBaseObject.h"
#include "CSVList.h"

namespace MassiveAdClient3 {

/// Log singleton (56 bytes; private constructor: Initialize creates it, Shutdown deletes it). Writes each message
/// to the log file and/or the debugger output by level, and owns the debug CSV inventory (CCSVList).
class CLog : public CMassiveBaseObject
{
public:
    static bool Initialize(__MAD_MASSIVE_INIT_STRUCT *pInitStruct, const char *szFileName);

    static CLog *Instance();

    static bool Shutdown();

    static __MASSIVE_ENUM_LOG_LEVEL GetLevelLog();

    static __MASSIVE_ENUM_LOG_LEVEL GetLevelDebugWindow();

    static void SetLevelLog(__MASSIVE_ENUM_LOG_LEVEL eLevel);

    static void SetLevelDebugWindow(__MASSIVE_ENUM_LOG_LEVEL eLevel);

    static void Log(__MASSIVE_ENUM_LOG_LEVEL eLevel, char *szModule, char *szFormat, ...);

    static void LogDump(__MASSIVE_ENUM_LOG_LEVEL eLevel, char *szModule, char *szFormat, ...);

    static int CSVAddSubscriber(const char *szName);

    static int CSVAddZone(const char *szName);

    static int CSVSaveList();

private:
    CLog(const char *szFileName);

    virtual ~CLog();

    static CLog *m_pInstance;
    static int m_bInitialized;

    char *m_szFileName;
    FILE *m_pFile;
    __MASSIVE_ENUM_LOG_LEVEL m_eLevelLog;
    __MASSIVE_ENUM_LOG_LEVEL m_eLevelDebugWindow;
    CCSVList m_CSVList;
};

} // namespace MassiveAdClient3

#endif // LOG_H
