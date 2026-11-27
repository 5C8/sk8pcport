// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowService (the Play Now matchmaking service's interface) and the readers of its responses.

#ifndef FESL_INTERNAL_PLAYNOWSERVICE_H
#define FESL_INTERNAL_PLAYNOWSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attributemapimpl.h"
#include "theaterservice.h"
#include "fesl/domainpartition.h"

namespace Fesl {

class AttributeMap;
class PlayNowOptions;
class ServiceHubImpl;
class Transaction;

/// The Play Now service (implemented by PlayNowServiceImpl): starts a matchmaking session with the given options, polls
/// or cancels it; status and debug updates go to the functors given to Start.
class PlayNowService : public Service
{
public:
    virtual ~PlayNowService();

    virtual void Start(Transaction *, PlayNowOptions *, const DomainPartition *, Functor2<Transaction *,void *> &, Functor2<Transaction *,void *> &) = 0;

    virtual void Cancel(Transaction *, __int64, const DomainPartition *) = 0;

    virtual void GetStatus(Transaction *, __int64, const DomainPartition *) = 0;
};

/// Reader of a Start response: the id and partition of the new session.
class PlayNowStartResult
{
    __int64 mId;
    DomainPartition mPartition;

public:
    PlayNowStartResult(Transaction *ft);










































































    __int64 GetSessionId() const { return mId; }  // 0x832C8848

    const DomainPartition *GetPlayNowPartition() const;
};

/// Reader of a Status transaction: the session's id, partition and state, and its other values as an AttributeMap
/// ("props.{name}").
class PlayNowStatusResult
{
    __int64 mId;
    DomainPartition mPartition;
    PlayNowSessionState mState;
    Transaction *mTransaction;
    TransactionAttributeMap mAttributeMap;

public:
    PlayNowStatusResult(Transaction *ft);










    __int64 GetSessionId() const { return mId; }  // 0x832C88D0






    const DomainPartition *GetPlayNowPartition() const { return &mPartition; }  // 0x8326A310






    PlayNowSessionState GetSessionState() const { return mState; }  // 0x832C8900










    const AttributeMap *GetAttributes() const { return &mAttributeMap; }  // 0x832C8930
};

/// Reader of an Update transaction: the session's id and partition, the update type and, for "debug" updates, the
/// server's debug trace (owned by the reader).
class PlayNowUpdateResult
{
    __int64 mId;
    DomainPartition mPartition;
    char mUpdateType[128];
    bool mIsDebugUpdate;
    char *mDebugMessage;

public:
    PlayNowUpdateResult(Transaction *ft);

    ~PlayNowUpdateResult();

    __int64 GetSessionId() const;












    const DomainPartition *GetPlayNowPartition() const { return &mPartition; }  // 0x8326A370




    const char *GetDebugMessage() const { return mDebugMessage; }  // 0x832C8878

    const char *GetUpdateType() const;







    bool IsDebugUpdate() const { return mIsDebugUpdate; }  // 0x8326A3A0
};

Service *CreatePlayNowService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_INTERNAL_PLAYNOWSERVICE_H
