// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorImpl, the Transactor of a Plasma connection, with the per-transaction state and
/// the async callback slots it keeps.

#ifndef FESL_INTERNAL_TRANSACTORIMPL_H
#define FESL_INTERNAL_TRANSACTORIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "allocimpl.h"
#include "ariestransport.h"
#include "heapstore.h"
#include "idler.h"
#include "util.h"
#include "eastl/fixed_vector.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"

#include <stddef.h>

namespace Fesl {

class ServiceHubImpl;
class StateMachine;
class Transaction;
class TransactorPacketize;

/// A callback registered with SetAsyncCallback for one kind of unsolicited transaction (TransactorImpl
/// keeps 32 of them).
class AsyncCallback
{
public:
    bool mUsed;
    TransactionKind mTxnKind;
    Functor2<Transaction *,void *> mFunctor;
    void *mUserData;

    // 0x83264318
    AsyncCallback()
        : mUsed(false),
          mUserData(NULL)
    {
        mFunctor.Clear();
    }
};

/// Reassembly buffer of an incoming transaction that arrives in fragments (allocated as
/// ALLOCATION_TYPE_LARGE_INBOUND_PACKET).
class IncomingFragmentData : public HeapStore
{
public:
    unsigned int mNaturalSize;
    unsigned int mBufferPos;
    char *mBuffer;

    // 0x83277A58
    IncomingFragmentData()
    {
        Clear();
    }

    // 0x83277CA0
    ~IncomingFragmentData()
    {
        AllocatorImpl::InternalInstance()->Free(mBuffer, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
        Clear();
    }

    // 0x83277A90
    void Clear()
    {
        mBufferPos = 0;
        mNaturalSize = 0;
        mBuffer = NULL;
    }
};

/// State of one outstanding transaction: id, state, the functor and user data that get the response,
/// the response, timeout time and fragment reassembly data.
class TransactionState
{
public:
    int mId;
    int mState;
    Functor2<Transaction *,void *> mFunctor;
    Transaction *mResponse;
    void *mUserData;
    unsigned long mTimeoutTime;
    IncomingFragmentData *mFragmentData;
    int mDebugOverrideError;

    // 0x8327E940
    TransactionState()
    {
        Clear();
    }

    // 0x8327E980
    ~TransactionState()
    {
        delete mFragmentData;
        Clear();
    }

    // 0x832779B0
    bool HasCallback()
    {
        return mFunctor.IsValid();
    }

    // 0x832779E8
    void DoCallback(Transaction *response)
    {
        mFunctor(response, mUserData);
    }

    // 0x83277BC8
    void Clear()
    {
        mState = 0;
        mId = 0;
        mResponse = NULL;
        mUserData = NULL;
        mTimeoutTime = 0;
        mFragmentData = NULL;
        mFunctor.Clear();
        mDebugOverrideError = 0;
    }
};

/// The Transactor of a Plasma connection: sends transactions over an AriesTransport (fragmenting large
/// ones), matches responses to the outstanding TransactionStates, times them out, and routes
/// unsolicited transactions to the async callbacks.
class TransactorImpl : public Transactor, public AriesTransportListener, public Idler, public HeapStore
{
    typedef plasma_eastl::fixed_vector<TransactionState,32,1> TransactionStateCollection;
    int mCurrentTid;
    int mCurrentAsyncTid;
    int mNumAsyncCallbacks;
    int mCallbackNestLevel;
    unsigned long mSoonestTimeout;
    unsigned int mPendingDebugErrors;
    AriesTransport *mTransport;
    TransactorPacketize *mPacketize;
    plasma_eastl::fixed_vector<TransactionState,32,1> mTransactions;
    AsyncCallback mAsyncCallbacks[32];
    StateMachine *mStateMachine;
    HeapList mSendQueue;
    ServiceHubImpl *mServiceHub;
    ErrorQueue mNonBlockError;

    int NextTid();

    void SetTimeout(TransactionState *fts, unsigned long timeout);

    void CheckTimeouts(unsigned long now);

    void ErrorOut(TransactionState *fts, int code);

    TransactionState *ReserveTxnState();

    TransactionState *FindTxnState(int tid);

    void ReleaseTxnState(TransactionState *fts);

    AsyncCallback *ReserveAsyncCallback();

    AsyncCallback *FindAsyncCallback(const TransactionKind *ftk);

    void ReleaseAsyncCallback(AsyncCallback *fac);

    bool AsyncEventCallback(Transaction *ft);

    void DiscardFragment(AriesPacket &fap);

