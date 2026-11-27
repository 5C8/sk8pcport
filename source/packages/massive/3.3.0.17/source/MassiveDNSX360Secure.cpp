// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 server address resolution on the Xbox 360: the ad server is one of the title's LSP (Live Server
/// Platform) servers, reached through a secure address, instead of a DNS lookup of the locate service's names.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <xtl.h>
#include <xonline.h>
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
    kMassiveServiceId = 0x16,       // the title's LSP service ID of the Massive servers
    kMaxTitleServers = 10,          // servers XTitleServerCreateEnumerator is asked for
    kMaxServerIndex = 16,           // entries of CNetworkManager's server address table
    kMinAddressStringLength = 16    // "255.255.255.255" and its terminator
};

/**
 \brief Releases what the DNS lookup holds; nothing on the Xbox 360.
*/
// 0x834B3608
void MassiveDNSCleanUp()
{
}

/**
 \brief Hands the server ports of a locate service response to CNetworkManager, then deletes the pairs and the list.
 \param pPorts  List of CPortIndexPair (the caller checked it is not NULL).
*/
// 0x834B3610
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
// 0x834B36C0
const char *MassiveInet_ntop(int af, const void *pSrc, char *szDst, int iSize)
{
    if (pSrc == NULL || iSize < kMinAddressStringLength || szDst == NULL)
    {
        return NULL;
    }

    unsigned int u32Address = *(const unsigned int *)pSrc;
    _snprintf(szDst, iSize, "%d.%d.%d.%d", u32Address >> 24, (u32Address >> 16) & 0xFF, (u32Address >> 8) & 0xFF,
              u32Address & 0xFF);
    return szDst;
}

/**
 \brief The DNS thread: picks one of the title's LSP servers whose server info names MASSIVE at random and stores
        its secure address as the address of every server index. CNetworkManager sees the lookup pending until it
        returns.
 \param pAddresses  The locate service's server addresses (a CMassiveList of CAddressIndexPair, owned by the thread):
                    unused on the Xbox 360 and deleted.
 \return            0.
*/
// 0x834B3738
int MassiveDNS(void *pAddresses)
{
    CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Starting");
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
                delete pAddressPair;
            }

            pAddressList->GoToNext();
        }

        pAddressList->RemoveAll();
        delete pAddressList;
    }

    HANDLE hEnum = INVALID_HANDLE_VALUE;
    DWORD dwServerCount = 0;
    DWORD dwRandom;
    DWORD cbBuffer = 0;
    IN_ADDR inaSecure;
    XONLINE_SERVICE_INFO serviceInfo;
    XTITLE_SERVER_INFO massiveServers[kMaxTitleServers];
    XTITLE_SERVER_INFO servers[kMaxTitleServers];
    unsigned int uMassiveServerCount = 0;

    memset(servers, 0, sizeof(servers));
    memset(massiveServers, 0, sizeof(massiveServers));

    HRESULT hr = XOnlineGetServiceInfo(kMassiveServiceId, &serviceInfo);
    if (FAILED(hr))
    {
        CLog::Log(LOG_LEVEL_ERROR, "X360 LSP", "XOnlineGetServiceInfo failed with 0x%0x.", hr);
    }
    else if (FAILED(hr = XTitleServerCreateEnumerator(NULL, kMaxTitleServers, &cbBuffer, &hEnum)))
    {
        CLog::Log(LOG_LEVEL_ERROR, "X360 LSP", "XTitleServerCreateEnumerator failed with 0x%0x.", hr);
    }
    else if (FAILED(hr = XEnumerate(hEnum, servers, sizeof(servers), &dwServerCount, NULL)))
    {
        CLog::Log(LOG_LEVEL_ERROR, "X360 LSP", "XEnumerate failed with 0x%0x.", hr);
        CloseHandle(hEnum);
    }
    else
    {
        CloseHandle(hEnum);

        if (dwServerCount == 0)
        {
            CLog::Log(LOG_LEVEL_ERROR, "X360 LSP", "No servers were returned from XTitleServerCreateEnumerator.");
        }
        else
        {
            CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Found %d servers:", dwServerCount);

            // Keep the servers whose info string names MASSIVE.
            unsigned int i;
            for (i = 0; i < dwServerCount; i++)
            {
                if (strstr(servers[i].szServerInfo, "MASSIVE"))
                {
                    massiveServers[uMassiveServerCount] = servers[i];
                    uMassiveServerCount++;
                }

                CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "%d:\"%hs\" located at %d.%d.%d.%d", i,
                          servers[i].szServerInfo, servers[i].inaServer.S_un.S_un_b.s_b1,
                          servers[i].inaServer.S_un.S_un_b.s_b2, servers[i].inaServer.S_un.S_un_b.s_b3,
                          servers[i].inaServer.S_un.S_un_b.s_b4);
            }

            if (uMassiveServerCount == 0)
            {
                CLog::Log(LOG_LEVEL_ERROR, "X360 LSP",
                          "No MASSIVE SG's were returned from XTitleServerCreateEnumerator.");
            }
            else
            {
                CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Found %d Massive Servers:", uMassiveServerCount);
                for (i = 0; i < uMassiveServerCount; i++)
                {
                    CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "%d:\"%hs\" located at %d.%d.%d.%d", i,
                              massiveServers[i].szServerInfo, massiveServers[i].inaServer.S_un.S_un_b.s_b1,
                              massiveServers[i].inaServer.S_un.S_un_b.s_b2,
                              massiveServers[i].inaServer.S_un.S_un_b.s_b3,
                              massiveServers[i].inaServer.S_un.S_un_b.s_b4);
                }

                XNetRandom((BYTE *)&dwRandom, sizeof(dwRandom));
                unsigned int uSelected = dwRandom % uMassiveServerCount;
                CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Selected Server %d...", uSelected);
                CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Getting secure address for Server %d...", uSelected);

                int iResult = XNetServerToInAddr(massiveServers[uSelected].inaServer, kMassiveServiceId, &inaSecure);
                if (iResult != 0)
                {
                    CLog::Log(LOG_LEVEL_ERROR, "X360 LSP", "XNetServerToInAddr failed with %d.", iResult);
                }
                else
                {
                    // Every server index connects to the one secure address.
                    for (unsigned int uServerIndex = 0; uServerIndex < kMaxServerIndex; uServerIndex++)
                    {
                        CNetworkManager::SetServerAddress(uServerIndex, inaSecure.s_addr);
                    }
                }
            }
        }
    }

    CNetworkManager::SetDNSFinished();
    CLog::Log(LOG_LEVEL_DEBUG, "X360 LSP", "Exiting");
    return 0;
}
