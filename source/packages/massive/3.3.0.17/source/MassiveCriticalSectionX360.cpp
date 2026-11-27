// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 critical section, Xbox 360 implementation over the kernel CRITICAL_SECTION.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "MassiveCriticalSection.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

/**
 \brief Creates the lock and keeps a copy of its name for the trace lines.
 \param szName  Name of the lock (may be NULL or empty: then no copy is made and m_szName stays unset).
*/
// 0x834B0B10
CMassiveCriticalSection::CMassiveCriticalSection(const char *szName) : CMassiveBaseObject("MassiveCriticalSection")
{
    InitializeCriticalSection(&m_CriticalSection);

    if (szName)
    {
        unsigned int length = strlen(szName);
        if (length)
        {
            unsigned int size = length + 1;
            m_szName = (char *)InternalMalloc(size);
            if (m_szName)
            {
                strncpy(m_szName, szName, size);
            }
        }
    }
}

/**
 \brief Destroys the lock and frees its name.
*/
// 0x834B0B98
CMassiveCriticalSection::~CMassiveCriticalSection()
{
    DeleteCriticalSection(&m_CriticalSection);    // no code on the Xbox 360

    if (m_szName)
    {
        InternalFree(m_szName);
        m_szName = 0;
    }
}

/**
 \brief Takes the lock, waiting for it.
 \param szCaller  Name of the caller, for the trace line.
*/
// 0x834B0BF8
void CMassiveCriticalSection::Enter(const char *szCaller)
{
    EnterCriticalSection(&m_CriticalSection);
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "Try(blocking) succeeded on %s by %s", m_szName, szCaller);
}

/**
 \brief Takes the lock if it is free.
 \param szCaller  Name of the caller, for the trace line.
 \return          1 if the lock was taken, 0 if another thread holds it.
*/
// 0x834B0C50
int CMassiveCriticalSection::TryEnter(const char *szCaller)
{
    if (!TryEnterCriticalSection(&m_CriticalSection))
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "TryEnter failed on %s by %s", m_szName, szCaller);
        return 0;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "TryEnter succeeded on %s by %s", m_szName, szCaller);
    return 1;
}

/**
 \brief Releases the lock.
 \param szCaller  Name of the caller, for the trace line.
*/
// 0x834B0CD0
void CMassiveCriticalSection::Exit(const char *szCaller)
{
    LeaveCriticalSection(&m_CriticalSection);
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "Exit succeeded on %s by %s", m_szName, szCaller);
}

} // namespace MassiveAdClient3
