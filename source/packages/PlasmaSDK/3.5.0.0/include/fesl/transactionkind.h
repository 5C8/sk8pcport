// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactionKind: the identity of a FESL transaction type (service name plus transaction
/// name or number).

#ifndef FESL_TRANSACTIONKIND_H
#define FESL_TRANSACTIONKIND_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Identifies a kind of FESL transaction: the service it belongs to ("acct", ...) and either its
/// name ("Login", ...) or, when mTransactionKind is not 0, its number. The services keep one
/// global instance per transaction (ACCOUNT_TXN_LOGIN, ...); equals() compares the service names
/// and then the numbers or the names.
class TransactionKind
{
    const char *mServiceName;
    const char *mTransactionName;
    int mTransactionKind;

public:
    /**
      \brief Constructs a numbered transaction kind.
      \param serviceName      The service ("acct", ...).
      \param transactionKind  The transaction's number.
    */
    TransactionKind(const char *serviceName, const int transactionKind);




    /**
      \brief Constructs a named transaction kind.
      \param serviceName      The service ("acct", ...).
      \param transactionName  The transaction's name ("Login", ...).
    */
    TransactionKind(const char *serviceName, const char *transactionName);




    /**
      \brief Copies a transaction kind.
    */
    TransactionKind(const TransactionKind &ftk);




    /**
      \brief Constructs an empty transaction kind (Init names it later).
    */
    TransactionKind();




    /**
      \brief Makes this a numbered transaction kind.
      \param serviceName      The service ("acct", ...).
      \param transactionKind  The transaction's number.
    */
    void Init(const char *serviceName, const int transactionKind);



    /**
      \brief Makes this a named transaction kind.
      \param serviceName      The service ("acct", ...).
      \param transactionName  The transaction's name ("Login", ...).
    */
    void Init(const char *serviceName, const char *transactionName);




    /**
      \brief Makes this a copy of another transaction kind.
    */
    void Init(const TransactionKind &ftk);




    /**
      \brief Clears the transaction kind.
    */
    void Init();




    /**
      \brief Compares the service names, then the numbers (when set) or the names.
      \param ftk  The transaction kind to compare with.
      \return     True when both identify the same transaction.
    */
    bool equals(const TransactionKind &ftk) const;



    /**
      \brief Same as equals().
    */
    // 0x83254EF0
    bool operator==(const TransactionKind &rhs) const
    {
        return equals(rhs);
    }







    /**
      \brief Returns the service name ("acct", ...).
    */
    const char *GetServiceName() const;







    /**
      \brief Returns the transaction's name ("Login", ...), or NULL for a numbered kind.
    */
    // 0x83253F50
    const char *GetTransactionName() const
    {
        return mTransactionName;
    }





    /**
      \brief Returns the transaction's number (0 for a named kind).
    */
    // 0x83269280
    int GetTransactionKind() const
    {
        return mTransactionKind;
    }
};

} // namespace Fesl

#endif // FESL_TRANSACTIONKIND_H
