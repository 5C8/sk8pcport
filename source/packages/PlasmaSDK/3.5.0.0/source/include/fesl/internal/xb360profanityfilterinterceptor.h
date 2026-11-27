// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xb360ProfanityFilterInterceptor: answers the profanity filter requests of the online services with the Xbox Live string check.

#ifndef FESL_INTERNAL_XB360PROFANITYFILTERINTERCEPTOR_H
#define FESL_INTERNAL_XB360PROFANITYFILTERINTERCEPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ariestransport.h"
#include "heapstore.h"
#include "util.h"
#include "eastl/list.h"
#include "fesl/profanityfilterservice.h"

#include <xtl.h>
#include <xonline.h>

namespace Fesl {

struct CheckProfanityTranslatorData;
struct ProfanityTranslatorData;
class ProfanityFilterService;
class Transaction;
class Transactor;
class TransactorImpl;

/// AriesTransport placed in front of the internet transport (mInternetTransport) once tapped to a Transactor: the check
/// and filter profanity transactions of the profanity filter service are intercepted and their strings verified with
/// Xbox Live (ProfanityTranslatorData, one per request, kept in two lists); when the verification finishes its result is
/// merged into the response of the transaction. Idle drives the pending requests.
class Xb360ProfanityFilterInterceptor : public AriesTransport, private AriesTransportListener, public HeapStore
{
    struct XBLMessageHandle;
    typedef plasma_eastl::list<CheckProfanityTranslatorData *,plasma_eastl::allocator> CheckProfanityTranslators;
    typedef plasma_eastl::list<ProfanityTranslatorData *,plasma_eastl::allocator> ProfanityTranslators;
    plasma_eastl::list<CheckProfanityTranslatorData *,plasma_eastl::allocator> mCheckProfanityTranslators;
    plasma_eastl::list<ProfanityTranslatorData *,plasma_eastl::allocator> mFilterProfanityTranslators;
    bool mTapped;
    ProfanityFilterService *mProfanityFilterService;
    TransactorImpl *mTransactor;
    AriesTransport *mInternetTransport;

public:
    Xb360ProfanityFilterInterceptor(ProfanityFilterService *profanityFilterService);

    virtual ~Xb360ProfanityFilterInterceptor();

    void Tap(Transactor *t);

    void Untap();

    virtual void SetListener(AriesTransportListener *acl);

    virtual int Idle(unsigned long curMillis);

    virtual int SendPacket(AriesPacket *ap);

    virtual void ConnMade();

    virtual void ConnBroken();

    virtual void ConnError(int err);

    virtual void PacketArrived(AriesPacket &ap);

private:
    void Clear();

    void ClearCheckProfanityTranslators();

    void ClearFilterProfanityTranslators();

    void RemoveCheckProfanityTranslator(CheckProfanityTranslatorData *trData);

    void RemoveFilterProfanityTranslator(ProfanityTranslatorData *trData);

    void IdleCheckProfanityTranslators();

    void IdleFilterProfanityTranslators();

    void TransactionArrived(Transaction *res);

    void InterceptSendCheckProfanity(Transaction *ft);

    bool MustInterceptFilterProfanity(Transaction *ft);

    bool MustInterceptCheckProfanity(Transaction *ft);

    CheckProfanityTranslatorData *FindProfanityCheckTranslator(int tid);
};

/// GenericProfanityFilterTrasactionInterface over a Transaction: the strings to check (count, length, text) and whether
/// it is real time chat.
class CheckProfanityRequest : public GenericProfanityFilterTrasactionInterface
{
    Transaction *mTransaction;

public:
    CheckProfanityRequest(Transaction *ft);

    bool IsRealTimeChat();

    virtual int GetCount();

    virtual int GetStringLength(int index) const;

    virtual bool GetString(int index, char *buf, unsigned int bufSize) const;
};

/// State of one Xbox Live string verification (VerifyStrings of the strings of a request into mStringResults through an
/// _XOVERLAPPED, UpdateState from the result code) and of the Fesl transaction it belongs to; MergeResponse merges the
/// verification into the transaction response once both have finished (HasFinished).
struct ProfanityTranslatorData : public HeapStore
{
    AllocationArena mStringsArena;
    _XOVERLAPPED mOverlapped;
    _STRING_DATA *mStrings;
    _STRING_VERIFY_RESPONSE *mStringResults;
    unsigned int mResultCode;
    Transaction *mTxnResponse;
    char *mTxnBuf;
    bool mIsAsync;
    bool mIsVerifyStringComplete;
    bool mIsFeslTransactionComplete;

    ProfanityTranslatorData();

    virtual ~ProfanityTranslatorData();

    void VerifyStrings(GenericProfanityFilterTrasactionInterface &txn);

    void UpdateState(unsigned int result);

    void SetResponse(Transaction *txn);

    virtual void MergeResponse();

    bool HasFinished();
};

/// ProfanityTranslatorData of a check profanity request, found again by transaction id mTid.
struct CheckProfanityTranslatorData : public ProfanityTranslatorData
{
    int mTid;

    CheckProfanityTranslatorData();

    virtual ~CheckProfanityTranslatorData();

    virtual void MergeResponse();
};

/// Check profanity result the interceptor fills: SetFiltered marks the string at an index as profane.
class InternalCheckProfanityResult : public ProfanityFilterCheckProfanityResult
{
public:
    InternalCheckProfanityResult(Transaction *ft);

    void SetFiltered(int index);
};

/// Filter profanity result the interceptor fills: SetFiltered marks the string at an index as profane and
/// SetFilteredString replaces it by its filtered text.
class InternalFilterProfanityResult : public ProfanityFilterFilterProfanityResult
{
public:
    InternalFilterProfanityResult(Transaction *ft);

    void SetFiltered(int index);

    void SetFilteredString(int index);
};

} // namespace Fesl

#endif // FESL_INTERNAL_XB360PROFANITYFILTERINTERCEPTOR_H
