// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactionKind: the identity of a FESL transaction type (service name plus transaction name or
/// number) and its comparison.

#include "fesl/transactionkind.h"

#include <string.h>

namespace Fesl {







// 0x83247488
TransactionKind::TransactionKind()
{
    Init();
}
// 0x832474C0
TransactionKind::TransactionKind(const TransactionKind &ftk)
{
    Init(ftk);
}

// 0x83247500
TransactionKind::TransactionKind(const char *serviceName, const char *transactionName)
{
    Init(serviceName, transactionName);
}

// 0x83247548
TransactionKind::TransactionKind(const char *serviceName, const int transactionKind)
{
    Init(serviceName, transactionKind);
}
// 0x83247590
void TransactionKind::Init()
{
    mServiceName = "";
    mTransactionName = NULL;
    mTransactionKind = 0;
}
// 0x832475D8
void TransactionKind::Init(const TransactionKind &ftk)
{
    mServiceName = ftk.mServiceName;
    mTransactionName = ftk.mTransactionName;
    mTransactionKind = ftk.mTransactionKind;
}
// 0x83247630
void TransactionKind::Init(const char *serviceName, const char *transactionName)
{
    mServiceName = serviceName;
    mTransactionName = transactionName;
    mTransactionKind = 0;
}
// 0x83247680
void TransactionKind::Init(const char *serviceName, const int transactionKind)
{
    mServiceName = serviceName;
    mTransactionKind = transactionKind;
    mTransactionName = "";
}

// 0x832476D0
bool TransactionKind::equals(const TransactionKind &ftk) const
{
    if (strcmp(mServiceName, ftk.mServiceName) != 0)

        return false;


    if (mTransactionKind != 0)

        return mTransactionKind == ftk.mTransactionKind;

    else

        return strcmp(mTransactionName, ftk.mTransactionName) == 0;

}

} // namespace Fesl