    bool DefragmentTransaction(Transaction *ft, int tid);

    bool ProcessFragmentedPacket(Transaction *t, TransactionState *fts);

    int Send(Transaction *req, const char *logPrefix);

    int FragmentOutbound(Transaction *req);

    int QueuePacket(Transaction *req);

    AsyncCallback *FindChunkAsyncCallback(const char *chunkTxn);

public:
    void QueueError(int, void (*)(Transaction *, void *), void *);

    template <class T>
    void QueueError(int error, T *object, void (T::*cb)(Transaction *, void *), void *data);

private:
    // 0x83296248
    void QueueError(int error, Functor2<Transaction *,void *> &functor, void *data)
    {
        mNonBlockError.AddNewErrorCase(error, functor, data);
    }

    static bool GetAriesPacketFromTransaction(AriesPacket &fap, Transaction *req);

    void CheckDebugErrors();

public:
    TransactorImpl(ServiceHubImpl *shi);

    virtual ~TransactorImpl();

    static void *operator new(unsigned int, void *);

    // 0x8326F4F0
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "TransactorImpl");
    }

    static void *operator new[](unsigned int);

    virtual void ConnMade();

    virtual void ConnBroken();

    virtual void ConnError(int err);

    virtual void PacketArrived(AriesPacket &fap);

    virtual void Block(Transaction *req, Transaction *res, unsigned long timeoutMillis);

    virtual void Nonblock(Transaction *request, void (*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis);

    virtual void Nonblock(Transaction *req, Functor2<Transaction *,void *> &functor, void *userData, unsigned long timeoutMillis);

    virtual int Nonblock(Transaction *request);

    virtual void SetAsyncCallback(const TransactionKind &ftk, void (*cb)(Transaction *, void *), void *userData);

    virtual void SetAsyncCallback(const TransactionKind &ftk, Functor2<Transaction *,void *> &cb, void *userData);

    virtual void Cancel(int tid);

    void CancelByTransactorObject(void *obj);

    unsigned int CountAvailableTransactions() const;

    virtual void Idle(unsigned long curMillis);

    // 0x83277F60
    AriesTransport *GetTransport()
    {
        return mTransport;
    }

    void SetTransport(AriesTransport *fat);

    // 0x8325DBF8
    StateMachine *GetStateMachine()
    {
        return mStateMachine;
    }

    // 0x8326DED8
    TransactorPacketize *GetPacketize()
    {
        return mPacketize;
    }

    // 0x8326F528
    void SetPacketize(TransactorPacketize *p)
    {
        mPacketize = p;
    }

    virtual int Respond(Transaction *req);

    static int SendTransaction(Transaction *req, const char *logPrefix, AriesTransport *at);

    static void LogPacket(AriesPacket &fap, const char *note);
};

/**
  \brief Queues a non-blocking error for a member function of an object, which Idle() then calls
         back with the error transaction.
  \param error   The error code.
  \param object  The object whose member function is called back.
  \param cb      The member function.
  \param data    Passed through to cb.
*/
// 0x832961C8: <AssociationManagerImpl> (12 instantiations in the binary)
template <class T>
inline void TransactorImpl::QueueError(int error, T *object, void (T::*cb)(Transaction *, void *), void *data)
{
    Functor2Template<T, Transaction *, void *, void (T::*)(Transaction *, void *)> functor(object, &cb);
    QueueError(error, functor, data);
}

/// States of a transactor's connection state machine (TransactorImpl::GetStateMachine; FESL, messenger and theater
/// connections) that its users test. The transactor enters kFeslConnConnected when its socket is connected
/// (TransactorImpl::ConnMade); the connect service then says Hello, and moves the FESL machine on to kFeslConnReady once
/// both the Hello answer and its answer to the server's first MemCheck are done; kFeslConnDisconnected is a closed or
/// failed connection (the ErrorEvent of the change carries the error). Transaction::SetAllowedServiceState names the
/// state a transaction goes out in. Names guessed (plasma23, plasma41, plasma43).
enum
{
    kFeslConnDisconnected = 0,
    kFeslConnLookingUp    = 1,  // ServiceHubImpl::FeslConnect/MessengerConnect/TheaterConnect: the server's address is looked up
    kFeslConnConnecting   = 2,  // the NameLookupComplete*Cb callbacks: the socket connects
    kFeslConnConnected    = 3,
    kFeslConnReady        = 4
};

} // namespace Fesl

#endif // FESL_INTERNAL_TRANSACTORIMPL_H
