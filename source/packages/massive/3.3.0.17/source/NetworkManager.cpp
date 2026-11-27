// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 network manager: the per-tick connection state machine that sends each request to its server and
/// receives the response within the bandwidth limits, the server address/port table, the DNS thread and heartbeats.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdlib.h>
#include <string.h>

#include "NetworkManager.h"
#include "RequestManager.h"
#include "RequestHeartbeat.h"
#include "TransactionHTTP.h"
#include "MassiveThread.h"
#include "MassiveCriticalSection.h"
#include "MassiveSystem.h"
#include "MassivePlatform.h"
#include "Flag.h"
#include "Log.h"

namespace MassiveAdClient3 {

enum
{
    kServerCount = 16,                  // entries of the address/port table (the bounds checks allow index 16 too)
    kDefaultServerPort = 1000,          // port of every table entry until the locate service sets one
    kDefaultHeartbeatPeriod = 60000,    // ms between heartbeats
    kIdleTimeout = 120000,              // ms connected without a request before disconnecting
    kConnectTimeout = 30000,            // ms a connection attempt may take
    kSocketBufferSizeFast = 0x4000,     // socket send/receive buffer sizes per MAD_NETWORK_* configuration flag
    kSocketBufferSizeSmall = 0x1000,
    kSocketBufferSizeDefault = 0x2000,
    kAddressStringLength = 16,          // dotted IPv4 address and terminator
    kAddressFamilyInet = 2              // AF_INET
};

// Upper bound of the random wait before the next connection attempt (unsigned: the remainder is taken unsigned).
#define MAX_RECONNECT_WAIT 30000u

// A server address getter's answer while the DNS lookup is pending or the table is locked.
#define SERVER_ADDRESS_PENDING 0xFFFFFFFFu

int CNetworkManager::m_bDNSPending = 1;
int CNetworkManager::m_i32ReceiveBufferSize = kSocketBufferSizeDefault;
unsigned int CNetworkManager::m_aru32ServerAddresses[16][2] = {
    {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort},
    {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort},
    {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort},
    {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort}, {0, kDefaultServerPort}};
int CNetworkManager::m_i32SendBufferSize = kSocketBufferSizeDefault;
CNetworkManager *CNetworkManager::m_pInstance;
CMassiveThread *CNetworkManager::m_pDNSThread;
int CNetworkManager::m_bKillDNS;
CMassiveCriticalSection *CNetworkManager::m_pcsServerAddress;
unsigned int CNetworkManager::m_u32ServerAddressReferences;

/**
  \brief Creates the network manager: disconnected, no limits, a 60 s heartbeat period.
*/
// 0x834AF480
CNetworkManager::CNetworkManager()
    : CRequestBuilder("CNetworkManager"),
      m_u16MaxSendKBPS(0),
      m_u16MaxReceiveKBPS(0),
      m_i32MaxBytes(0),
      m_pReceiveBuffer(NULL),
      m_u64CurrentTime(0),
      m_u64LastTime(0),
      m_u64IdleTime(0),
      m_u64ConnectTime(0),
      m_i64ReconnectWaitTime(0),
      m_i64HeartbeatWaitTime(0),
      m_i64HeartbeatPeriod(kDefaultHeartbeatPeriod),
      m_pCurrentRequest(NULL),
      m_pHeartbeatRequest(NULL),
      m_pTransaction(NULL),
      m_u32ConnectedAddress(0),
      m_u16ConnectedPort(0),
      m_i32BytesSent(0),
      m_eNetworkStatus(NETWORK_STATUS_DISCONNECTED)
{
}

/**
  \brief Deletes the transaction and the receive buffer.
*/
// 0x834AF520
CNetworkManager::~CNetworkManager()
{
    if (m_pTransaction != NULL)
    {
        delete m_pTransaction;
        m_pTransaction = NULL;
    }

    if (m_pReceiveBuffer != NULL)
    {
        InternalFree(m_pReceiveBuffer);
        m_pReceiveBuffer = NULL;
    }
}

/**
  \brief Deletes the network manager and the DNS thread; the last reference to the server table deletes its lock
         and resets the table.
*/
// 0x834AF5B8
void CNetworkManager::Shutdown()
{
    if (m_pInstance == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CNetworkManager", "No Instance of NetworkManager exists to shutdown.");
        return;
    }

    delete m_pInstance;
    m_pInstance = NULL;
    MassiveDNSCleanUp();

    if (m_pDNSThread != NULL)
    {
        delete m_pDNSThread;
        m_pDNSThread = NULL;
    }

    m_u32ServerAddressReferences--;
    CLog::Log(LOG_LEVEL_DEBUG, "CNetworkManager", "Decrementing Server Array references. It now has %d references.",
              m_u32ServerAddressReferences);
    if (m_u32ServerAddressReferences == 0)
    {
        CLog::Log(LOG_LEVEL_DEBUG, "CNetworkManager", "Server Array has no references, deleting lock and reseting array.",
                  m_u32ServerAddressReferences);
        if (m_pcsServerAddress != NULL)
        {
            delete m_pcsServerAddress;
            m_pcsServerAddress = NULL;
        }

        for (unsigned int i = 0; i < kServerCount; i++)
        {
            m_aru32ServerAddresses[i][0] = 0;
            m_aru32ServerAddresses[i][1] = kDefaultServerPort;
        }
    }
}

/**
  \brief Starts the DNS thread on a list of server names (only one may exist).
  \param pAddresses  List the thread resolves (and deletes).
  \return 0 if the thread started, else -1.
*/
// 0x834AF708
int CNetworkManager::ResolveAddresses(CMassiveList *pAddresses)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_pDNSThread != NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CNetworkManager", "Only allowed 1 DNS thread.  Not creating another.");
        return -1;
    }

    if (pAddresses == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CNetworkManager", "Null list pointer.  Will not spawn thread");
        return -1;
    }

    m_pDNSThread = new CMassiveThread();
    if (m_pDNSThread == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CNetworkManager", "ALLOCATION Failed for CMassiveThread");
        SetLastError(MAD_INTERNAL_MEMORY_ERROR);
        return -1;
    }

    m_pDNSThread->Create(MassiveDNS, pAddresses);
    return 0;
}

