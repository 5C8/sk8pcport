// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 base object: module name storage and error reporting through the client log.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "MassiveBaseObject.h"
#include "MassivePlatform.h"
#include "Log.h"

// Module name of an object constructed without a valid one.
const char *INVALID_NAME = "Invalid BaseObject Name";

namespace MassiveAdClient3 {

/**
 \brief Destroys the object and frees its module name.
*/
// 0x834ACCB8
CMassiveBaseObject::~CMassiveBaseObject()
{
    if (m_szModuleName)
    {
        InternalFree(m_szModuleName);
        m_szModuleName = 0;
    }
}

/**
 \brief Tells whether a string is set and not empty.
 \param szString  The string (may be NULL).
 \return          Nonzero if szString has at least one character.
*/
// 0x834ACD10
int CMassiveBaseObject::IsValidString(const char *szString)
{
    return (szString && strlen(szString) >= 1) ? true : false;
}

/**
 \brief Records an error and logs it, unless it is the error logged last.
 \param eError    The error.
 \param szFormat  printf format of the log message, or empty to log the error code.
 \return          eError.
*/
// 0x834ACD50
__MAD_INTERNAL_ERROR CMassiveBaseObject::SetLastError(__MAD_INTERNAL_ERROR eError, char *szFormat, ...)
{
    m_LastError = eError;
    if (m_LastLoggedError == eError)
    {
        return eError;
    }

    char szMessage[256];
    if (IsValidString(szFormat) && strlen(szFormat) < sizeof(szMessage))
    {
        va_list args;
        va_start(args, szFormat);
        // The binary passes 1024 as the size of the 256-byte buffer.
        vsnprintf(szMessage, 1024, szFormat, args);
        va_end(args);
    }
    else
    {
        _snprintf(szMessage, sizeof(szMessage), "ERROR: %d", m_LastError);
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, szMessage);
    m_LastLoggedError = m_LastError;
    return m_LastError;
}

/**
 \brief Allocates an array of objects through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834ACE40
void *CMassiveBaseObject::operator new[](unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees an array of objects through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834ACE50
void CMassiveBaseObject::operator delete[](void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Allocates an object through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834ACE70
void *CMassiveBaseObject::operator new(unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees an object through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834ACE80
void CMassiveBaseObject::operator delete(void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Creates the object in the initializing state with a copy of its module name.
 \param szName  Module name used in log lines (INVALID_NAME when NULL or empty).
*/
// 0x834ACEA0
CMassiveBaseObject::CMassiveBaseObject(char *szName)
{
    m_LastError = MAD_INTERNAL_SUCCESS;
    m_LastLoggedError = MAD_INTERNAL_SUCCESS;
    m_eState = STATE_INITIALIZING;

    // Both branches end in the same failure block in the binary (merged by the compiler).
    if (!IsValidString(szName))
    {
        unsigned int length = strlen(INVALID_NAME) + 1;
        m_szModuleName = (char *)InternalMalloc(length);
        if (!m_szModuleName)
        {
            CLog::Log(LOG_LEVEL_ERROR, 0, "ALLOCATION Failed for m_szModuleName");
            SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            SetState(STATE_ERROR);
            return;
        }

        strncpy(m_szModuleName, INVALID_NAME, length);
    }
    else
    {
        unsigned int length = strlen(szName) + 1;
        m_szModuleName = (char *)InternalMalloc(length);
        if (!m_szModuleName)
        {
            CLog::Log(LOG_LEVEL_ERROR, 0, "ALLOCATION Failed for m_szModuleName");
            SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            SetState(STATE_ERROR);
            return;
        }

        strncpy(m_szModuleName, szName, length);
    }
}

} // namespace MassiveAdClient3
