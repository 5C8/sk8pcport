// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Fesl::Xb360SessionHandler: deletes Xbox LIVE sessions in the background (XSessionDelete is asynchronous).
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/xb360sessionhandler.h"
Fesl::Xb360SessionHandler::Xb360SessionHandler() {}  // 0x83331318
#include "fesl/hubsingle.h"
Fesl::Xb360SessionHandler::~Xb360SessionHandler()  // 0x83331388
{
    // Sessions still being deleted are cancelled and closed now; the handler only idles while it has
    // sessions.
    bool aNeedToUnregisterAsIdler = mSessionData.size() > 0;

    SessionDataIterator aIterator = mSessionData.begin();

    // CleanUpSession erases the first element, so aIterator stays on the next one (cancelling does not
    // complete the operation).
    while (mSessionData.size() != 0)
    {
        XCancelOverlapped((*aIterator)->first);

        CleanUpSession(aIterator);
    }

    if (aNeedToUnregisterAsIdler)
    {
        UnregisterAsIdler();
    }
}
// 0x83331458
void Fesl::Xb360SessionHandler::CleanUpSession(void *aSessionHandle)
{
    unsigned int aSize = mSessionData.size();

    // The first session starts the idling (unregistered again by Idle once the last one is gone).

    bool aNeedToRegisterAsIdler = aSize == 0;

    // The overlapped structure must live until the deletion completes: temporary allocations of our own.

    void *aMemBlock = AllocatorImpl::InternalInstance()->Alloc(sizeof(XOVERLAPPED), ALLOCATION_TYPE_TEMPORARY_USE);



    XOVERLAPPED *aOverlapped = new (aMemBlock) XOVERLAPPED;

    // The pair kept in mSessionData: the overlapped structure and the session handle.

    aMemBlock = AllocatorImpl::InternalInstance()->Alloc(sizeof(SessionPair), ALLOCATION_TYPE_TEMPORARY_USE);



    SessionPair *aSessionPair = new (aMemBlock) SessionPair(aOverlapped, aSessionHandle);

    mSessionData.push_back(aSessionPair);

    memset(aOverlapped, 0, sizeof(XOVERLAPPED));

    // Asynchronous: Idle closes the handle and frees the memory once the operation completes.

    XSessionDelete(aSessionHandle, aOverlapped);

    if (aNeedToRegisterAsIdler)
    {
        RegisterAsIdler();
    }
}
// 0x833315C0
void Fesl::Xb360SessionHandler::Idle(unsigned long aCurrMillis)
{
    SessionDataIterator aEnd = mSessionData.end();
    SessionDataIterator aIterator = mSessionData.begin();

    // Every session whose deletion is no longer pending is cleaned up (succeeded or not).

    while (aIterator != aEnd)
    {
        if ((*aIterator)->first->InternalLow != ERROR_IO_PENDING)
        {
            CleanUpSession(aIterator);

            // Erased: aIterator is now on the next session, and the end has moved.
            aEnd = mSessionData.end();
        }
        else
        {
            // Still pending.

            ++aIterator;
        }
    }

    if (mSessionData.size() == 0)
    {
        // Nothing left to wait for.

        UnregisterAsIdler();
    }
}
// 0x83331688
void Fesl::Xb360SessionHandler::CleanUpSession(SessionDataIterator aSession)
{
    SessionPair *aSessionPair = *aSession;

    CloseHandle(aSessionPair->second);

    mSessionData.erase(aSession);

    // The overlapped structure and the pair were placed in temporary allocations by
    // CleanUpSession(void *): nothing to destroy, the memory goes back to the allocator.




    AllocatorImpl::InternalInstance()->Free(aSessionPair->first, ALLOCATION_TYPE_TEMPORARY_USE);







    AllocatorImpl::InternalInstance()->Free(aSessionPair, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83331740
void Fesl::Xb360SessionHandler::RegisterAsIdler()
{
    ServiceHubImpl *aServiceHub = static_cast<ServiceHubImpl *>(HubSingle::Instance());

    aServiceHub->AddIdler(this);
}
// 0x83331780
void Fesl::Xb360SessionHandler::UnregisterAsIdler()
{
    ServiceHubImpl *aServiceHub = static_cast<ServiceHubImpl *>(HubSingle::Instance());

    aServiceHub->RemoveIdler(this);
}
