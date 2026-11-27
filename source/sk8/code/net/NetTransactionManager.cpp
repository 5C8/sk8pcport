// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::TransactionManager: runs the game's transactions (chains of Fesl transactions) one Fesl
/// transaction at a time and reports each finished one to its listener.

#include "nettransactionmanager.h"
#include "netoutputevent.h"
#include "NetUtil.h"
#include "fesl/feslgeneral.h"

/// Buffer of the Fesl transaction the manager runs every transaction in.
static char sTransactionBuffer[102400];
/// The manager (one at a time): TransactionCallback hands the Fesl callbacks to it.
static Sk8::Net::TransactionManager *gTransactionManager;

namespace Sk8 {
namespace Net {

/// The most transactions the manager runs at once.
enum { MAX_NUMBER_OF_SIMULTANOUS_TRANSACTIONS = 32 };

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief Finds the transaction whose id is id.
*/
// 0x82CC3258
FindTransactionById::FindTransactionById(int id)
    : mId(id)
#line 17
{
}

/**
  \brief Whether the entry's transaction has the id.
*/
// 0x82CCFB10
bool FindTransactionById::operator()(const eastl::pair<Ptr<ITransaction>,IEventListener *> &ptr) const
#line 20
{
    return ptr.first->GetTransactionId() == mId;
}

/**
  \brief Finds the entry of the transaction ptr points at.
*/
// 0x82CC3268
FindTransactionByPtr::FindTransactionByPtr(ITransaction *ptr)
    : mPtr(ptr)
#line 43
{
}

/**
  \brief Whether the entry holds the transaction.
*/
// 0x82CCFBB0
bool FindTransactionByPtr::operator()(const eastl::pair<Ptr<ITransaction>,IEventListener *> &ptr) const
#line 46
{
    return ptr.first.get() == mPtr;
}

/**
  \brief The Fesl completion callback of every transaction: hands it to the manager.
  \param ftIn      The Fesl transaction.
  \param userData  The ITransaction it ran.
*/
// 0x82CFBAD0
void TransactionCallback(Fesl::Transaction *ftIn, void *userData)
#line 58
{
    gTransactionManager->CallBack(ftIn, static_cast<ITransaction *>(userData));
}

/**
  \brief Makes the manager (there is one at a time).
  \param broadcaster  Gets the completion events.
*/
// 0x82CE63C8
TransactionManager::TransactionManager(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster), mFeslTransaction(sTransactionBuffer, sizeof(sTransactionBuffer))
#line 68
{
    XCORE_ASSERT(gTransactionManager == NULL);
    gTransactionManager = this;
}

// 0x82CE1BF0
TransactionManager::~TransactionManager()
#line 76
{
    XCORE_ASSERT(gTransactionManager == this);
    gTransactionManager = NULL;
}

/**
  \brief Cancels a running transaction and drops it (no completion event).
  \param transactionId  Its id (StartTransaction).
*/
// 0x82CF7660
void TransactionManager::CancelTransaction(int transactionId)
#line 84
{
    if (transactionId >= 0 && IsConnected())
    {
        TransactionPtrCont::iterator it = eastl::find_if(mTransactions.begin(), mTransactions.end(), FindTransactionById(transactionId));
        if (it != mTransactions.end())
        {
            // A reference of its own: erase releases the entry's.
            Ptr<ITransaction> ptr = it->first;
            ptr->Cancel();
            mTransactions.erase(it);
        }
    }
    else
    {
#line 101
        XCORE_SPAM("WARNING: TransactionManager::CancelTransaction, invalid transactionId %d or transaction mgr is disconnecting.\n", transactionId);
    }
}

/**
  \brief Starts a transaction (its first Fesl transaction).
  \param transaction  The transaction.
  \param listener     Gets the completion event (or NULL).
  \return             The transaction's id, -1 when it could not start (too many running, or Fesl
                      is disconnecting).
*/
// 0x82CFBAF0
int TransactionManager::StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener)
#line 108
{
    int transactionId = -1;

    if (static_cast<int>(mTransactions.size()) <= MAX_NUMBER_OF_SIMULTANOUS_TRANSACTIONS)
    {
        if (IsConnected())
        {
            mTransactions.push_back(eastl::make_pair(transaction, listener));
            transactionId = transaction->OnStart(&mFeslTransaction, TransactionCallback, transaction.get());
        }
        else
#line 119
            XCORE_PRINT("Plasma", "WARNING: TransactionManager::StartTransaction, transaction mgr is disconnecting.\n");

#line 122
        XCORE_PRINT("Plasma", "INFO: TransactionManager::StartTransaction id:%d \n", transactionId);
    }
    else
    {
#line 126
        XCORE_PRINT("Plasma", "INFO: TransactionManager::StartTransaction failed,  MAX_NUMBER_OF_SIMULTANOUS_TRANSACTIONS reached\n");
    }

    return transactionId;
}

/**
  \brief A Fesl transaction completed: reads its results into the transaction, then starts the
         next Fesl transaction of the chain, or sends the completion event and drops the
         transaction when the chain ended or failed. Cancelled transactions are ignored.
  \param ftIn         The Fesl transaction.
  \param transaction  The transaction it ran.
*/
// 0x82CF7798
void TransactionManager::CallBack(Fesl::Transaction *ftIn, ITransaction *transaction)
#line 135
{
    XCORE_SPAM("INFO:TransactionManager::CallBack transaction id:%d \n", ftIn->GetId());

    if (IsConnected())
    {
        if (ftIn->IsInError() && ftIn->GetErrorCode() == Fesl::ERR_CANCELLED)
        {
#line 141
            XCORE_SPAM("ERROR: TransactionManager::CallBack transaction canceled.\n");
            ftIn->GetErrorCode();   // (result unused, as in the binary)
        }
        else
        {
            TransactionPtrCont::iterator it = eastl::find_if(mTransactions.begin(), mTransactions.end(), FindTransactionByPtr(transaction));
#line 152
            XCORE_ASSERT(it != mTransactions.end());

            it->first->OnCompleted(ftIn);
            if (it->first->IsEndOfTransactionChain() || it->first->HasError())
            {
                if (it->second != NULL)
                    mBroadcaster->BroadcastEvent(OutputEvent_OnTransactionComplete(it->first), it->second);

                mTransactions.erase(it);
            }
            else
            {
                it->first->OnStart(&mFeslTransaction, TransactionCallback, it->first.get());
            }
        }
    }
    else
    {
#line 175
        XCORE_SPAM("WARNING: TransactionManager::StartTransaction, transaction mgr is disconnecting.\n");
    }
}

/**
  \brief Fesl disconnected: drops every transaction (no completion events).
*/
// 0x82CE1CB0
void TransactionManager::OnDisconnect()
#line 182
{
    mTransactions.clear();
}

} // namespace Net
} // namespace Sk8
