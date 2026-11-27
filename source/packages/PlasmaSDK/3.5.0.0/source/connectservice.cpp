// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectServiceImpl: the Plasma connect service "fsys" (Hello, Goodbye, Ping, Suicide, GetPingSites and the
/// server's MemCheck requests) and the readers of its results.

#include "fesl/internal/connectservice.h"

#include "cryptmd5.h"
#include "dirtydefs.h"
#include "dirtynet.h"
#include "lobbytagfield.h"
#include "netconn.h"
#include "fesl/debug.h"
#include "fesl/domainpartition.h"
#include "fesl/hubsingle.h"
#include "fesl/version.h"
#include "fesl/internal/ariesconn.h"
#include "fesl/internal/naming.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/connection/connectionimpl.h"

#include <stdio.h>
#include <string.h>
#include <winsockx.h>
#include <xtl.h>

namespace Fesl {

// The states of the FESL connection's state machine (kFeslConnConnected, kFeslConnReady) are in
// fesl/internal/transactorimpl.h, shared with the connection states.








enum
{
    kHelloTimeout = 10000   ///< ms the Hello transaction waits for its answer.
};

/// Service name of the connect service's transactions.
const char *CONNECT_SERVICE_NAME = "fsys";

/// The transactions of the connect service; ConnectServiceImpl::Init names them.
TransactionKind CONNECT_TXN_HELLO;
TransactionKind CONNECT_TXN_PING;
TransactionKind CONNECT_TXN_GOODBYE;
TransactionKind CONNECT_TXN_SUICIDE;
TransactionKind CONNECT_TXN_MEMCHK;
TransactionKind CONNECT_TXN_GETPINGSITES;

/// The connect service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gConnectServiceTxnKinds[] =
{
    &CONNECT_TXN_HELLO,
    &CONNECT_TXN_PING,
    &CONNECT_TXN_GOODBYE,
    &CONNECT_TXN_SUICIDE,
    &CONNECT_TXN_MEMCHK,
    &CONNECT_TXN_GETPINGSITES,
    NULL
};

static void HelloCallback(Transaction *t, void *obj);
static void PingCallback(Transaction *t, void *obj);
static void GoodbyeCallback(Transaction *t, void *obj);
static void MemCheckCallback(Transaction *t, void *obj);

/// Implementation of the Plasma connect service "fsys" (20 bytes): starts the Hello, Goodbye, GetPingSites, Ping,
/// Suicide and MemCheck transactions, answers the Ping, Goodbye and MemCheck requests that the server sends, and
/// listens to the FESL connection's state machine (it says Hello when the connection is made). Every member is
/// private: the service hub creates it through CreateConnectService and uses it as a ConnectService, the transactor
/// calls back into it through the static callbacks below.
class ConnectServiceImpl : private ConnectService, private ServiceImpl, private StateMachineListener
{
    friend Service *CreateConnectService(ServiceHubImpl *shi);
    friend void HelloCallback(Transaction *t, void *obj);
    friend void PingCallback(Transaction *t, void *obj);
    friend void GoodbyeCallback(Transaction *t, void *obj);
    friend void MemCheckCallback(Transaction *t, void *obj);

    ConnectServiceImpl(ServiceHubImpl *shi);

    void Init();

    virtual ~ConnectServiceImpl();

    void InitTxn(Transaction *ft, const char *txnType);

    virtual void OnStateChange(int newState, void *, void *);

    virtual void Preconnect();

    void HelloReceived(Transaction *t);

    void SetRemap(const char *remap);

    void PingReceived(Transaction *);

    void GoodbyeReceived(Transaction *t);

    void MemCheckReceived(Transaction *t);

    virtual void Hello(Transaction *ft, const char *gameId, const char *sku, const char *locale, const char *gameVersion, const char *sdkVersion, const char *platform, const char *clientType);

    virtual void Goodbye(Transaction *ft, GoodbyeReason reason, const char *message);

    virtual void GetPingSites(Transaction *ft);

    virtual void Ping(Transaction *ft);

    virtual void Suicide(Transaction *ft);

    virtual TransactorImpl *GetTransactor();

