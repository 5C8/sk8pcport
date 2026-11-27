// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 Xbox 360 platform layer: the CMassiveSystem singleton (client GUID, clock, hardware address,
/// debug output) and the C string and file helpers.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).
///
/// The object also holds a 4-byte branch to _localtime64 at 0x834AC6A0 (the CRT's static inline localtime from
/// <time.h>, emitted by the compiler; no source of its own).

#include <xtl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#include "MassiveSystem.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

enum
{
    kGuidBufferSize = 37,           // a GUID string and its terminator
    kHardwareAddressSize = 18,      // "XX:XX:XX:XX:XX:XX" and its terminator
    kTimeFieldSize = 32,            // date and time parts of a formatted server time
    kMillisecondsPerSecond = 1000
};

CMassiveSystem *CMassiveSystem::m_pInstance = NULL;

/**
 \brief Creates the system object without a GUID and makes it the instance.
*/
// 0x834AC6A8
CMassiveSystem::CMassiveSystem()
{
    m_szGuid = NULL;
    m_pInstance = this;
}

/**
 \brief Gets the system object.
 \return  The instance, NULL before Initialize.
*/
// 0x834AC6C0
CMassiveSystem *CMassiveSystem::Instance()
{
    return m_pInstance;
}

/**
 \brief Frees the client GUID.
*/
// 0x834AC6D0
void CMassiveSystem::ClearMassiveGuid()
{
    if (m_szGuid)
    {
        InternalFree(m_szGuid);
        m_szGuid = NULL;
    }
}

/**
 \brief Replaces the client GUID with a copy of a string.
 \param szGuid  The GUID (at most kGuidBufferSize characters are copied).
*/
// 0x834AC720
void CMassiveSystem::SetGuid(char *szGuid)
{
    ClearMassiveGuid();
    m_szGuid = (char *)InternalMalloc(kGuidBufferSize);
    if (m_szGuid)
    {
        memset(m_szGuid, 0, kGuidBufferSize);
        strncpy(m_szGuid, szGuid, kGuidBufferSize);
    }
}

/**
 \brief Reads the local clock.
 \return  GetTickCount (milliseconds since boot).
*/
// 0x834AC798
unsigned __int64 CMassiveSystem::GetSystemTime()
{
    return GetTickCount();
}

/**
 \brief Formats a server time as "YYYY-MM-DD hh:mm:ss,mmm" (local time).
 \param uTime        Milliseconds since 1970.
 \param szBuffer     Buffer for the string.
 \param uBufferSize  Size of szBuffer.
*/
// 0x834AC7C0
void CMassiveSystem::GetServerTimeFormatted(unsigned __int64 uTime, char *szBuffer, unsigned int uBufferSize)
{
    time_t seconds = uTime / kMillisecondsPerSecond;
    struct tm *pTime = localtime(&seconds);
    if (pTime)
    {
        char szTime[kTimeFieldSize];
        char szDate[kTimeFieldSize];
        _snprintf(szDate, kTimeFieldSize, "%d-%.2d-%.2d ", pTime->tm_year + 1900, pTime->tm_mon + 1, pTime->tm_mday);
        // The milliseconds go into the variable arguments as a 64-bit value (read back by %.3d).
        _snprintf(szTime, kTimeFieldSize, "%.2d:%.2d:%.2d,%.3d", pTime->tm_hour, pTime->tm_min, pTime->tm_sec,
                  uTime % kMillisecondsPerSecond);
        _snprintf(szBuffer, uBufferSize, "%s%s", szDate, szTime);
    }
    else
    {
        _snprintf(szBuffer, uBufferSize, "Time Unavailable");
    }
}

/**
 \brief Formats the console's Ethernet address as "XX:XX:XX:XX:XX:XX".
 \param pszAddress  Receives the string, allocated through InternalMalloc (the caller frees it); left unchanged if
                    the title address is not available.
*/
// 0x834AC888
void CMassiveSystem::GetHardwareAddress(char **pszAddress)
{
    XNADDR xnAddr;
    if (FAILED(XNetGetTitleXnAddr(&xnAddr)))
    {
        return;
    }

    *pszAddress = (char *)InternalMalloc(kHardwareAddressSize);
    if (*pszAddress)
    {
        memset(*pszAddress, 0, kHardwareAddressSize);
        _snprintf(*pszAddress, kHardwareAddressSize - 1, "%02X:%02X:%02X:%02X:%02X:%02X", xnAddr.abEnet[0],
                  xnAddr.abEnet[1], xnAddr.abEnet[2], xnAddr.abEnet[3], xnAddr.abEnet[4], xnAddr.abEnet[5]);
    }
}

/**
 \brief Allocates an array of system objects through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834AC920
void *CMassiveSystem::operator new[](unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees an array of system objects through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834AC930
void CMassiveSystem::operator delete[](void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Allocates a system object through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834AC950
void *CMassiveSystem::operator new(unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees a system object through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834AC960
void CMassiveSystem::operator delete(void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Writes text to the debugger output.
 \param szText  The text.
*/
// 0x834AC980
void CMassiveSystem::OutputDebugWindow(char *szText)
{
    OutputDebugStringA(szText);
}

} // namespace MassiveAdClient3

