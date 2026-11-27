// xsystem.cpp - region and launch data on PC (declared in port/xdk_shim/xbox.h).
#include <xbox.h>
#include "sk8pc/log.h"

#include <stdlib.h>
#include <string.h>

#ifndef ERROR_NOT_FOUND
#define ERROR_NOT_FOUND 1168L
#endif

extern "C" DWORD WINAPI XGetGameRegion(VOID)
{
    static DWORD region = 0xFFFFFFFF;
    if (region == 0xFFFFFFFF)
    {
        region = XC_GAME_REGION_NA_ALL;
        if (const char* r = getenv("SK8_REGION"))
        {
            if (!_stricmp(r, "europe"))
                region = XC_GAME_REGION_EUROPE_ALL;
            else if (!_stricmp(r, "asia"))
                region = XC_GAME_REGION_ASIA_ALL;
            else if (!_stricmp(r, "japan"))
                region = XC_GAME_REGION_ASIA_JAPAN;
        }
    }
    return region;
}

namespace {
BYTE gLaunchData[MAX_LAUNCH_DATA_SIZE];
DWORD gLaunchDataSize = 0;
}

extern "C" DWORD WINAPI XSetLaunchData(PVOID pLaunchData, DWORD dwLaunchDataSize)
{
    if (dwLaunchDataSize > MAX_LAUNCH_DATA_SIZE || (dwLaunchDataSize && !pLaunchData))
        return ERROR_INVALID_PARAMETER;
    memcpy(gLaunchData, pLaunchData, dwLaunchDataSize);
    gLaunchDataSize = dwLaunchDataSize;
    sk8pc::Logf("[sk8pc] XSetLaunchData: %lu bytes kept for this process only\n", dwLaunchDataSize);
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XGetLaunchDataSize(LPDWORD pdwLaunchDataSize)
{
    if (!pdwLaunchDataSize)
        return ERROR_INVALID_PARAMETER;
    *pdwLaunchDataSize = gLaunchDataSize;
    return gLaunchDataSize ? ERROR_SUCCESS : ERROR_NOT_FOUND;
}

extern "C" DWORD WINAPI XGetLaunchData(PVOID pBuffer, DWORD dwBufferSize)
{
    if (!gLaunchDataSize)
        return ERROR_NOT_FOUND;
    if (!pBuffer || dwBufferSize < gLaunchDataSize)
        return ERROR_INSUFFICIENT_BUFFER;
    memcpy(pBuffer, gLaunchData, gLaunchDataSize);
    return ERROR_SUCCESS;
}
