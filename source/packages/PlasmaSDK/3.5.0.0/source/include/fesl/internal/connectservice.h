// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectService, the Plasma connect ("fsys") service interface, and the readers of its Hello, Goodbye
/// and GetPingSites results.

#ifndef FESL_INTERNAL_CONNECTSERVICE_H
#define FESL_INTERNAL_CONNECTSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "theaterservice.h"
#include "transactorimpl.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// Reader of the GetPingSites result: the least number of sites to ping ("minPingSitesToPing") and the ping
/// sites ("pingSite.[]": name, address and type of each), read one after another with GetNextPingSite.
class ConnectGetPingSitesResult
{
    Transaction *mTransaction;
    int mMinSitesToPing;
    int mCount;
    int mIndex;

public:
    ConnectGetPingSitesResult(Transaction *ft);

    // 0x832CA118
    int GetMinSitesToPing() const
    {
        return mMinSitesToPing;
    }

    // 0x832CA148
    int GetCount() const
    {
        return mCount;
    }

    bool GetNextPingSite(char *nameBuffer, unsigned int nameBufferSize, char *adrBuffer, unsigned int adrBufferSize, GameBrowserPingSiteType *siteType);

    void Reset();
};

/// Reader of a Goodbye request from the server: why the connection is closed ("reason", REASON_xxx).
class ConnectGoodbyeResult
{
public:
    enum
    {
        REASON_DUPLICATE_LOGIN = 2,
        REASON_MEMCHECK_FAIL = 4,
    };

private:
    Transaction *mTransaction;
    int mReason;

public:
    ConnectGoodbyeResult(Transaction *ft);

    // 0x8325EDF0
    int GetReason()
    {
        return mReason;
    }
};

/// Reader of the Hello result: the Theater and Messenger hosts and ports, the address remapping, the activity
/// timeout and the server time.
class ConnectHelloResult
{
    Transaction *mTransaction;
    char mTheaterHost[64];
    char mMessengerHost[64];
    char mAddressRemapping[1024];
    int mTheaterPort;
    int mMessengerPort;
    unsigned long mActivityTimeout;
    FeslDateTime mTime;

public:
    ConnectHelloResult(Transaction *ft);

    // 0x8325E808
    char *GetTheaterHost()
    {
        return mTheaterHost;
    }

    // 0x8325E838
    char *GetMessengerHost()
    {
        return mMessengerHost;
    }

    // 0x8325E868
    int GetTheaterPort()
    {
        return mTheaterPort;
    }

    // 0x8325E898
    int GetMessengerPort()
    {
        return mMessengerPort;
    }

    // 0x8325E8C8
    unsigned long GetActivityTimeout()
    {
        return mActivityTimeout;
    }

    // 0x8325E8F8
    char *GetAddressRemapping()
    {
        return mAddressRemapping;
    }

    // 0x8325E928
    const FeslDateTime *GetTime()
    {
        return &mTime;
    }
};

/// Interface of the Plasma connect service (implemented by ConnectServiceImpl): the Hello, Goodbye, Suicide and
/// GetPingSites transactions; GetTransactor returns the TransactorImpl (covariant with Service::GetTransactor).
class ConnectService : public Service
{
public:
    virtual ~ConnectService();

    virtual void Preconnect() = 0;

    virtual void Hello(Transaction *ft, const char *gameId, const char *sku, const char *locale, const char *gameVersion, const char *sdkVersion, const char *platform, const char *clientType) = 0;

    virtual void Goodbye(Transaction *ft, GoodbyeReason reason, const char *message) = 0;

    virtual void Suicide(Transaction *ft) = 0;

    virtual void GetPingSites(Transaction *ft) = 0;

    virtual TransactorImpl *GetTransactor() = 0;
};

Service *CreateConnectService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTSERVICE_H
