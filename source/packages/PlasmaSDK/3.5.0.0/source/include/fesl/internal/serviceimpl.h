// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ServiceImpl, the common base of the Fesl service implementations (keeps the service hub).

#ifndef FESL_INTERNAL_SERVICEIMPL_H
#define FESL_INTERNAL_SERVICEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include "fesl/service.h"

namespace Fesl {

class ServiceHubImpl;
class StateMachineListener;

/// Common base of the service implementations: a Service allocated through HeapStore that knows the
/// service hub it belongs to, with the service state and its state listeners.
class ServiceImpl : public HeapStore, private Service
{
    ServiceHubImpl *mServiceHubImpl;

public:
    /**
      \brief Constructs the service of a service hub.
      \param sh  The service hub the service belongs to.
    */
    // The comments below keep the members on the lines the binary's line rows give them (constructor
    // 37, destructor brace 43, GetServiceHubImpl brace 50).


    // 0x832538C8
    ServiceImpl(ServiceHubImpl *sh)
    {
        mServiceHubImpl = sh;   // assigned in the body: the store has its own line row
    }

    virtual ~ServiceImpl()  // 0x832539A8
    {
    }

    /**
      \brief Returns the service hub the service belongs to.
    */
    virtual ServiceHubImpl *GetServiceHubImpl()  // 0x83253920
    {
        return mServiceHubImpl;
    }

    int GetState();

    void AddStateListener(StateMachineListener *sml, void *listenerInfo);

    void RemoveStateListener(StateMachineListener *sml);
};

} // namespace Fesl

#endif // FESL_INTERNAL_SERVICEIMPL_H