/**
  \brief Stores a server's address in the table.
  \param uServerIndex  Server index (CRequestObject::GetServerIndex).
  \param u32Address    IPv4 address.
*/
// 0x834AF7F8
void CNetworkManager::SetServerAddress(unsigned int uServerIndex, unsigned int u32Address)
{
    if (m_pInstance == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CNetworkManager", "Invalid m_pInstance in SetServerAddress");
        return;
    }

    if (uServerIndex > kServerCount)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CNetworkManager", "CNetworkManager(Static): New server index out of bounds (%d).",
                  uServerIndex);
        return;
    }

    m_pcsServerAddress->Enter("CNetworkManager::SetServerAddress");
    m_aru32ServerAddresses[uServerIndex][0] = u32Address;
    m_pcsServerAddress->Exit("CNetworkManager::SetServerAddress");
    CLog::Log(LOG_LEVEL_DEBUG, "CNetworkManager", "Set new address (%d) at index(%d).", u32Address, uServerIndex);
}

/**
  \brief Reads a server's address from the table.
  \param uServerIndex  Server index.
  \return The address (0 if unknown), or 0xFFFFFFFF while the DNS lookup is pending or the table is locked.
*/
// 0x834AF8C0
unsigned int CNetworkManager::GetServerAddressU32(unsigned int uServerIndex)
{
    if (m_bDNSPending)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Cannot get Server Address because DNS is still Pending");
        return SERVER_ADDRESS_PENDING;
    }

    if (!m_pcsServerAddress->TryEnter("NetworkManager::GetServerAddressU32"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                  "CNetworkManager(Static): Can not obtain lock to server address array.");
        return SERVER_ADDRESS_PENDING;
    }

    unsigned int u32Address = m_aru32ServerAddresses[uServerIndex][0];
    m_pcsServerAddress->Exit("NetworkManager::GetServerAddressU32");
    return u32Address;
}

