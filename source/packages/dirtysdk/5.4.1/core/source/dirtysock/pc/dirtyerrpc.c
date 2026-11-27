// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock DirtyErr for Windows (PC twin of xenon/dirtyerrxenon.c, whose table names the Xbox 360 XNet / XOnline
/// codes): Win32 and Winsock codes are named by the system's message text, others are formatted as hex.

#include "dirtyerr.h"
#include "dirtylib.h"
#include "platform/platform.h"

#include <windows.h>
#include <string.h>

void DirtyErrName(char *pBuffer, int iBufSize, unsigned int uError)
{
    char strText[96];
    DWORD dwLen;
    DWORD dwCode = uError;

    // HRESULT_FROM_WIN32 codes carry a Win32 code in the low 16 bits
    if ((uError & 0xffff0000) == 0x80070000)
    {
        dwCode = uError & 0xffff;
    }
    dwLen = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dwCode, 0, strText,
                           sizeof(strText), NULL);
    while ((dwLen > 0) && ((strText[dwLen - 1] == '\n') || (strText[dwLen - 1] == '\r') || (strText[dwLen - 1] == '.')))
    {
        strText[--dwLen] = '\0';
    }
    if (dwLen > 0)
    {
        ds_snzprintf(pBuffer, iBufSize, "%s/0x%08x", strText, uError);
    }
    else
    {
        ds_snzprintf(pBuffer, iBufSize, "0x%08x", uError);
    }
}

const char *DirtyErrGetName(unsigned int uError)
{
    static char strName[128];

    DirtyErrName(strName, sizeof(strName), uError);
    return(strName);
}