using namespace MassiveAdClient3;

enum
{
    kMaxCompareLength = 128     // characters of each string CompareStrings lowers
};

/**
 \brief Compares two strings without case.
 \param szString1  First string.
 \param szString2  Second string.
 \return           0 if equal, (unsigned) -1 if either is NULL, -2 if the lengths differ, else strncmp of the lowered
                   copies.
*/
// 0x834AC988
unsigned int CompareStrings(const char *szString1, const char *szString2)
{
    if (!szString1 || !szString2)
    {
        return -1;
    }

    unsigned short uLength = strlen(szString1);
    if (uLength != strlen(szString2))
    {
        return -2;
    }

    char szLower1[kMaxCompareLength];
    char szLower2[kMaxCompareLength];
    for (unsigned short i = 0; i < uLength; i++)
    {
        szLower1[i] = tolower(szString1[i]);
        szLower2[i] = tolower(szString2[i]);
    }

    return strncmp(szLower1, szLower2, uLength);
}

/**
 \brief Opens a file.
 \param szFileName  Path (NULL: nothing is opened).
 \param szMode      fopen mode.
 \return            The file, or NULL.
*/
// 0x834ACA38
FILE *MassiveFileOpen(const char *szFileName, const char *szMode)
{
    if (!szFileName)
    {
        return NULL;
    }

    return fopen(szFileName, szMode);
}

/**
 \brief Closes a file.
 \param pFile  The file (NULL: nothing is done).
 \return       fclose's result, 0 for NULL.
*/
// 0x834ACA48
int MassiveFileClose(FILE *pFile)
{
    if (!pFile)
    {
        return 0;
    }

    return fclose(pFile);
}

/**
 \brief Flushes a file.
 \param pFile  The file (NULL: nothing is done).
 \return       fflush's result, 0 for NULL.
*/
// 0x834ACA58
int MassiveFileFlush(FILE *pFile)
{
    if (!pFile)
    {
        return 0;
    }

    return fflush(pFile);
}

/**
 \brief Writes to a file.
 \param pBuffer  The data.
 \param uSize    Size of one item.
 \param uCount   Number of items.
 \param pFile    The file (NULL: nothing is written).
 \return         Items written.
*/
// 0x834ACA68
unsigned int MassiveFileWrite(const void *pBuffer, unsigned int uSize, unsigned int uCount, FILE *pFile)
{
    if (!pFile)
    {
        return 0;
    }

    return fwrite(pBuffer, uSize, uCount, pFile);
}

enum
{
    kMaxPrintfLength = 512      // longest line MassiveFilePrintf writes
};

/**
 \brief Formats into a buffer and writes the result to a file (the result goes through fprintf as the format).
 \param pFile     The file (NULL: nothing is written).
 \param szFormat  printf format.
 \return          fprintf's result, 0 for NULL.
*/
// 0x834ACA80
int MassiveFilePrintf(FILE *pFile, const char *szFormat, ...)
{
    if (!pFile)
    {
        return 0;
    }

    char szLine[kMaxPrintfLength];
    va_list args;
    va_start(args, szFormat);
    vsnprintf(szLine, kMaxPrintfLength, szFormat, args);
    return fprintf(pFile, szLine);
}

/**
 \brief Reads from a file.
 \param pBuffer  Buffer for the data.
 \param uSize    Size of one item.
 \param uCount   Number of items.
 \param pFile    The file (NULL: nothing is read).
 \return         Items read.
*/
// 0x834ACAF8
unsigned int MassiveFileRead(void *pBuffer, unsigned int uSize, unsigned int uCount, FILE *pFile)
{
    if (!pFile)
    {
        return 0;
    }

    return fread(pBuffer, uSize, uCount, pFile);
}

namespace MassiveAdClient3 {

/**
 \brief Frees the client GUID.
*/
// 0x834ACB10
CMassiveSystem::~CMassiveSystem()
{
    ClearMassiveGuid();
}

/**
 \brief Creates the system object once.
 \return  The instance (NULL if the allocation failed).
*/
// 0x834ACB78
CMassiveSystem *CMassiveSystem::Initialize()
{
    if (!m_pInstance)
    {
        m_pInstance = new CMassiveSystem();
    }

    return m_pInstance;
}

/**
 \brief Makes a client GUID from the object's address, the tick count and the current time.
*/
// 0x834ACBE0
void CMassiveSystem::CreateMassiveGuid()
{
    m_szGuid = (char *)InternalMalloc(kGuidBufferSize);
    if (m_szGuid)
    {
        memset(m_szGuid, 0, kGuidBufferSize);

        SYSTEMTIME systemTime;
        ::GetSystemTime(&systemTime);
        _snprintf(m_szGuid, kGuidBufferSize, "%8.8x-%I64d-%d", this, GetSystemTime(),
                  systemTime.wMilliseconds * systemTime.wSecond);
    }
}

/**
 \brief Deletes the system object.
 \return  1.
*/
// 0x834ACC70
int CMassiveSystem::Shutdown()
{
    if (m_pInstance)
    {
        delete m_pInstance;
        m_pInstance = NULL;
    }

    return 1;
}

} // namespace MassiveAdClient3
