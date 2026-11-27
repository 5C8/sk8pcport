// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Transactor: the interface that sends Plasma transactions to the server (blocking or with a
/// completion callback), answers server-initiated ones and routes unsolicited ones to callbacks.

#ifndef FESL_TRANSACTOR_H
#define FESL_TRANSACTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "callback.h"

namespace Fesl {

class Transaction;
class TransactionKind;

/// Sends and receives Plasma transactions on a connection (implemented by TransactorImpl). The
/// member templates wrap an object and one of its member functions in a Functor2Template and pass
/// it to the protected Functor2 overloads.
class Transactor
{
public:
    virtual ~Transactor();

    virtual void Block(Transaction *req, Transaction *res, unsigned long timeoutMillis) = 0;

    // The overloads of a virtual function stay in this order: the compiler puts them together in
    // the vtable, last-declared first (Nonblock: Functor2, Transaction *, function pointer).
    virtual void Nonblock(Transaction *request, void (*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis) = 0;

    virtual int Nonblock(Transaction *request) = 0;

    template <class T>
    void Nonblock(Transaction *request, T *object, void (T::*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis);

protected:
    virtual void Nonblock(Transaction *req, Functor2<Transaction *,void *> &functor, void *userData, unsigned long timeoutMillis) = 0;

public:
    virtual int Respond(Transaction *req) = 0;

    virtual void SetAsyncCallback(const TransactionKind &ftk, void (*cb)(Transaction *, void *), void *userData) = 0;

    template <class T>
    void SetAsyncCallback(const TransactionKind &ftk, T *object, void (T::*cb)(Transaction *, void *), void *userData);

protected:
    virtual void SetAsyncCallback(const TransactionKind &ftk, Functor2<Transaction *,void *> &functor, void *userData) = 0;

public:
    virtual void Cancel(int tid) = 0;
};

/**
  \brief Sends a transaction without waiting; a member function of an object gets the response.
  \param request        The transaction to send.
  \param object         The object whose member function is called back.
  \param cb             The member function called with the response and userData.
  \param userData       Passed through to cb.
  \param timeoutMillis  How long to wait for the response.
*/
// 0x82CDD528: <Sk8::Net::Config> (39 instantiations in the binary, e.g. 0x8327F7D0 <TelemetryManagerImpl>)
template <class T>
inline void Transactor::Nonblock(Transaction *request, T *object, void (T::*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis)
{
    // The functor copies the member function pointer out of cb.
    Functor2Template<T, Transaction *, void *, void (T::*)(Transaction *, void *)> functor(object, &cb);
    Nonblock(request, functor, userData, timeoutMillis);
}

/**
  \brief Routes the unsolicited transactions of one kind to a member function of an object.
  \param ftk       The kind of transaction.
  \param object    The object whose member function is called.
  \param cb        The member function called with each such transaction and userData.
  \param userData  Passed through to cb.
*/
// 0x832D0A98: <GameBrowserImpl> (3 instantiations in the binary)
template <class T>
inline void Transactor::SetAsyncCallback(const TransactionKind &ftk, T *object, void (T::*cb)(Transaction *, void *), void *userData)
{
    Functor2Template<T, Transaction *, void *, void (T::*)(Transaction *, void *)> functor(object, &cb);
    SetAsyncCallback(ftk, functor, userData);
}

// Response timeout the connection states pass to Nonblock. The PDB has an S_CONSTANT DEFAULT_TIMEOUT (const unsigned
// long, 10000) and no other const unsigned long of that value; that it is this one, its header and its namespace are
// guesses.
const unsigned long DEFAULT_TIMEOUT = 10000;

} // namespace Fesl

#endif // FESL_TRANSACTOR_H