/**
  \brief Stores a server's port in the table (skipped, with an error, if the table is locked).
  \param uServerIndex  Server index.
  \param u16Port       Port.
*/
// 0x834AF958
void CNetworkManager::SetServerPort(unsigned int uServerIndex, unsigned short u16Port)
{
    if (uServerIndex > kServerCount)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName,
                  "CNetworkManager(Static): New server index out of bounds (%d).", uServerIndex);
        return;
    }

    if (!m_pcsServerAddress->TryEnter("CNetworkManager::SetServerPort"))
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName,
                  "CNetworkManager(Static): Can't set new port (%d) at index(%d).", u16Port, uServerIndex);
    }
    else
    {
        m_aru32ServerAddresses[uServerIndex][1] = u16Port;
        m_pcsServerAddress->Exit("CNetworkManager::SetServerPort");
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                  "CNetworkManager(Static): Set new port (%d) at index(%d).", u16Port, uServerIndex);
    }
}

/**
  \brief Reads a server's port from the table.
  \param uServerIndex  Server index.
  \return The port, or 0xFFFF if the table is locked.
*/
// 0x834AFA20
unsigned short CNetworkManager::GetServerPortU16(unsigned int uServerIndex)
{
    if (!m_pcsServerAddress->TryEnter("NetworkManager::GetServerPortU16"))
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                  "CNetworkManager(Static): Could not get access to server address/port array.");
        return 0xFFFF;
    }

    unsigned short u16Port = (unsigned short)m_aru32ServerAddresses[uServerIndex][1];
    m_pcsServerAddress->Exit("NetworkManager::GetServerPortU16");
    return u16Port;
}

/**
  \brief Closes the connection, if there is one.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_NETWORK_SOCKET_ERROR if the socket would not close (the manager is
          disconnected either way).
*/
// 0x834AFAA8
__MAD_INTERNAL_ERROR CNetworkManager::Disconnect()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_eNetworkStatus == NETWORK_STATUS_DISCONNECTED)
    {
        return MAD_INTERNAL_SUCCESS;
    }

    unsigned int u32Address = m_u32ConnectedAddress;
    char szAddress[kAddressStringLength];
    MassiveInet_ntop(kAddressFamilyInet, &u32Address, szAddress, kAddressStringLength);
    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Disconnecting from %s...", szAddress);

    if (m_Socket.Disconnect())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Successfully disconnected from %s", szAddress);
        SetStatus(NETWORK_STATUS_DISCONNECTED);
        m_u32ConnectedAddress = 0;
        return MAD_INTERNAL_SUCCESS;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "Failed to disconnected from %s", szAddress);
    SetStatus(NETWORK_STATUS_DISCONNECTED);
    m_u32ConnectedAddress = 0;
    return SetLastError(MAD_INTERNAL_NETWORK_SOCKET_ERROR);
}

/**
  \brief Drops the current request (CRequestObject::Cancel) and closes the connection.
*/
// 0x834AFBC0
void CNetworkManager::RemoveCurrentRequest()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pCurrentRequest = NULL;
    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Removed currently executing request.");
    Disconnect();
}

/**
  \brief Tells whether a request is being sent.
*/
// 0x834AFC30
int CNetworkManager::IsSending()
{
    return m_eNetworkStatus == NETWORK_STATUS_SENDING;
}

/**
  \brief Tells whether a response is being received.
*/
// 0x834AFC48
int CNetworkManager::IsReceiving()
{
    return m_eNetworkStatus == NETWORK_STATUS_RECEIVING;
}

/**
  \brief Marks the DNS lookup as running (the server addresses read as pending).
*/
// 0x834AFC60
void CNetworkManager::SetDNSPending()
{
    m_bDNSPending = 1;
}

