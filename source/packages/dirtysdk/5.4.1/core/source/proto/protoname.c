// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoName: DNS name lookup services for the protocol modules, asynchronous (a HostentT
/// to poll) or synchronous (blocking until the lookup completes).

#include "dirtydefs.h"
#include "dirtynet.h"
#include "netconn.h"
#include "protoname.h"

/*** Private Functions ************************************************************************/

/**
  \brief Synchronous (blocking) lookup.
  \param pName     Pointer to name.
  \param iTimeout  Timeout in milliseconds.
  \return          0=failed, else the IP address.
*/
// 0x83A68DA0
static unsigned int _ProtoNameSync(const char *pName, int iTimeout)
{
    HostentT *pLookup;
    unsigned int uAddr = 0;

    // start the query
    pLookup = SocketLookup(pName, iTimeout);
    if (pLookup != NULL)
    {
        // wait for completion
        while (!pLookup->Done(pLookup))
        {
            // give away some time
            NetConnSleep(10);
        }

        // get the address
        uAddr = pLookup->addr;
        pLookup->Free(pLookup);
    }

    // return the address
    return(uAddr);
}

/*** Public functions *************************************************************************/

/**
  \brief Async lookup of a domain name (same as SocketLookup).
  \param pName     Pointer to name.
  \param iTimeout  Timeout in milliseconds.
  \return          HostentT structure pointer.
*/
// 0x83A68D30
HostentT *ProtoNameAsync(const char *pName, int iTimeout)
{
    return(SocketLookup(pName, iTimeout));
}

/**
  \brief Synchronous (blocking) lookup of a domain name.
  \param pName     Pointer to name.
  \param iTimeout  Timeout in milliseconds.
  \return          0=failed, else the IP address.
*/
// 0x83A68D68
unsigned int ProtoNameSync(const char *pName, int iTimeout)
{
    return(_ProtoNameSync(pName, iTimeout));
}
