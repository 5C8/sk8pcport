// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslNamingImpl: the naming service (asynchronous DirtySock host name lookups for the Fesl, Theater and
/// Messenger connections, and the default Theater/Messenger hosts and domain partition).

#include "dirtynet.h"
#include "protoname.h"
#include "fesl/debug.h"
#include "fesl/domainpartition.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/idler.h"
#include "fesl/internal/naming.h"
#include "fesl/internal/servicehubimpl.h"

#include <assert.h>
#include <string.h>

namespace Fesl {

/// Lookups in flight at most, and what FindFreeCallbackStruct returns when all of them are in use.
enum { NAMING_MAX_LOOKUPS = 4, NAMING_TOO_MANY_LOOKUPS = -1 };

/// One host lookup in flight: the callback that gets the port and address, the port and the DirtySock host entry.
struct LookUpCallbackData
{
    Functor2<int,int> namingCb;
    int port;
    HostentT *host;



    // 0x83269680
    LookUpCallbackData() : namingCb()
    {

        Clear();
    }
    // 0x832696C0
    void Clear()
    {
        namingCb.Clear();
        port = 0;
        host = NULL;
    }
};
/// The naming service: GetAddress starts lookups, Idle (registered while any is in flight) calls back the done ones.
class FeslNamingImpl : private Naming, private Idler, private HeapStore
{
    friend class Naming;
    LookUpCallbackData mLookUpCallbackDataArray[NAMING_MAX_LOOKUPS];
    int mNumCurrentLookups;
    ServiceHubImpl *mCreatingObject;
    char mDefaultTheaterHostname[64];
    char mDefaultMessengerHostname[64];
    int mDefaultTheaterPort;
    int mDefaultMessengerPort;
    DomainPartition mDefaultDomainPartition;
    // 0x832695A0
    FeslNamingImpl(ServiceHubImpl *creatingObject) : mDefaultDomainPartition("")
    {

        mCreatingObject = creatingObject;
        mNumCurrentLookups = 0;
        mDefaultTheaterHostname[0] = 0;
        mDefaultMessengerHostname[0] = 0;
        mDefaultTheaterPort = mDefaultMessengerPort = 0;
    }
    // 0x83269F60
    virtual ~FeslNamingImpl()
    {
        // Idling only while lookups are in flight.
        if (mNumCurrentLookups > 0)
        {
            mCreatingObject->RemoveIdler(this);
        }
    }


