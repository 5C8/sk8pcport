// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xb360SessionHandler: keeps the overlapped Xbox Live session operations until they complete.

#ifndef FESL_INTERNAL_XB360SESSIONHANDLER_H
#define FESL_INTERNAL_XB360SESSIONHANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include "idler.h"
#include "eastl/utility.h"
#include "eastl/vector.h"

#include <xtl.h>
#include <xbox.h>

namespace Fesl {

/// Idler that keeps the pending Xbox Live session operations (an _XOVERLAPPED and its session handle each): Idle cleans up
/// every session whose overlapped operation is no longer pending (CleanUpSession) and stops idling when none is left.
class Xb360SessionHandler : public Idler, public HeapStore
{
    typedef plasma_eastl::pair<_XOVERLAPPED *,void *> SessionPair;
    typedef plasma_eastl::vector<plasma_eastl::pair<_XOVERLAPPED *,void *> *,plasma_eastl::allocator> SessionDataVector;
    typedef plasma_eastl::pair<_XOVERLAPPED *,void *> **SessionDataIterator;
    plasma_eastl::vector<plasma_eastl::pair<_XOVERLAPPED *,void *> *,plasma_eastl::allocator> mSessionData;

public:
    Xb360SessionHandler();

    virtual ~Xb360SessionHandler();

private:
    void CleanUpSession(plasma_eastl::pair<_XOVERLAPPED *,void *> **aSession);

public:
    void CleanUpSession(void *aSessionHandle);

    virtual void Idle(unsigned long aCurrMillis);

private:
    void RegisterAsIdler();

    void UnregisterAsIdler();
};

} // namespace Fesl

#endif // FESL_INTERNAL_XB360SESSIONHANDLER_H
