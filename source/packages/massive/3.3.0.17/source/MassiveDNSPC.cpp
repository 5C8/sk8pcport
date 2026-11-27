// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 server address resolution on PC (twin of MassiveDNSX360Secure.cpp). The Xbox 360 build ignores
/// the locate service's server names and connects to a Live Server Platform server instead; there is no LSP on PC,
/// so this version does what the library does on its other platforms: a DNS lookup of every name of the list, the
/// result stored as the address of the pair's server index.
/// With the network reported absent (see port/xdk_shim/winsockx.h, SK8_NETWORK) no lookup is made and every
/// server index keeps address zero, so the client stays unconnected.

#include <xtl.h>
#include <winsockx.h>
#include <stdio.h>
#include <string.h>

#include "MassivePlatform.h"
#include "MassiveList.h"
#include "AddressIndexPair.h"
#include "PortIndexPair.h"
#include "NetworkManager.h"
#include "Log.h"

using namespace MassiveAdClient3;

enum
{
    kMaxServerIndex = 16,           // entries of CNetworkManager's server address table
    kMinAddressStringLength = 16    // "255.255.255.255" and its terminator
};

/**
 \brief Releases what the DNS lookup holds; nothing (the lookups are synchronous).
*/
void MassiveDNSCleanUp()
{
}

/**
 \brief Hands the server ports of a locate service response to CNetworkManager, then deletes the pairs and the list.
 \param pPorts  List of CPortIndexPair (the caller checked it is not NULL).
*/
void MassiveSetServerPorts(CMassiveList *pPorts)
{
    pPorts->GoToStart();
    while (pPorts->GetCurr())
    {
        CPortIndexPair *pPortPair = (CPortIndexPair *)pPorts->GetCurrData();
        CNetworkManager::SetServerPort(pPortPair->m_uIndex, pPortPair->m_uPort);
        pPorts->GoToNext();
    }

    pPorts->GoToStart();
    while (pPorts->GetCurr())
    {
        CPortIndexPair *pPortPair = (CPortIndexPair *)pPorts->GetCurrData();
        if (pPortPair)
        {
            delete pPortPair;
        }

        pPorts->GoToNext();
    }

    pPorts->RemoveAll();
    delete pPorts;
}

/**
 \brief Formats an IPv4 address as dotted decimal (inet_ntop for AF_INET).
 \param af      Address family (not checked).
 \param pSrc    The address (an IN_ADDR in network order).
 \param szDst   Buffer for the string.
 \param iSize   Size of szDst.
 \return        szDst, or NULL if pSrc or szDst is NULL or iSize is too small for any address.
*/
const char *MassiveInet_ntop(int af, const void *pSrc, char *szDst, int iSize)
{
    if (pSrc == NULL || iSize < kMinAddressStringLength || szDst == NULL)
    {
        return NULL;
    }

    const unsigned char *pBytes = (const unsigned char *)pSrc;     // network order on every host
    _snprintf(szDst, iSize, "%d.%d.%d.%d", pBytes[0], pBytes[1], pBytes[2], pBytes[3]);
    return szDst;
}

/**
 \brief The DNS thread: resolves the locate service's server names and stores each address under the pair's server
        index. CNetworkManager sees the lookup pending until it returns.
 \param pAddresses  The locate service's server addresses (a CMassiveList of CAddressIndexPair, owned by the thread).
 \return            0.
*/
int MassiveDNS(void *pAddresses)
{
    CLog::Log(LOG_LEVEL_DEBUG, "PC DNS", "Starting");
    CNetworkManager::SetDNSPending();

    CMassiveList *pAddressList = (CMassiveList *)pAddresses;
    if (pAddressList)
    {
        pAddressList->GoToStart();
        while (pAddressList->GetCurr())
        {
            CAddressIndexPair *pAddressPair = (CAddressIndexPair *)pAddressList->GetCurrData();
            if (pAddressPair)
            {
                if (!Sk8NetworkEnabled())
                {
                    CLog::Log(LOG_LEVEL_DEBUG, "PC DNS", "No network: not resolving %s.", pAddressPair->m_szAddress);
                }
                else if ((pAddressPair->m_szAddress != NULL) && (pAddressPair->m_uIndex < kMaxServerIndex))
                {
                    struct addrinfo hints;
                    struct addrinfo *pResult = NULL;
                    memset(&hints, 0, sizeof(hints));
                    hints.ai_family = AF_INET;
                    hints.ai_socktype = SOCK_STREAM;
                    int iResult = getaddrinfo(pAddressPair->m_szAddress, NULL, &hints, &pResult);
                    if ((iResult == 0) && (pResult != NULL))
                    {
                        const struct sockaddr_in *pAddr = (const struct sockaddr_in *)pResult->ai_addr;
                        char szText[kMinAddressStringLength];
                        MassiveInet_ntop(AF_INET, &pAddr->sin_addr, szText, sizeof(szText));
                        CLog::Log(LOG_LEVEL_DEBUG, "PC DNS", "%d:\"%s\" located at %s", pAddressPair->m_uIndex,
                                  pAddressPair->m_szAddress, szText);
                        CNetworkManager::SetServerAddress(pAddressPair->m_uIndex, pAddr->sin_addr.s_addr);
                        freeaddrinfo(pResult);
                    }
                    else
                    {
                        CLog::Log(LOG_LEVEL_ERROR, "PC DNS", "Lookup of %s failed with %d.", pAddressPair->m_szAddress,
                                  iResult);
                    }
                }

                delete pAddressPair;
            }

            pAddressList->GoToNext();
        }

        pAddressList->RemoveAll();
        delete pAddressList;
    }

    CNetworkManager::SetDNSFinished();
    CLog::Log(LOG_LEVEL_DEBUG, "PC DNS", "Exiting");
    return 0;
}
