// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 network manager: sends the queued requests to the ad servers and receives their responses.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestBuilder.h"
#include "MassiveSocket.h"

namespace MassiveAdClient3 {

class CFlag;
class CMassiveList;
class CMassiveThread;
class CMassiveCriticalSection;
class CRequestObject;
class CRequestHeartbeat;
class CTransactionHTTP;

/// Connection state of the network manager (CNetworkManager::Tick runs one step of it per call). Names are
/// reconstructed from what Tick does in each state.
enum __MASSIVE_ENUM_NETWORK_STATUS
{
    NETWORK_STATUS_DISCONNECTED = 0,    // Tick connects once the reconnect wait is over and a request is waiting
    NETWORK_STATUS_CONNECTING = 1,      // Connect started a non-blocking connect; Tick polls it (30 s timeout)
    NETWORK_STATUS_CONNECTED = 2,       // idle: the next request is sent, or the connection closed after an idle timeout
    NETWORK_STATUS_SENDING = 3,         // IsSending
    NETWORK_STATUS_RECEIVING = 4,       // IsReceiving
};

/// The library's single network manager (176 bytes, CNetworkManager::Instance): takes the next request from the
/// request manager, connects to the request's server (addresses from the DNS thread, ports from the locate service
/// response, both in a static table guarded by a lock), sends the request through the HTTP transaction, receives the
/// response into its receive buffer within the bandwidth limits, and sends heartbeats while a session is open. As a
/// request builder it owns the heartbeat requests.
class CNetworkManager : public CRequestBuilder
{
public:
    // 0x834A5310
    void SetMaxSendKBPS(unsigned short u16MaxSendKBPS)
    {
        m_u16MaxSendKBPS = u16MaxSendKBPS;
    }

    // 0x834A5318
    void SetMaxReceiveKBPS(unsigned short u16MaxReceiveKBPS)
    {
        m_u16MaxReceiveKBPS = u16MaxReceiveKBPS;
    }

    // 0x834A5320
    void SetHeartbeatPeriod(__int64 i64HeartbeatPeriod)
    {
        m_i64HeartbeatPeriod = i64HeartbeatPeriod;
    }

    // 0x834A5328
    static CNetworkManager *Instance()
    {
        return m_pInstance;
    }

    // 0x834AD3E8
    CRequestObject *GetCurrentRequest()
    {
        return m_pCurrentRequest;
    }

    static CNetworkManager *Initialize(CFlag *pConfigFlags, CMassiveList *pAddresses);
    static void Shutdown();
    int ResolveAddresses(CMassiveList *pAddresses);
    static void SetServerAddress(unsigned int uServerIndex, unsigned int u32Address);
    static unsigned int GetServerAddressU32(unsigned int uServerIndex);
    static void SetServerPort(unsigned int uServerIndex, unsigned short u16Port);
    static unsigned short GetServerPortU16(unsigned int uServerIndex);
    void RemoveCurrentRequest();
    static void SetDNSPending();
    static void SetDNSFinished();
    static void KillAndWaitForDNS(unsigned __int64 u64Timeout);
    void PrepareForShutdown();
    void Tick();

private:
    CNetworkManager();

    virtual ~CNetworkManager();

    virtual void HandleResponse(CRequestObject *pRequest);

    virtual void HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError);

    // 0x834AF478
    void SetStatus(__MASSIVE_ENUM_NETWORK_STATUS eStatus)
    {
        m_eNetworkStatus = eStatus;
    }

    __MAD_INTERNAL_ERROR Disconnect();
    int IsSending();
    int IsReceiving();
    void CreateHeartbeat();
    void ResetHeartbeatWaitTime();
    __MAD_INTERNAL_ERROR DetermineMaxBytes();
    __MAD_INTERNAL_ERROR Send(void *pData, int iLength);
    __MAD_INTERNAL_ERROR Receive();
    __MAD_INTERNAL_ERROR Connect();

    unsigned short m_u16MaxSendKBPS;                // 0x28: 0 = no limit (the send buffer size per tick)
    unsigned short m_u16MaxReceiveKBPS;             // 0x2A
    int m_i32MaxBytes;                              // 0x2C: bytes the current tick may send or receive
    char *m_pReceiveBuffer;                         // 0x30
    unsigned __int64 m_u64CurrentTime;              // 0x38: system time of this tick
    unsigned __int64 m_u64LastTime;                 // 0x40: system time of the previous tick
    unsigned __int64 m_u64IdleTime;                 // 0x48: time connected without a request
    unsigned __int64 m_u64ConnectTime;              // 0x50: time spent connecting
    __int64 m_i64ReconnectWaitTime;                 // 0x58: random wait before the next connection attempt
    __int64 m_i64HeartbeatWaitTime;                 // 0x60: time since the last request that resets the heartbeat
    __int64 m_i64HeartbeatPeriod;                   // 0x68: 60000 ms unless the locate service sends one
    CRequestObject *m_pCurrentRequest;              // 0x70
    CRequestHeartbeat *m_pHeartbeatRequest;         // 0x74: pending heartbeat
    CTransactionHTTP *m_pTransaction;               // 0x78
    unsigned int m_u32ConnectedAddress;             // 0x7C
    unsigned short m_u16ConnectedPort;              // 0x80
    int m_i32BytesSent;                             // 0x84: bytes of the current request sent so far
    __MASSIVE_ENUM_NETWORK_STATUS m_eNetworkStatus; // 0x88
    CMassiveSocket m_Socket;                        // 0x8C

    static int m_bDNSPending;
    static int m_i32ReceiveBufferSize;
    static unsigned int m_aru32ServerAddresses[16][2]; // per server index: address, port
    static int m_i32SendBufferSize;
    static CNetworkManager *m_pInstance;
    static CMassiveThread *m_pDNSThread;
    static int m_bKillDNS;
    static CMassiveCriticalSection *m_pcsServerAddress;
    static unsigned int m_u32ServerAddressReferences;
};

} // namespace MassiveAdClient3

#endif // NETWORKMANAGER_H
