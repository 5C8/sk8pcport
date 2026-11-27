// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::TransactionManager: the list of running online transactions.

#ifndef NET_NETTRANSACTIONMANAGER_H
#define NET_NETTRANSACTIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinterfaces.h"
#include "fesl/transaction.h"

namespace Sk8 {
namespace Net {

/// Predicate for eastl::find_if over the transaction list: true for the entry whose transaction has the given ID.
struct FindTransactionById
{
private:
    int mId;

public:
    FindTransactionById(int id);

    bool operator()(const eastl::pair<Ptr<ITransaction>,IEventListener *> &ptr) const;
};

/// Predicate for eastl::find_if over the transaction list: true for the entry that holds the given transaction.
struct FindTransactionByPtr
{
private:
    ITransaction *mPtr;

public:
    FindTransactionByPtr(ITransaction *ptr);

    bool operator()(const eastl::pair<Ptr<ITransaction>,IEventListener *> &ptr) const;
};

/// Runs the online (Plasma) transactions of the game, up to 32 at a time, each with its event listener. StartTransaction
/// starts one through its OnStart with the Fesl transaction and returns its ID (-1 when the list is full or the connection
/// is not ready), CancelTransaction cancels one by ID, and CallBack is the completion callback (reached through
/// TransactionCallback with the transaction as user data): it calls the transaction's OnCompleted and, when the
/// transaction is at the end of its chain or failed, sends its listener an OnTransactionComplete event and removes it,
/// otherwise it starts the transaction's next step. OnDisconnect drops them all.
class TransactionManager
{
    typedef eastl::pair<Ptr<ITransaction>,IEventListener *> TransactionPair;
    typedef eastl::fixed_vector<eastl::pair<Ptr<ITransaction>,IEventListener *>,32,1,eastl::allocator> TransactionPtrCont;
    IEventBroadcaster *mBroadcaster;
    eastl::fixed_vector<eastl::pair<Ptr<ITransaction>,IEventListener *>,32,1,eastl::allocator> mTransactions;
    Fesl::Transaction mFeslTransaction;

public:
    TransactionManager(IEventBroadcaster *broadcaster);

    ~TransactionManager();

    int StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener);

    void CancelTransaction(int transactionId);

    void CallBack(Fesl::Transaction *ftIn, ITransaction *transaction);

    void OnDisconnect();
};

void TransactionCallback(Fesl::Transaction *ftIn, void *userData);

} // namespace Net
} // namespace Sk8

#endif // NET_NETTRANSACTIONMANAGER_H
