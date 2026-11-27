// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Service: base interface of the Plasma services.

#ifndef FESL_SERVICE_H
#define FESL_SERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Transaction;
class TransactionKind;
class Transactor;

/// Base of the Plasma services: each provides its transactor and its transaction kinds, and
/// GetErrorString writes the error text of a transaction.
class Service
{
public:
    virtual ~Service();

    virtual Transactor *GetTransactor() = 0;

    virtual const TransactionKind *GetTransactionKind(const Transaction *) = 0;

    bool GetErrorString(const Transaction *ft, char *buffer, unsigned int size);
};

} // namespace Fesl

#endif // FESL_SERVICE_H
