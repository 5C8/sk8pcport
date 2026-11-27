// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ProfanityFilterServiceImpl: the Fesl profanity filter service, which sends strings of a category to the
/// server to be filtered (FilterProfanity) or checked (CheckProfanity), and the readers of its responses.

#include "fesl/profanityfilterservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The kind of the service's transactions.
extern const int PROFANITY_FILTER_KIND = 'fltr';

// The service's name in its transaction kinds.
const char *PROFANITY_FILTER_SERVICE_NAME = "fltr";

// The service's transaction kinds, NULL-terminated (GetTransactionKind).
const TransactionKind *gFeslProfanityFilterServiceTxnKinds[3] = { &PROFANITY_FILTER_TXN_FILTER_PROFANITY, &PROFANITY_FILTER_TXN_CHECK_PROFANITY };









TransactionKind PROFANITY_FILTER_TXN_FILTER_PROFANITY;
TransactionKind PROFANITY_FILTER_TXN_CHECK_PROFANITY;


/// Implementation of ProfanityFilterService (12 bytes; every member is private, it is used through the interface):
/// FilterProfanity and CheckProfanity put the strings of a category into a Transaction.
class ProfanityFilterServiceImpl : private ProfanityFilterService, private ServiceImpl
{
    friend Service *CreateProfanityFilterService(ServiceHubImpl *shi);
    static bool mInitialized;














    /// Creates the service and initializes its transaction kinds.
    // 0x8326B598
    ProfanityFilterServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x8326B608
    void Init()
    {
        if (!mInitialized)
        {
            PROFANITY_FILTER_TXN_FILTER_PROFANITY.Init(PROFANITY_FILTER_SERVICE_NAME, "FilterProfanity");
            PROFANITY_FILTER_TXN_CHECK_PROFANITY.Init(PROFANITY_FILTER_SERVICE_NAME, "CheckProfanity");
            mInitialized = true;
        }
    }
    /// Starts a transaction of this service: cleared, kind 'fltr', its type in the "TXN" field.
    // 0x8326B808
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind(PROFANITY_FILTER_KIND);
        ft->AddString("TXN", txnType);
    }
    // 0x8326B690
    virtual void FilterProfanity(Transaction *ft, const char *category, const char *strings[], unsigned int numStrings, bool realtimeChat, const char *subChar)
    {
        InitTxn(ft, PROFANITY_FILTER_TXN_FILTER_PROFANITY.GetTransactionName());

        if (category != NULL && strlen(category) != 0)
        {
            ft->AddString("category", category);
        }

        for (unsigned int idx = 0; idx < numStrings; ++idx)
        {
            ft->AddInt("strings.[]", numStrings); // the list length, written again for every string

            char name[32] = "";
            sprintf(name, "strings.%d", idx);
            ft->AddString(name, strings[idx]);
        }

        ft->AddBool("realtime", realtimeChat);

        ft->AddString("subChar", subChar);
    }
    // 0x8326B860
    virtual void CheckProfanity(Transaction *ft, const char *category, const char *strings[], unsigned int numStrings, bool realtimeChat)
    {
        InitTxn(ft, PROFANITY_FILTER_TXN_CHECK_PROFANITY.GetTransactionName());

        if (category != NULL && strlen(category) != 0)
        {
            ft->AddString("category", category);
        }

        for (unsigned int idx = 0; idx < numStrings; ++idx)
        {
            ft->AddInt("strings.[]", numStrings); // the list length, written again for every string

            char name[32] = "";
            sprintf(name, "strings.%d", idx);
            ft->AddString(name, strings[idx]);
        }

        ft->AddBool("realtime", realtimeChat);
    }
    /// The service's transactions go over the Fesl connection.
    // 0x8326B9C0
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x8326BA08
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }

        for (const TransactionKind **ftkpp = gFeslProfanityFilterServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool ProfanityFilterServiceImpl::mInitialized;  // Whether the transaction kinds are initialized (Init, once for all instances).




/// Creates the profanity filter service of a service hub.
// 0x83234AF0
Service *CreateProfanityFilterService(ServiceHubImpl *shi)
{
    return static_cast<ProfanityFilterService *>(new ProfanityFilterServiceImpl(shi));
}

// 0x83234B60
ProfanityFilterService::~ProfanityFilterService()
{
}

/// Reads the response of a FilterProfanity transaction.
// 0x83234B98
ProfanityFilterFilterProfanityResult::ProfanityFilterFilterProfanityResult(Transaction *ft) : mTransaction(ft)
{
}
// 0x83234BF0
int ProfanityFilterFilterProfanityResult::GetCount()
{
    const char *name = "strings.[]";
    return mTransaction->GetInt(name, 0);
}
// 0x83234C48
bool ProfanityFilterFilterProfanityResult::IsFiltered(int index)
{
    char name[64];
    sprintf(name, "strings.%d.status", index);
    int status = mTransaction->GetInt(name, 0);
    if (status == 0)
    {
        return false;
    }


    return true;
}
// 0x83234CF0
bool ProfanityFilterFilterProfanityResult::IsRealTimeChat()
{
    const char *name = "realtime";
    return mTransaction->GetBool(name, false);
}
// 0x83234D48
bool ProfanityFilterFilterProfanityResult::GetString(int index, char *buf, unsigned int bufSize) const
{
    char name[64];
    sprintf(name, "strings.%d.filtered", index);
    return mTransaction->GetString(name, buf, bufSize);
}
// 0x83234DE0
int ProfanityFilterFilterProfanityResult::GetStringLength(int index) const
{
    char name[64];
    sprintf(name, "strings.%d.filtered", index);
    return mTransaction->GetStringLength(name);
}
// 0x83234E68
void ProfanityFilterFilterProfanityResult::GetSubChar(char *subChar, unsigned int bufSize) const
{
    if (!mTransaction->GetString("strings.subChar", subChar, bufSize))
    {
        // Default substitution character.
        sprintf(subChar, "*");
    }
}
/// Reads the response of a CheckProfanity transaction.
// 0x83234EC8
ProfanityFilterCheckProfanityResult::ProfanityFilterCheckProfanityResult(Transaction *ft) : mTransaction(ft)
{

}
// 0x83234F08
int ProfanityFilterCheckProfanityResult::GetCount()
{
    return mTransaction->GetInt("strings.[]", 0);
}
// 0x83234F48
bool ProfanityFilterCheckProfanityResult::IsRealTimeChat()
{
    bool realtimeChat = mTransaction->GetBool("strings.realtime", false);
    return realtimeChat;
}
// 0x83234FA0
bool ProfanityFilterCheckProfanityResult::IsFiltered(int index)
{
    char name[64];
    sprintf(name, "strings.%d.status", index);
    int status = mTransaction->GetInt(name, 0);
    if (status == 0)
    {
        return false;
    }


    return true;
}

} // namespace Fesl