    /// The index of a free lookup slot (one without a callback), NAMING_TOO_MANY_LOOKUPS if none is.
    // 0x832698C8
    int FindFreeCallbackStruct()
    {
        for (int i = 0; i < NAMING_MAX_LOOKUPS; i++)
        {
            // A slot is in use while it has a callback.
            if (!mLookUpCallbackDataArray[i].namingCb.IsValid())
            {

                return i;
            }
        }

        return NAMING_TOO_MANY_LOOKUPS;
    }
    // 0x83269700
    virtual int GetAddress(const char *name, int port, Functor2<int,int> &namingCb)
    {
        if (mNumCurrentLookups < NAMING_MAX_LOOKUPS)
        {
            // A free slot gets the callback, the port and the lookup; Idle polls it from now on (the first
            // lookup registers it).

            int lookupIndex = FindFreeCallbackStruct();

            // (mNumCurrentLookups counts the slots in use, so there is one.)

            FESL_ASSERT(lookupIndex != NAMING_TOO_MANY_LOOKUPS);

            mLookUpCallbackDataArray[lookupIndex].namingCb = namingCb;
            mLookUpCallbackDataArray[lookupIndex].port = port;

            // Ten seconds at most.
            mLookUpCallbackDataArray[lookupIndex].host = ProtoNameAsync(name, 10000);


            mNumCurrentLookups++;


            if (mNumCurrentLookups == 1)
            {
                mCreatingObject->AddIdler(this);
            }

            return 0;
        }
        else
        {
            return -1;
        }
    }
    // 0x83269958
    virtual void Idle(unsigned long)
    {
        for (int i = 0; i < NAMING_MAX_LOOKUPS; i++)
        {
            if (mLookUpCallbackDataArray[i].namingCb.IsValid())
            {
                // A slot in use: done once DirtySock has resolved the name (or given up).

                LookUpCallbackData &data = mLookUpCallbackDataArray[i];
                if (data.host != NULL && data.host->Done(data.host) != 0)
                {
                    // The last lookup done ends the idling.
                    mNumCurrentLookups--;

                    if (mNumCurrentLookups < 1)
                    {

                        mCreatingObject->RemoveIdler(this);
                    }

                    // The address is 0 when the lookup failed.
                    data.namingCb(data.port, data.host->addr);

                    Debug::Instance()->Logf(256, "name: %s,port: %d,address: %d\n", data.host->name, data.port, data.host->addr);

                    data.host->Free(data.host);

                    data.Clear();
                }
            }
        }
    }
    /// Looks up the Fesl connection host "<gameId>.fesl[.<environment>].ea.com" (locale is not used).
    // 0x83269B20
    virtual int GetFeslConnHost(const char *gameId, const char *locale, const char *environment, int feslPort, Functor2<int,int> &namingCb)
    {
        const unsigned int MAX_HOST_NAME_LEN = 130;
        char name[MAX_HOST_NAME_LEN];
        name[0] = 0;

        // (The longest suffix: ".fesl", "." and ".ea.com".)
        if (strlen(gameId) + strlen(environment) + strlen(".fesl..ea.com") < MAX_HOST_NAME_LEN)
        {
            // Binary bug, kept: environment is measured above before the NULL check below.
            strcat(name, gameId);
            strcat(name, ".fesl");
            if (environment != NULL && environment[0] != 0)
            {
                strcat(name, ".");
                strcat(name, environment);
            }
            strcat(name, ".ea.com");

            return GetAddress(name, feslPort, namingCb);
        }
        else
        {
            assert(false);
            return 0;
        }
    }

    // 0x83269C88
    virtual int GetMessengerConnHost(const char *, const char *, int overridePort, Functor2<int,int> &namingCb)
    {
        return GetAddress(mDefaultMessengerHostname, overridePort > 0 ? overridePort : mDefaultMessengerPort, namingCb);
    }

    // 0x83269D18
    virtual int GetTheaterConnHost(const char *, const char *, int overridePort, Functor2<int,int> &namingCb)
    {
        return GetAddress(mDefaultTheaterHostname, overridePort > 0 ? overridePort : mDefaultTheaterPort, namingCb);
    }

    // 0x83269DA8
    virtual void SetDefaultTheater(const char *host, int port)
    {
        strncpy(mDefaultTheaterHostname, host, sizeof(mDefaultTheaterHostname));
        mDefaultTheaterPort = port;
    }

    // 0x83269DF0
    virtual void SetDefaultMessenger(const char *host, int port)
    {
        strncpy(mDefaultMessengerHostname, host, sizeof(mDefaultMessengerHostname));
        mDefaultMessengerPort = port;
    }
    // 0x83269E38
    virtual const DomainPartition *GetDefaultDomainPartition() const
    {
        return &mDefaultDomainPartition;
    }
    // 0x83269E68
    virtual void SetDefaultDomainPartition(const DomainPartition *domainPartition)
    {
        mDefaultDomainPartition = *domainPartition;
    }

    // 0x83269EA8
    virtual const char *GetDefaultMessengerHostname() const
    {
        return mDefaultMessengerHostname;
    }

    // 0x83269ED8
    virtual int GetDefaultMessengerPort() const
    {
        return mDefaultMessengerPort;
    }
};

// Naming


/// Makes the naming service.
// 0x832310E0
Naming *Naming::Create(ServiceHubImpl *creatingObject)
{
    return new FeslNamingImpl(creatingObject);
}
// 0x83231150
Naming::~Naming()
{
}

} // namespace Fesl
