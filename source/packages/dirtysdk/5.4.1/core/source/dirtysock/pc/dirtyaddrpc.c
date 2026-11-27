// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtyAddr functions for Windows (PC twin of xbox/dirtyaddrxbox.c): as on the Xbox 360 a DirtyAddrT holds '$'
/// and the 16 hex digits of a 64-bit XUID (the PC build keeps XUIDs as user ids: the local user's offline XUID
/// from the XUser layer), converted to and from the binary host-order XUID.

#include "dirtyaddr.h"
#include "netconn.h"
#include "platform/platform.h"

#include <stdint.h>
#include <string.h>
#include <xtl.h>        // TRUE / FALSE

/*** Variables ********************************************************************************/

//! hex digits for encoding
static unsigned char _DirtyAddr_aHexMap[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

/*** Private Functions ************************************************************************/

/**
  \brief Determine if the given character is a hex digit.
  \param c  Character to check.
  \return   TRUE if c is a hex digit, else FALSE.
*/
static int _ishex(int c)
{
    if (((c >= 'a') && (c <= 'f')) || ((c >= 'A') && (c <= 'F')) || ((c >= '0') && (c <= '9')))
    {
        return(TRUE);
    }
    else
    {
        return(FALSE);
    }
}

/*** Public Functions *************************************************************************/

/**
  \brief Convert from DirtyAddrT to native format: the hex digits after the leading '$' become
         the binary host-order XUID (lowercase digits only decode correctly).
  \param pOutput  [out] Storage for native format address (8 bytes).
  \param iBufLen  Length of output buffer.
  \param pAddr    Source address to convert.
  \return         TRUE if successful, else FALSE.
*/
unsigned int DirtyAddrToHostAddr(void *pOutput, int iBufLen, const DirtyAddrT *pAddr)
{
    const char *pAddrText;
    unsigned __int64 qwUserID;
    int iChar;
    unsigned char cNum;

    // make sure our buffer is big enough
    if (iBufLen < sizeof(qwUserID))
    {
        NetPrintfCode("dirtyaddr: output buffer too small\n");
        return(FALSE);
    }

    // convert from string to qword
    for (iChar = 0, qwUserID = 0, pAddrText = &pAddr->strMachineAddr[1]; _ishex(pAddrText[iChar]); iChar++)
    {
        // make room for next entry
        qwUserID <<= 4;

        // add in character
        cNum = pAddrText[iChar];
        cNum -= ((cNum >= 0x30) && (cNum < 0x3a)) ? '0' : 0x57;
        qwUserID |= cNum;
    }

    // copy to output
    memcpy(pOutput, &qwUserID, sizeof(qwUserID));
    return(TRUE);
}

/**
  \brief Convert from native format (the binary host-order XUID) to DirtyAddrT.
  \param pAddr   [out] Storage for output DirtyAddrT.
  \param pInput  Pointer to native format address (must be 4-byte aligned).
  \return        TRUE if successful, else FALSE.
*/
unsigned int DirtyAddrFromHostAddr(DirtyAddrT *pAddr, const void *pInput)
{
    unsigned __int64 qwUserID;
    int iChar;

    // make sure output buffer is okay
    if ((pInput == NULL) || (((uintptr_t)pInput & 0x3) != 0))
    {
        return(FALSE);
    }

    // get userID
    qwUserID = *(unsigned __int64 *)pInput;

    // set up address
    memset(pAddr, 0, sizeof(*pAddr));
    for (iChar = (sizeof(qwUserID) * 2); iChar >= 1; iChar--)
    {
        pAddr->strMachineAddr[iChar] = _DirtyAddr_aHexMap[qwUserID & 0xf];
        qwUserID >>= 4;
    }
    pAddr->strMachineAddr[0] = '$';
    return(TRUE);
}

/**
  \brief Get the local address (the XUID from NetConnStatus('xuid')) in DirtyAddr form.
  \param pAddr  [out] Storage for output DirtyAddrT.
  \return       TRUE if successful, else FALSE.
*/
unsigned int DirtyAddrGetLocalAddr(DirtyAddrT *pAddr)
{
    unsigned __int64 Xuid;

    if (NetConnStatus('xuid', 0, &Xuid, sizeof(Xuid)) < 0)
    {
        return(FALSE);
    }
    DirtyAddrFromHostAddr(pAddr, &Xuid);
    return(TRUE);
}