/**
  \brief Marks the DNS lookup as done.
*/
// 0x834AFC70
void CNetworkManager::SetDNSFinished()
{
    m_bDNSPending = 0;
}

/**
  \brief Asks a running DNS thread to stop and waits for it, at most u64Timeout ms.
  \param u64Timeout  Longest wait in ms.
*/
// 0x834AFC80
void CNetworkManager::KillAndWaitForDNS(unsigned __int64 u64Timeout)
{
    if (!m_bDNSPending)
    {
        return;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Sending kill signal to DNS thread.");
    m_bKillDNS = 1;
    unsigned __int64 u64Start = CMassiveSystem::Instance()->GetSystemTime();
    while (m_bDNSPending)
    {
        if (CMassiveSystem::Instance()->GetSystemTime() - u64Start > u64Timeout)
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "DNS thread long than %I64d", u64Timeout);
            return;
        }
    }
}

/**
  \brief A heartbeat completed: it is no longer pending.
  \param pRequest  The heartbeat.
*/
// 0x834AFD20
void CNetworkManager::HandleResponse(CRequestObject *pRequest)
{
    m_pHeartbeatRequest = NULL;
    RemoveFromRequestCollection(pRequest);
}

/**
  \brief A heartbeat failed: it is no longer pending.
  \param pRequest  The heartbeat.
  \param eError    What went wrong (ignored).
*/
// 0x834AFD30
void CNetworkManager::HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError)
{
    m_pHeartbeatRequest = NULL;
    RemoveFromRequestCollection(pRequest);
}

/**
  \brief Creates and submits a heartbeat request, unless one is pending.
*/
// 0x834AFD40
void CNetworkManager::CreateHeartbeat()
{
    if (m_pHeartbeatRequest == NULL)
    {
        m_pHeartbeatRequest = new CRequestHeartbeat();
        if (m_pHeartbeatRequest == NULL)
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "Could not create heartbeat object");
        }
        else
        {
            m_pHeartbeatRequest->CreateRequest(this);
            m_pHeartbeatRequest->Submit();
        }
    }
    else
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                  "Heartbeat request is already pending, not creating another");
    }
}

/**
  \brief Restarts the heartbeat timer (any request to the session servers counts as a heartbeat).
*/
// 0x834AFDE0
void CNetworkManager::ResetHeartbeatWaitTime()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Reset Heartbeat wait timer.");
    m_i64HeartbeatWaitTime = 0;
}