    virtual const TransactionKind *GetTransactionKind(const Transaction *ft);

    bool mHelloRecv;
    bool mMemcheckRespond;
    static bool mInitialized;
};

bool ConnectServiceImpl::mInitialized;

/**
  \brief Creates the connect service of a service hub and names its transactions (once for all instances).
  \param shi  The service hub.
*/
// 0x8325D5E0
ConnectServiceImpl::ConnectServiceImpl(ServiceHubImpl *shi)
    : ServiceImpl(shi)
{
    mMemcheckRespond = false;
    mHelloRecv = false;
    Init();
}

/**
  \brief Names the connect service's transaction kinds ("fsys" plus the transaction name) the first time it runs.
*/
// 0x8325D688
void ConnectServiceImpl::Init()
{
    if (!mInitialized)
    {
        CONNECT_TXN_HELLO.Init(CONNECT_SERVICE_NAME, "Hello");
        CONNECT_TXN_PING.Init(CONNECT_SERVICE_NAME, "Ping");
        CONNECT_TXN_GOODBYE.Init(CONNECT_SERVICE_NAME, "Goodbye");
        CONNECT_TXN_SUICIDE.Init(CONNECT_SERVICE_NAME, "Suicide");
        CONNECT_TXN_MEMCHK.Init(CONNECT_SERVICE_NAME, "MemCheck");
        CONNECT_TXN_GETPINGSITES.Init(CONNECT_SERVICE_NAME, "GetPingSites");
        mInitialized = true;
    }
}

/**
  \brief Destroys the connect service.
*/
// 0x8325E160
ConnectServiceImpl::~ConnectServiceImpl()
{
}

/**
  \brief Empties a transaction and makes it an "fsys" transaction of the given type.
  \param ft       The transaction.
  \param txnType  The transaction name ("Hello", "MemCheck"...), sent as TXN.
*/
// 0x8325DE08
void ConnectServiceImpl::InitTxn(Transaction *ft, const char *txnType)
{
    ft->Clear();
    ft->SetKind('fsys');
    ft->AddString("TXN", txnType);
}

/**
  \brief Says Hello when the FESL connection is made: sends the client string and type, sku, locale, client and
         SDK versions and platform, with HelloReceived as the callback, and clears the Hello and MemCheck flags.
  \param newState  The connection's new state.
*/
// 0x8325D790
void ConnectServiceImpl::OnStateChange(int newState, void *, void *)
{
    if (newState == kFeslConnConnected)
    {
        char buf[256];
        Transaction ft(buf, sizeof(buf));
        ServiceHubImpl *sh = GetServiceHubImpl();

        mHelloRecv = false;
        mMemcheckRespond = false;

        TitleInfoImpl *titleInfo = sh->GetTitleParameters()->GetTitleInfo();
        const char *clientString = sh->GetTitleParameters()->GetServerInfo()->GetClientString();
        const char *clientType = sh->GetTitleParameters()->GetServerInfo()->GetClientType();
        const ConnectionImpl *connImpl = static_cast<const ConnectionImpl *>(HubSingle::ConnInstance());
        const char *locale = connImpl->GetConnectionParameters()->GetLocale();

        Hello(&ft, clientString, titleInfo->GetSKU(), locale, titleInfo->GetClientVersion(), PlasmaVersion::GetVersionStr(), sh->GetPlatform(), clientType);
        GetTransactor()->Nonblock(&ft, HelloCallback, this, kHelloTimeout);

        XNADDR xnAddr;
        DWORD dwValue = XNetGetTitleXnAddr(&xnAddr);
        // The verify reports __LINE__: it is line 163 of the original file.
#line 163
        FESL_VERIFY(dwValue != XNET_GET_XNADDR_PENDING);
    }
}

/**
  \brief Prepares for a connection: listens to the transactor's state machine and handles the server's Ping, Goodbye
         and MemCheck requests.
*/
// 0x8325DAD0
void ConnectServiceImpl::Preconnect()
{
    TransactorImpl *ti = GetTransactor();

    ti->GetStateMachine()->AddListener(this, NULL);
    ti->SetAsyncCallback(CONNECT_TXN_PING, PingCallback, this);
    ti->SetAsyncCallback(CONNECT_TXN_GOODBYE, GoodbyeCallback, this);
    ti->SetAsyncCallback(CONNECT_TXN_MEMCHK, MemCheckCallback, this);
}

/**
  \brief Handles the Hello answer: takes over the server time, the default theater and messenger addresses, the
         domain partition, the activity timeout and the address remapping, logs the adjusted times, and makes the
         connection ready if the first MemCheck was already answered. A failed Hello disconnects.
  \param t  The answered Hello transaction.
*/
// 0x8325E378
void ConnectServiceImpl::HelloReceived(Transaction *t)
{
    ServiceHubImpl *sh = GetServiceHubImpl();

    if (!t->IsInError())
    {
        ConnectHelloResult chr(t);

        ConnectionImpl::Instance()->CalculateTimeDifference(chr.GetTime());

        Naming *ns = sh->GetNaming();
        ns->SetDefaultTheater(chr.GetTheaterHost(), chr.GetTheaterPort());
        ns->SetDefaultMessenger(chr.GetMessengerHost(), chr.GetMessengerPort());

        DomainPartition defaultDomainPartition("");
        DomainPartition::DecodeDomainPartititonFromTxn(&defaultDomainPartition, t);
        sh->GetNaming()->SetDefaultDomainPartition(&defaultDomainPartition);

        sh->GetFeslConn()->UseActivityTimeout(chr.GetActivityTimeout() * 1000);

        if (mMemcheckRespond && !mHelloRecv)
            GetTransactor()->GetStateMachine()->ChangeState(kFeslConnReady, NULL);

        SetRemap(chr.GetAddressRemapping());

        char localTime[32] = {0};
        char serverTime[32] = {0};
        char diffTime[65] = {0};
        ConnectionImpl::Instance()->GetServerTimeLocalTZ()->ToString(localTime, sizeof(localTime));
        ConnectionImpl::Instance()->GetServerTimeUTC()->ToString(serverTime, sizeof(serverTime));
        sprintf(diffTime, "%I64d", ConnectionImpl::Instance()->GetTimeDifference());
        Debug::Instance()->Logf(128, "Adjusted Local Time (Local Timezone): %s\n", localTime);
        Debug::Instance()->Logf(128, "Adjusted Local Time (Server Timezone, UTC): %s\n", serverTime);
        Debug::Instance()->Logf(128, "Time Difference (Seconds): %s\n", diffTime);

        mHelloRecv = true;
    }
    else
    {
        ConnectionImpl::Instance()->Disconnect(t->GetErrorCode(), ConnError_ConnFail, GOODBYE_CLIENT_NORMAL, "Hello txn is in error.");
    }
}

/**
  \brief Sets DirtySock's address remapping (secure mode only): each comma-separated "address mask service" entry
         of the Hello answer (at most 8) maps the addresses it matches to the host; without entries, 127.0.0.1 is.
  \param remap  The Hello answer's addressRemapping.
*/
// 0x8325E958
void ConnectServiceImpl::SetRemap(const char *remap)
{
    if (NetConnStatus('secu', 0, NULL, 0) == 0)
        return;

    SocketAddrMapT socketAddrMapping[8];
    int iSrcRemap = 0;
    int iRemap = 0;

    // The original tests remap != NULL || strlen(remap) != 0, so an empty string is parsed too and a NULL remap
    // goes to strlen.
    if (remap != NULL || strlen(remap) != 0)
    {
        char strRemapEntry[64];

        memset(socketAddrMapping, 0, sizeof(socketAddrMapping));
        for (iSrcRemap = 0, iRemap = 0; iRemap < 8; iSrcRemap++)
        {
            if (TagFieldGetDelim(remap, strRemapEntry, sizeof(strRemapEntry), "", iSrcRemap, ',') > 0)
            {
                char strAddr[64];
                char strMask[64];
                char strService[64];

                if (sscanf(strRemapEntry, "%s %s %s,", strAddr, strMask, strService) == 3)
                {
                    socketAddrMapping[iRemap].uAddr = SocketInTextGetAddr(strAddr);
                    socketAddrMapping[iRemap].uMask = SocketInTextGetAddr(strMask);
                    socketAddrMapping[iRemap].uRemap = NetConnStatus('host', 0, NULL, 0);
                    iRemap++;
                }
            }
            else
            {
                break;
            }
        }
    }

    if (iRemap > 0)
    {
        SocketControl(NULL, 'xmap', 0, socketAddrMapping, NULL);
        SocketControl(NULL, 'xdns', socketAddrMapping[0].uAddr, NULL, NULL);
    }
    else
    {
        memset(socketAddrMapping, 0, sizeof(socketAddrMapping));
        socketAddrMapping[0].uAddr = 0x7F000001;   // 127.0.0.1
        socketAddrMapping[0].uMask = 0xFFFFFFFF;
        socketAddrMapping[0].uRemap = NetConnStatus('host', 0, NULL, 0);
        SocketControl(NULL, 'xmap', 1, socketAddrMapping, NULL);
        SocketControl(NULL, 'xdns', 0x7F000001, NULL, NULL);
    }
}

/**
  \brief Answers the server's Ping request with a Ping.
*/
// 0x8325EC40
void ConnectServiceImpl::PingReceived(Transaction *)
{
    char buf[32];
    Transaction ft(buf, sizeof(buf));

    Ping(&ft);
    GetTransactor()->Respond(&ft);
}

/**
  \brief Handles the server's Goodbye: disconnects with the connection lost. Goodbye reason 4 is reported as error
         -207 and reason 2 as -204 (the code the other components give a duplicate login: communicator.cpp's
         "Admin Notice: Duplicate"); other reasons as 0.
  \param t  The Goodbye request.
*/
// 0x8325ED00
void ConnectServiceImpl::GoodbyeReceived(Transaction *t)
{
    ConnectGoodbyeResult res(t);
    int connerr = 0;
    char msg[256];

    if (res.GetReason() == 4)
        connerr = -207;
    else if (res.GetReason() == 2)
        connerr = -204;

    sprintf(msg, "Goodbye received - code %i, err %i", res.GetReason(), connerr);
    ConnectionImpl::Instance()->Disconnect(connerr, ConnError_ConnLost, GOODBYE_CLIENT_NORMAL, msg);
}

/**
  \brief Fills a Hello transaction: client string, sku, locale, platform, client and SDK versions, protocol version
         2.0, the packet fragmentation size and, when there is one, the client type. It may go out as soon as the
         connection is made.
  \param ft           The transaction.
  \param gameId       The client string (ServerInfo).
  \param sku          The title's SKU.
  \param locale       The connection's locale.
  \param gameVersion  The title's client version.
  \param sdkVersion   The Plasma SDK version.
  \param platform     The platform name.
  \param clientType   The client type, or NULL.
*/
// 0x8325DC28
void ConnectServiceImpl::Hello(Transaction *ft, const char *gameId, const char *sku, const char *locale, const char *gameVersion, const char *sdkVersion, const char *platform, const char *clientType)
{
    unsigned int fragmentationSize = ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetPacketFragmentationSize();

    InitTxn(ft, CONNECT_TXN_HELLO.GetTransactionName());
    ft->AddString("clientString", gameId);
    ft->AddString("sku", sku);
    ft->AddString("locale", locale);
    ft->AddString("clientPlatform", platform);
    ft->AddString("clientVersion", gameVersion);
    ft->AddString("SDKVersion", sdkVersion);
    ft->AddString("protocolVersion", "2.0");
    ft->AddInt("fragmentSize", fragmentationSize);
    ft->SetAllowedServiceState(kFeslConnConnected);

    if (clientType != NULL)
        ft->AddString("clientType", clientType);
}

/**
  \brief Fills a Goodbye transaction.
  \param ft       The transaction.
  \param reason   Why the client leaves; sent by name.
  \param message  A message sent along.
*/
// 0x8325DE60
void ConnectServiceImpl::Goodbye(Transaction *ft, GoodbyeReason reason, const char *message)
{
    InitTxn(ft, CONNECT_TXN_GOODBYE.GetTransactionName());

    const char *reasonTxt = "";
    switch (reason)
    {
    case GOODBYE_CLIENT_NORMAL:
        reasonTxt = "GOODBYE_CLIENT_NORMAL";
        break;
    }

    ft->AddString("reason", reasonTxt);
    ft->AddString("message", message);
}

/**
  \brief Fills a GetPingSites transaction.
  \param ft  The transaction.
*/
// 0x8325DF10
void ConnectServiceImpl::GetPingSites(Transaction *ft)
{
    InitTxn(ft, CONNECT_TXN_GETPINGSITES.GetTransactionName());
}

/**
  \brief Fills a Ping transaction.
  \param ft  The transaction.
*/
// 0x8325DF50
void ConnectServiceImpl::Ping(Transaction *ft)
{
    InitTxn(ft, CONNECT_TXN_PING.GetTransactionName());
}

/**
  \brief Fills a Suicide transaction.
  \param ft  The transaction.
*/
// 0x8325DF90
void ConnectServiceImpl::Suicide(Transaction *ft)
{
    InitTxn(ft, CONNECT_TXN_SUICIDE.GetTransactionName());
}

/**
  \brief Returns the transactor of the FESL connection.
*/
// 0x8325DFD0
TransactorImpl *ConnectServiceImpl::GetTransactor()
{
    return static_cast<TransactorImpl *>(GetServiceHubImpl()->GetFeslConnTransactor());
}

/**
  \brief Returns the connect service transaction kind named by a transaction's TXN, or NULL.
  \param ft  The transaction.
*/
// 0x8325E018
const TransactionKind *ConnectServiceImpl::GetTransactionKind(const Transaction *ft)
{
    char txnName[32];

    if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        return NULL;

    for (const TransactionKind **ftkpp = gConnectServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
    {
        const char *curName = (*ftkpp)->GetTransactionName();
        if (strcmp(curName, txnName) == 0)
            return *ftkpp;
    }

    return NULL;
}

/**
  \brief Creates the connect service of a service hub.
  \param shi  The service hub.
  \return     The service.
*/
// 0x83225AC0
Service *CreateConnectService(ServiceHubImpl *shi)
{
    // Through ConnectService: ServiceImpl is a Service too.
    return static_cast<ConnectService *>(new ConnectServiceImpl(shi));
}

/**
  \brief Destroys the connect service interface.
*/
// 0x83225B30
ConnectService::~ConnectService()
{
}

/**
  \brief Transactor callback of the Hello transaction.
  \param t    The answered transaction.
  \param obj  The ConnectServiceImpl.
*/
// 0x83225B68
static void HelloCallback(Transaction *t, void *obj)
{
    ConnectServiceImpl *csi = static_cast<ConnectServiceImpl *>(obj);
    csi->HelloReceived(t);
}

/**
  \brief Transactor callback of the server's Ping requests.
  \param t    The request.
  \param obj  The ConnectServiceImpl.
*/
// 0x83225BB0
static void PingCallback(Transaction *t, void *obj)
{
    ConnectServiceImpl *csi = static_cast<ConnectServiceImpl *>(obj);
    csi->PingReceived(t);
}

/**
  \brief Transactor callback of the server's Goodbye requests.
  \param t    The request.
  \param obj  The ConnectServiceImpl.
*/
// 0x83225BF8
static void GoodbyeCallback(Transaction *t, void *obj)
{
    ConnectServiceImpl *csi = static_cast<ConnectServiceImpl *>(obj);
    csi->GoodbyeReceived(t);
}

/**
  \brief Reads a Hello answer: the theater and messenger addresses, the address remapping, the activity timeout
         (200 s if missing) and the server's current time, which it logs.
  \param ft  The answered Hello transaction.
*/
// 0x83225C40
ConnectHelloResult::ConnectHelloResult(Transaction *ft)
{
    mTransaction = ft;
    mTheaterPort = mTransaction->GetInt("theaterPort", 0);
    mMessengerPort = mTransaction->GetInt("messengerPort", 0);
    mTransaction->GetString("theaterIp", mTheaterHost, sizeof(mTheaterHost));
    mTransaction->GetString("messengerIp", mMessengerHost, sizeof(mMessengerHost));
    mTransaction->GetString("addressRemapping", mAddressRemapping, sizeof(mAddressRemapping));
    mActivityTimeout = mTransaction->GetInt("activityTimeoutSecs", 200);

    char timeString[32] = {0};
    mTransaction->GetString("curTime", timeString, sizeof(timeString));
    mTime.SetDate(timeString);
    Debug::Instance()->Logf(128, "Current Time: %s\n", timeString);
}

/**
  \brief Reads a Goodbye request: its reason.
  \param ft  The request.
*/
// 0x83225E00
ConnectGoodbyeResult::ConnectGoodbyeResult(Transaction *ft)
    : mTransaction(ft)
{
    mReason = mTransaction->GetInt("reason", 0);
}

/**
  \brief Reads a GetPingSites answer: the least number of sites to ping and the number of sites.
  \param ft  The answered transaction.
*/
// 0x83225E60
ConnectGetPingSitesResult::ConnectGetPingSitesResult(Transaction *ft)
    : mTransaction(ft),
      mIndex(0)
{
    mMinSitesToPing = mTransaction->GetInt("minPingSitesToPing", 0);
    mCount = mTransaction->GetInt("pingSite.[]", 0);
}

/**
  \brief Reads the next ping site: its name, address and type.
  \param nameBuffer      Receives the name.
  \param nameBufferSize  Size of nameBuffer.
  \param adrBuffer       Receives the address.
  \param adrBufferSize   Size of adrBuffer (unused: the original passes nameBufferSize for the address too).
  \param siteType        Receives the type (-1 if missing).
  \return                false when there is no next site.
*/
// 0x83225EE8
bool ConnectGetPingSitesResult::GetNextPingSite(char *nameBuffer, unsigned int nameBufferSize, char *adrBuffer, unsigned int adrBufferSize, GameBrowserPingSiteType *siteType)
{
    char field[64];

    sprintf(field, "pingSite.%d.name", mIndex);
    if (!mTransaction->GetString(field, nameBuffer, nameBufferSize))
        return false;

    sprintf(field, "pingSite.%d.addr", mIndex);
    if (!mTransaction->GetString(field, adrBuffer, nameBufferSize))
        return false;

    sprintf(field, "pingSite.%d.type", mIndex);
    *siteType = static_cast<GameBrowserPingSiteType>(mTransaction->GetInt(field, -1));
    mIndex++;
    return true;
}

/// A memory range (address, length) that the connect memory check hashes (CMCKResponseMD5).
struct CMCKRange
{
    unsigned int adr;
    unsigned int length;
};

/// Bounds of the memory a MemCheck may hash: CMCKResponseMD5 skips ranges outside [_Cheat_uMinRange, _Cheat_uMaxRange).
static unsigned int _Cheat_uMinRange = 0;
static unsigned int _Cheat_uMaxRange = 0x2000000;

/**
  \brief Hashes memory ranges with MD5 for a MemCheck answer; stops at the first range that starts or ends at 0 and
         skips ranges outside the allowed bounds.
  \param ranges       The ranges.
  \param numCMCK      Number of ranges; none gives an empty key.
  \param pOutput      Receives the digest as a string.
  \param uOutputSize  Size of pOutput.
*/
// 0x832261F8
static void CMCKResponseMD5(CMCKRange *ranges, int numCMCK, char *pOutput, unsigned int uOutputSize)
{
    if (numCMCK > 0)
    {
        CryptMD5T CryptContext;
        unsigned int uRangeStart;
        unsigned int uRangeEnd;
        int i;

        CryptMD5Init(&CryptContext);
        for (i = 0; i < numCMCK; i++)
        {
            uRangeStart = ranges[i].adr;
            uRangeEnd = uRangeStart + ranges[i].length;
            if (uRangeStart != 0 && uRangeEnd != 0)
            {
                if (uRangeStart >= _Cheat_uMinRange && uRangeEnd < _Cheat_uMaxRange && uRangeStart < uRangeEnd)
                    CryptMD5Update(&CryptContext, (const void *)uRangeStart, uRangeEnd - uRangeStart);
            }
            else
            {
                break;
            }
        }
        CryptMD5Final(&CryptContext, pOutput, uOutputSize);
    }
    else
    {
        pOutput[0] = '\0';
    }
}

/// Reader of the server's MemCheck request (520 bytes): the salt, the check type and the memory ranges, which the
/// constructor turns into the CMCK key that MemCheckReceived sends back.
class ConnectMemCheckResult
{
    Transaction *mTransaction;
    char mCMCKKey[512];
    unsigned int mSalt;

public:
    ConnectMemCheckResult(Transaction *ft);

    char *GetCMCKKey();

    unsigned int GetSalt();
};

/**
  \brief Reads a MemCheck request and computes its key: for type 0 the MD5 of the ranges ("memcheck.%d.addr" as
         0x hex, "memcheck.%d.len"; at most 32), as hex, with its first 8 digits xored with the salt.
  \param ft  The request.
*/
// 0x8325EE20
ConnectMemCheckResult::ConnectMemCheckResult(Transaction *ft)
{
    mTransaction = ft;
    mCMCKKey[0] = '\0';
    mSalt = mTransaction->GetInt("salt", 0);

    int mType = mTransaction->GetInt("type", 0);
    int mNumChecks = mTransaction->GetInt("memcheck.[]", 0);

    if (mNumChecks > 0)
    {
        CMCKRange range[32];
        char memfield[32];
        char lenfield[32];
        int i;

        // The original does not limit mNumChecks to the 32 ranges.
        for (i = 0; i < mNumChecks; i++)
        {
            char hex[32];

            sprintf(memfield, "memcheck.%d.addr", i);
            sprintf(lenfield, "memcheck.%d.len", i);
            if (mTransaction->GetString(memfield, hex, sizeof(hex)))
                sscanf(hex, "0x%x", &range[i].adr);
            else
                range[i].adr = 0;
            range[i].length = mTransaction->GetInt(lenfield, 0);
        }

        switch (mType)
        {
        case 0:
            CMCKResponseMD5(range, mNumChecks, mCMCKKey, 33);
            break;
        }

        // The key's first 8 hex digits, xored with the salt.
        char c[16];
        unsigned int upperKey = 0;

        memset(c, 0, sizeof(c));
        strncpy(c, mCMCKKey, 8);
        sscanf(c, "%x", &upperKey);
        upperKey ^= mSalt;
        sprintf(c, "%08x", upperKey);
        strncpy(mCMCKKey, c, 8);
    }
}

/**
  \brief Returns the CMCK key, the answer to the MemCheck.
*/
// 0x8325F088
char *ConnectMemCheckResult::GetCMCKKey()
{
    return mCMCKKey;
}

/**
  \brief Transactor callback of the server's MemCheck requests.
  \param t    The request.
  \param obj  The ConnectServiceImpl.
*/
// 0x83226030
static void MemCheckCallback(Transaction *t, void *obj)
{
    ConnectServiceImpl *csi = static_cast<ConnectServiceImpl *>(obj);
    csi->MemCheckReceived(t);
}

/**
  \brief Answers the server's MemCheck request with its key. The first answer goes out while the connection is
         still kFeslConnConnected and makes it ready if the Hello answer is already in; later ones go out when ready.
  \param t  The request.
*/
// 0x83226078
void ConnectServiceImpl::MemCheckReceived(Transaction *t)
{
    if (!t->IsInError())
    {
        ConnectMemCheckResult chr(t);
        char buf[256];
        Transaction ft(buf, sizeof(buf));

        InitTxn(&ft, "MemCheck");
        ft.AddString("result", chr.GetCMCKKey());
        ft.SetAllowedServiceState(kFeslConnConnected + (mMemcheckRespond != false));
        GetTransactor()->Respond(&ft);

        if (mHelloRecv && !mMemcheckRespond)
            GetTransactor()->GetStateMachine()->ChangeState(kFeslConnReady, NULL);

        mMemcheckRespond = true;
    }
}

} // namespace Fesl
