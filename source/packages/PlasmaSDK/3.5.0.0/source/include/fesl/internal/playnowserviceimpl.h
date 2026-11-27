// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowServiceImpl: the Play Now service's implementation (playnowservice.cpp).

#ifndef FESL_INTERNAL_PLAYNOWSERVICEIMPL_H
#define FESL_INTERNAL_PLAYNOWSERVICEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowservice.h"
#include "fesl/gamebrowser/playnowoptions.h"

namespace Fesl {

class Owner;
class PlayNowOptionsImpl;
class PlayNowThresholdPairListImpl;
class ServiceHubImpl;
class Transaction;
class TransactionKind;
class Transactor;

/// Implementation of PlayNowService (0x134 bytes): encodes the Start/Cancel/GetStatus transactions and keeps, per
/// domain partition (PLAYNOW_MAX_FUNCTORS at once), the functors that get the session's status and debug updates.
class PlayNowServiceImpl : public PlayNowService, public ServiceImpl
{
public:
    /// A partition with a running session and its status and debug update functors.
    struct PartitionFunctorMapItem
    {
        DomainPartition mPartition;
        Functor2<Transaction *,void *> mStatusFunctor;
        Functor2<Transaction *,void *> mDebugUpdateFunctor;
    };

private:
    static bool msInitialized;
    static const unsigned int PLAYNOW_MAX_FUNCTORS;
    PlayNowServiceImpl::PartitionFunctorMapItem mPartitionFunctorMap[2];

public:
    PlayNowServiceImpl(ServiceHubImpl *shi);

    virtual ~PlayNowServiceImpl();

    void Init();

    void InitTxn(Transaction *ft, TransactionKind &kind);

    virtual void Start(Transaction *ft, PlayNowOptions *theOptions, const DomainPartition *partition, Functor2<Transaction *,void *> &statusFunctor, Functor2<Transaction *,void *> &debugUpdateFunctor);

    virtual void Cancel(Transaction *ft, __int64 sessionId, const DomainPartition *partition);

    virtual void GetStatus(Transaction *ft, __int64 sessionId, const DomainPartition *partition);

    virtual Transactor *GetTransactor();

    virtual const TransactionKind *GetTransactionKind(const Transaction *ft);

private:
    void EncodeSessionId(Transaction *ft, const char *prefix, __int64 id, const DomainPartition *partition);

    void EncodePlayerId(Transaction *ft, const char *prefix, const Owner &player);

    void EncodePartition(Transaction *ft, const char *prefix, const DomainPartition *partition);

    void EncodePreferenceFitThresholds(Transaction *ft, const char *prefix, const PlayNowThresholdPairListImpl *fitThresholdList, const char *prefName);

    int EncodePreferences(Transaction *ft, const char *prefix, PlayNowOptionsImpl *options);

    int EncodeFilters(Transaction *ft, const char *prefix, PlayNowOptionsImpl *options);

    void EncodeSessionType(Transaction *ft, const char *prefix, PlayNowOptions::SessionType playNowSessionType);

    void AddFunctors(const DomainPartition *partition, Functor2<Transaction *,void *> &statusFunctor, Functor2<Transaction *,void *> &debugUpdateFunctor);

    void ClearFunctors(const DomainPartition *partition);

    void OnStatus(Transaction *txn);













    static void _OnStatus(Transaction *txn, void *pn) { static_cast<PlayNowServiceImpl *>(pn)->OnStatus(txn); }  // 0x8326A200

    void OnUpdate(Transaction *txn);
    static void _OnUpdate(Transaction *txn, void *pn) { static_cast<PlayNowServiceImpl *>(pn)->OnUpdate(txn); }  // 0x8326A230

    const char *GetFireWallTypeStr() const;

    int EncodePingSites(Transaction *, const char *);

    void EncodeDebugThreshold(Transaction *ft, PlayNowOptions::DebugThreshold debugThreshold);

    void EncodeFirewallType(Transaction *ft, const char *prefix);
};

} // namespace Fesl

#endif // FESL_INTERNAL_PLAYNOWSERVICEIMPL_H