/**
  \brief Creates the network manager (once): the server table lock and reference, the HTTP transaction, the receive
         buffer sized by the configuration flags (MAD_NETWORK_FAST 16 KB, MAD_NETWORK_SMALL 4 KB, else 8 KB, the
         socket buffer sizes too), and starts the DNS thread on the address list.
  \param pConfigFlags  The game's __MAD_CONFIG flags.
  \param pAddresses    Server names to resolve, or NULL.
  \return The network manager (also when it already existed), or NULL if a step failed.
*/
// 0x834AFE80
CNetworkManager *CNetworkManager::Initialize(CFlag *pConfigFlags, CMassiveList *pAddresses)
{
    if (m_pInstance == NULL)
    {
        m_pInstance = new CNetworkManager();
        if (m_pInstance == NULL)
        {
            CLog::Log(LOG_LEVEL_SEVERE, "CNetworkManager", "Could not create a new instance of CNetworkManager");
            return NULL;
        }

        if (m_pcsServerAddress == NULL)
        {
            CLog::Log(LOG_LEVEL_DEBUG, "CNetworkManager", "Lock for Server Address Array does not exist, creating it...");
            m_pcsServerAddress = new CMassiveCriticalSection("ServerAddressArray");
            if (m_pcsServerAddress == NULL)
            {
                CLog::Log(LOG_LEVEL_SEVERE, "CNetworkManager", "Could not create Server Array lock.");
                delete m_pInstance;
                m_pInstance = NULL;
                return NULL;
            }
        }

        m_u32ServerAddressReferences++;
        CLog::Log(LOG_LEVEL_DEBUG, "CNetworkManager", "Incrementing Server Array references. It now has %d references.",
                  m_u32ServerAddressReferences);

        m_pInstance->m_pTransaction = new CTransactionHTTP();
        if (m_pInstance->m_pTransaction == NULL)
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "Could not create transaction object");
            delete m_pInstance;
            m_pInstance = NULL;
            return NULL;
        }
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Successfully created transaction object");

        if (pConfigFlags->IsFlag(MAD_NETWORK_FAST))
        {
            m_i32SendBufferSize = kSocketBufferSizeFast;
            m_i32ReceiveBufferSize = kSocketBufferSizeFast;
        }
        else if (pConfigFlags->IsFlag(MAD_NETWORK_SMALL))
        {
            m_i32SendBufferSize = kSocketBufferSizeSmall;
            m_i32ReceiveBufferSize = kSocketBufferSizeSmall;
        }
        else
        {
            m_i32SendBufferSize = kSocketBufferSizeDefault;
            m_i32ReceiveBufferSize = kSocketBufferSizeDefault;
        }

        m_pInstance->m_pReceiveBuffer = (char *)InternalMalloc(m_i32ReceiveBufferSize);
        if (m_pInstance->m_pReceiveBuffer == NULL)
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "Could not allocate receive buffer");
            m_i32ReceiveBufferSize = 0;
            CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "NetworkManager intialization failed");
            delete m_pInstance;
            m_pInstance = NULL;
            return NULL;
        }
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Successfully allocated receive buffer(%d bytes)",
                  m_i32ReceiveBufferSize);

        m_bKillDNS = 0;
        m_bDNSPending = 1;
        if (pAddresses != NULL)
        {
            m_pInstance->ResolveAddresses(pAddresses);
        }

        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "NetworkManager successfully intialized");
    }
    else
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "NetworkManager was already initialized");
    }
    return m_pInstance;
}

/**
  \brief Sets how many bytes this tick may send or receive: the KB/s limit times the tick's length, or the socket
         buffer size when there is no limit.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_NETWORK_BAD_STATUS when neither sending nor receiving.
*/
// 0x834B0118
__MAD_INTERNAL_ERROR CNetworkManager::DetermineMaxBytes()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    float fElapsedSeconds = (float)(m_u64CurrentTime - m_u64LastTime) * 0.001f;

    if (m_eNetworkStatus == NETWORK_STATUS_SENDING)
    {
        if (m_u16MaxSendKBPS != 0)
        {
            m_i32MaxBytes = (int)((float)(m_u16MaxSendKBPS * 1024) * fElapsedSeconds);
            CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "BW Send Limit: %d bytes", m_i32MaxBytes);
        }
        else
        {
            m_i32MaxBytes = m_i32SendBufferSize;
        }
    }
    else if (m_eNetworkStatus == NETWORK_STATUS_RECEIVING)
    {
        if (m_u16MaxReceiveKBPS != 0)
        {
            m_i32MaxBytes = (int)((float)(m_u16MaxReceiveKBPS * 1024) * fElapsedSeconds);
            CLog::Log(LOG_LEVEL_TRACE, m_pInstance->m_szModuleName, "BW Receive Limit: %d bytes", m_i32MaxBytes);
        }
        else
        {
            m_i32MaxBytes = m_i32ReceiveBufferSize;
        }
    }
    else
    {
        return MAD_INTERNAL_NETWORK_BAD_STATUS;
    }
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Sends the next part of the request data (at most m_i32MaxBytes); once all is sent, starts receiving.
  \param pData    Request data.
  \param iLength  Request data length.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_NETWORK_SEND_ERROR after a fatal socket error (disconnected; the
          request is sent again from the start).
*/
// 0x834B0258
__MAD_INTERNAL_ERROR CNetworkManager::Send(void *pData, int iLength)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    int iBytesLeft = iLength - m_i32BytesSent;
    m_pCurrentRequest->SetStatus(REQUEST_STATUS_SENT);
    if (iBytesLeft == 0)
    {
        SetStatus(NETWORK_STATUS_RECEIVING);
        return MAD_INTERNAL_SUCCESS;
    }

    int iBytesToSend = m_i32MaxBytes;
    if (iBytesToSend == 0)
    {
        return MAD_INTERNAL_SUCCESS;
    }
    if (iBytesToSend >= iBytesLeft)
    {
        iBytesToSend = iBytesLeft;
    }

    int iBytesSent = m_Socket.Send((char *)pData + m_i32BytesSent, iBytesToSend);
    if (iBytesSent == -1 && m_Socket.IsFatalError())
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName,
                  "Fatal network error while sending.  Will try to send again.", iBytesSent);
        m_i32BytesSent = 0;
        Disconnect();
        return SetLastError(MAD_INTERNAL_NETWORK_SEND_ERROR);
    }

    m_i32BytesSent += iBytesSent;
    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Sent %d bytes", iBytesSent);
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Receives the next part of the response (at most m_i32MaxBytes) and hands it to the transaction; the first
         bytes switch the request to receiving and clear its buffer. A finished response frees the connection for the
         next request; a closed connection disconnects.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_NETWORK_RECV_ERROR after a fatal socket error or a connection closed
          before any response (disconnected; the request is resent if its data is still there, else it fails).
*/
// 0x834B0380
__MAD_INTERNAL_ERROR CNetworkManager::Receive()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    memset(m_pReceiveBuffer, 0, m_i32ReceiveBufferSize);

    if (m_i32MaxBytes == 0)
    {
        return MAD_INTERNAL_SUCCESS;
    }
    int iBytesToReceive = m_i32MaxBytes;
    if (iBytesToReceive > m_i32ReceiveBufferSize)
    {
        iBytesToReceive = m_i32ReceiveBufferSize;
    }

    int iBytesReceived = m_Socket.Receive(m_pReceiveBuffer, iBytesToReceive);
    if (iBytesReceived == -1)
    {
        if (m_Socket.IsFatalError())
        {
            // The request data is still in the buffer until the first response bytes replace it.
            if (m_pCurrentRequest->GetStatus() == REQUEST_STATUS_SENT)
            {
                CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName,
                          "Error while receiving.  Still have original request data, will try resending the request..");
                m_i32BytesSent = 0;
                Disconnect();
                return SetLastError(MAD_INTERNAL_NETWORK_RECV_ERROR);
            }
            else
            {
                CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName,
                          "Error while receiving.  Can not retry request since we don't have original request data.");
                m_pCurrentRequest->Error(REQUEST_ERROR_NETWORK);
                m_pCurrentRequest = NULL;
                Disconnect();
                return SetLastError(MAD_INTERNAL_NETWORK_RECV_ERROR);
            }
        }
        return MAD_INTERNAL_SUCCESS;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Received %d bytes", iBytesReceived);
    if (m_pCurrentRequest->GetStatus() != REQUEST_STATUS_RECEIVING)
    {
        if (iBytesReceived == 0)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName,
                      "Error while receiving.  Still have original request data, will try resending the request..");
            m_i32BytesSent = 0;
            Disconnect();
            return SetLastError(MAD_INTERNAL_NETWORK_RECV_ERROR);
        }

        m_pCurrentRequest->SetStatus(REQUEST_STATUS_RECEIVING);
        m_i32BytesSent = 0;
        m_pCurrentRequest->ResetDataBuffer();
    }

    if (m_pTransaction->ProcessResponse(m_pReceiveBuffer, iBytesReceived))
    {
        m_pCurrentRequest = NULL;
        m_i32BytesSent = 0;
        SetStatus(NETWORK_STATUS_CONNECTED);
    }

    // 0 bytes: the server closed the connection.
    if (iBytesReceived == 0)
    {
        Disconnect();
    }
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Starts a non-blocking connection to the current request's server. A request whose server address is 0
         fails; one whose address is pending waits.
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_NETWORK_ADDRESS_NOT_RESOLVED, or MAD_INTERNAL_NETWORK_SOCKET_ERROR.
*/
// 0x834B0548
__MAD_INTERNAL_ERROR CNetworkManager::Connect()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    unsigned int u32Address = GetServerAddressU32(m_pCurrentRequest->GetServerIndex());
    unsigned short u16Port = GetServerPortU16(m_pCurrentRequest->GetServerIndex());

    if (u32Address == 0)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName, "Server address is 0.0.0.0 for current request.");
        CLog::Log(LOG_LEVEL_SEVERE, m_pInstance->m_szModuleName,
                  "DNS must have failed for current request or we have not Located Services yet. Cancelling it.");
        m_pCurrentRequest->Error(REQUEST_ERROR_NETWORK);
        m_pCurrentRequest = NULL;
        return SetLastError(MAD_INTERNAL_NETWORK_ADDRESS_NOT_RESOLVED);
    }

    if (u32Address == SERVER_ADDRESS_PENDING)
    {
        return MAD_INTERNAL_SUCCESS;
    }

    unsigned int u32NetAddress = u32Address;
    char szAddress[kAddressStringLength];
    MassiveInet_ntop(kAddressFamilyInet, &u32NetAddress, szAddress, kAddressStringLength);
    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Connecting to %s on Port %d...", szAddress, u16Port);

    // The address is read again: the DNS thread may have changed it meanwhile.
    u32Address = GetServerAddressU32(m_pCurrentRequest->GetServerIndex());
    if (m_Socket.Connect(u32Address, u16Port, m_i32SendBufferSize, m_i32ReceiveBufferSize))
    {
        SetStatus(NETWORK_STATUS_CONNECTING);
        return MAD_INTERNAL_SUCCESS;
    }

    Disconnect();
    return SetLastError(MAD_INTERNAL_NETWORK_SOCKET_ERROR);
}

/**
  \brief Before shutdown: cancels the current request, unless it is an impression update or the close session.
*/
// 0x834B06A0
void CNetworkManager::PrepareForShutdown()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_pCurrentRequest != NULL && m_pCurrentRequest->GetRequestType() != REQUEST_TYPE_IMPRESSION_UPDATE &&
        m_pCurrentRequest->GetRequestType() != REQUEST_TYPE_CLOSE_SESSION)
    {
        m_pCurrentRequest->Cancel();
        RemoveCurrentRequest();
    }
}

/**
  \brief One step of the network: advances the timers, sends a heartbeat when due, deletes a finished DNS thread,
         takes the next request when the current one is done, then works the connection state: wait and connect,
         poll the connection attempt, send, receive, or (connected) disconnect after an idle timeout or for a request
         to another server.
*/
// 0x834B0710
void CNetworkManager::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    ClearLastError();

    if (m_u64LastTime == 0)
    {
        m_u64CurrentTime = m_u64LastTime = CMassiveSystem::Instance()->GetSystemTime();
    }
    else
    {
        m_u64LastTime = m_u64CurrentTime;
        m_u64CurrentTime = CMassiveSystem::Instance()->GetSystemTime();
    }

    if (CRequestObject::GetMassiveSessionID() != 0 && m_i64HeartbeatPeriod > 0)
    {
        m_i64HeartbeatWaitTime += m_u64CurrentTime - m_u64LastTime;
        if (m_i64HeartbeatWaitTime > m_i64HeartbeatPeriod && m_pHeartbeatRequest == NULL)
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Heartbeat wait timer has expired.");
            CreateHeartbeat();
        }
    }

    if (m_pDNSThread != NULL && !m_bDNSPending)
    {
        delete m_pDNSThread;
        m_pDNSThread = NULL;
    }

    if (m_pCurrentRequest == NULL || m_pCurrentRequest->IsComplete())
    {
        m_pCurrentRequest = CRequestManager::Instance()->GetNextRequest();
        m_i32BytesSent = 0;
        if (m_pCurrentRequest != NULL)
        {
            m_pTransaction->SetRequest(m_pCurrentRequest);
        }
    }

    switch (m_eNetworkStatus)
    {
        case NETWORK_STATUS_DISCONNECTED:
            m_i64ReconnectWaitTime -= m_u64CurrentTime - m_u64LastTime;
            if (m_pCurrentRequest != NULL && m_i64ReconnectWaitTime <= 0)
            {
                Connect();
                m_u64ConnectTime = 0;
            }
            break;

        case NETWORK_STATUS_CONNECTING:
            m_u64ConnectTime += m_u64CurrentTime - m_u64LastTime;
            if (m_Socket.IsConnected())
            {
                unsigned int u32Address = m_Socket.GetAddress();
                m_u16ConnectedPort = m_Socket.GetPort();
                m_u32ConnectedAddress = u32Address;
                char szAddress[kAddressStringLength];
                MassiveInet_ntop(kAddressFamilyInet, &u32Address, szAddress, kAddressStringLength);
                CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Successfully connected to %s...", szAddress);
                SetStatus(NETWORK_STATUS_SENDING);
            }
            else if (m_u64ConnectTime > kConnectTimeout)
            {
                CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Connection attempt has exceeded timeout of %d ms",
                          kConnectTimeout);
                Disconnect();
                // Wait a random time before the next attempt, so clients do not reconnect in step.
                srand((unsigned int)m_u64CurrentTime);
                m_i64ReconnectWaitTime = rand() % MAX_RECONNECT_WAIT;
                CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "Waiting %d ms before next connection attempt",
                          m_i64ReconnectWaitTime);
            }
            break;

        case NETWORK_STATUS_CONNECTED:
            if (m_pCurrentRequest == NULL)
            {
                m_u64IdleTime += m_u64CurrentTime - m_u64LastTime;
                if (m_u64IdleTime > kIdleTimeout)
                {
                    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                              "Idle timeout of %d ms has been exceeded.  Disconnecting...", kIdleTimeout);
                    Disconnect();
                }
            }
            else if (GetServerAddressU32(m_pCurrentRequest->GetServerIndex()) != SERVER_ADDRESS_PENDING)
            {
                // The connection is reused only for a request to the same server.
                if (m_u32ConnectedAddress == GetServerAddressU32(m_pCurrentRequest->GetServerIndex()) &&
                    m_u16ConnectedPort == GetServerPortU16(m_pCurrentRequest->GetServerIndex()))
                {
                    SetStatus(NETWORK_STATUS_SENDING);
                }
                else
                {
                    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                              "New request uses a different server.  Need to disconnect from current server.");
                    Disconnect();
                }
            }
            break;

        case NETWORK_STATUS_SENDING:
            if (m_pCurrentRequest != NULL)
            {
                m_u64IdleTime = 0;
                m_pTransaction->ProcessRequest();
                DetermineMaxBytes();
                Send(m_pCurrentRequest->GetData(), m_pCurrentRequest->GetDataLength());
                // Downloads and the locate service go to other servers: they do not keep the session alive.
                if (m_pCurrentRequest->GetRequestType() != REQUEST_TYPE_DOWNLOAD_BINARY &&
                    m_pCurrentRequest->GetRequestType() != REQUEST_TYPE_LOCATE_SERVICE)
                {
                    CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName,
                              "Resetting Heartbeat wait timer since current request is a Hearbeat Invalidator...");
                    ResetHeartbeatWaitTime();
                }
            }
            break;

        case NETWORK_STATUS_RECEIVING:
            if (m_pCurrentRequest != NULL)
            {
                m_u64IdleTime = 0;
                DetermineMaxBytes();
                Receive();
            }
            break;
    }
}

} // namespace MassiveAdClient3
