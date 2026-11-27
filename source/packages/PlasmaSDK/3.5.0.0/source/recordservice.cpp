// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::RecordServiceImpl: the Fesl record service ("recp": an owner's named records of name-value pairs, as pairs or
/// as an AttributeMap) and the readers of its responses (RecordGetRecordResult, RecordGetRecordAsMapResult).

#include "fesl/attributemap.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/namevaluepair.h"
#include "fesl/owner.h"
#include "fesl/recordservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *RECORD_SERVICE_NAME = "recp";

// The service's transactions (RecordServiceImpl::Init names them).

TransactionKind RECORD_TXN_ADD_RECORD;
TransactionKind RECORD_TXN_GET_RECORD;
TransactionKind RECORD_TXN_UPDATE_RECORD;
TransactionKind RECORD_TXN_ADD_RECORD_AS_MAP;
TransactionKind RECORD_TXN_GET_RECORD_AS_MAP;
TransactionKind RECORD_TXN_UPDATE_RECORD_AS_MAP;
TransactionKind RECORD_TXN_EXCEPTION;
const TransactionKind *gFeslRecordServiceTxnKinds[8] = { &RECORD_TXN_ADD_RECORD, &RECORD_TXN_GET_RECORD, &RECORD_TXN_UPDATE_RECORD,
    &RECORD_TXN_ADD_RECORD_AS_MAP, &RECORD_TXN_GET_RECORD_AS_MAP, &RECORD_TXN_UPDATE_RECORD_AS_MAP, &RECORD_TXN_EXCEPTION };  // NULL-terminated

/// The longest record value GetValueByKeyName expects (the name is the binary's, from its warning).
enum { RECORD_VALUE_MAX = 255 };

/// Implementation of RecordService (12 bytes; every member is private, it is used through the interface): records are
/// added, read and updated either as name-value pairs or as an AttributeMap; EncodeOwner writes the owner into the
/// Transaction (only users own records).
class RecordServiceImpl : private RecordService, private ServiceImpl
{
    friend Service *CreateRecordService(ServiceHubImpl *shi);
    static bool mInitialized;














    // 0x8326D268
    RecordServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x8326D2D8
    void Init()
    {
        if (!mInitialized)
        {
            RECORD_TXN_ADD_RECORD.Init(RECORD_SERVICE_NAME, "AddRecord");
            RECORD_TXN_GET_RECORD.Init(RECORD_SERVICE_NAME, "GetRecord");
            RECORD_TXN_UPDATE_RECORD.Init(RECORD_SERVICE_NAME, "UpdateRecord");
            RECORD_TXN_ADD_RECORD_AS_MAP.Init(RECORD_SERVICE_NAME, "AddRecordAsMap");
            RECORD_TXN_GET_RECORD_AS_MAP.Init(RECORD_SERVICE_NAME, "GetRecordAsMap");
            RECORD_TXN_UPDATE_RECORD_AS_MAP.Init(RECORD_SERVICE_NAME, "UpdateRecordAsMap");
            RECORD_TXN_EXCEPTION.Init(RECORD_SERVICE_NAME, "TransactionException");
            mInitialized = true;
        }
    }

    // 0x8326D5A8
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind('recp');
        ft->AddString("TXN", txnType);
    }

    /// Adds record name of owner: valueCount name-value pairs ("values.<i>.key/value") and the time to live.
    // 0x8326D400
    virtual void AddRecord(Transaction *ft, Owner *owner, const char *name, NameValuePair<char const *> *values, unsigned int valueCount, unsigned long ttl)
    {
        InitTxn(ft, RECORD_TXN_ADD_RECORD.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);
        ft->AddInt("values.[]", valueCount);
        for (unsigned int i = 0; i < valueCount; i++)
        {
            char name[64] = "";

            sprintf(name, "values.%d.key", i);
            ft->AddString(name, values[i].GetName());
            sprintf(name, "values.%d.value", i);
            ft->AddString(name, values[i].GetValue());
        }
        ft->AddInt("TTL", ttl);
    }


    // 0x8326D600
    virtual void GetRecord(Transaction *ft, Owner *owner, const char *name)
    {
        InitTxn(ft, RECORD_TXN_GET_RECORD.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);
    }

    // 0x8326D680
    virtual void AddRecordAsMap(Transaction *ft, Owner *owner, const char *name, const AttributeMap *attributes, unsigned long ttl)
    {
        InitTxn(ft, RECORD_TXN_ADD_RECORD_AS_MAP.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);

        attributes->WriteToTxnAsMap(ft, "values.{", "}");
        ft->AddInt("TTL", ttl);

    }


    // 0x8326D748
    virtual void GetRecordAsMap(Transaction *ft, Owner *owner, const char *name)
    {
        InitTxn(ft, RECORD_TXN_GET_RECORD_AS_MAP.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);
    }


    /// Updates record name of owner: sets valueCount name-value pairs and the time to live, and removes removeCount keys
    /// ("remove.<i>").
    // 0x8326D7C8
    virtual void UpdateRecord(Transaction *ft, Owner *owner, const char *name, NameValuePair<char const *> *values, unsigned int valueCount, unsigned long ttl, const char *removeKeys[], unsigned int removeCount)
    {
        InitTxn(ft, RECORD_TXN_UPDATE_RECORD.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);
        ft->AddInt("values.[]", valueCount);
        for (unsigned int i = 0; i < valueCount; i++)
        {
            char name[64] = "";

            sprintf(name, "values.%d.key", i);
            ft->AddString(name, values[i].GetName());
            sprintf(name, "values.%d.value", i);
            ft->AddString(name, values[i].GetValue());
        }
        ft->AddInt("TTL", ttl);
        ft->AddInt("remove.[]", removeCount);
        for (unsigned int i = 0; i < removeCount; i++)
        {
            char name[64] = "";

            sprintf(name, "remove.%d", i);
            ft->AddString(name, removeKeys[i]);
        }
    }


    // 0x8326DA10
    virtual void UpdateRecordAsMap(Transaction *ft, Owner *owner, const char *name, const AttributeMap *attributes, unsigned long ttl, const char *removeKeys[], unsigned int removeCount)
    {
        InitTxn(ft, RECORD_TXN_UPDATE_RECORD_AS_MAP.GetTransactionName());
        if (!EncodeOwner(ft, owner))
        {
            return;
        }
        ft->AddString("recordName", name);
        if (attributes != NULL)
        {
            attributes->WriteToTxnAsMap(ft, "values.{", "}");
        }
        ft->AddInt("TTL", ttl);
        ft->AddInt("remove.[]", removeCount);
        for (unsigned int i = 0; i < removeCount; i++)
        {
            char name[64] = "";
            sprintf(name, "remove.%d", i);
            ft->AddString(name, removeKeys[i]);
        }
    }

    // 0x8326DBB0
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    // 0x8326DBF8
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gFeslRecordServiceTxnKinds; *ftkpp != NULL; ftkpp++)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }


    /// Writes the owner (id and type) into ft; only a user can own records: any other owner type sets
    /// RECORD_ERR_NON_PLAYER_OWNER_TYPE on ft and returns false. A NULL owner writes nothing.
    // 0x8326DCE8
    bool EncodeOwner(Transaction *ft, const Owner *owner)
    {
        if (owner != NULL)
        {
            if (owner->GetType() == kOwnerTypeUser)
            {
                ft->AddInt64("owner", owner->GetId());
                ft->AddInt("ownerType", owner->GetType());
            }
            else
            {
                ft->SetErrorCode(RECORD_ERR_NON_PLAYER_OWNER_TYPE);
                return false;
            }
        }
        return true;
    }
};

bool RecordServiceImpl::mInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)

// RecordService







/// Makes the record service.
// 0x83236918
Service *CreateRecordService(ServiceHubImpl *shi)
{
    return static_cast<RecordService *>(new RecordServiceImpl(shi));
}

// 0x83236988
RecordService::~RecordService()
{
}
// 0x832369C0
bool RecordGetRecordResult::GetValueByKeyName(const char *name, char *valueBuffer, unsigned int bufSize)
{
    AllocNamePusher tempMemPusher("RecordGetRecordResult::GetValueByKeyName");

    FESL_VERIFY((name != NULL) && (name[0] != '\0') && (valueBuffer != NULL));

    // A smaller buffer may cut the value short.






    if (bufSize < RECORD_VALUE_MAX)
        Debug::Instance()->Log("Warning: GetValueByKeyName Returned data may be truncated. bufSize should be at least RECORD_VALUE_MAX");

    bool rval = false;
    char txnKeyName[64];
    int index = 0;
    bool exists = false;
    char foundKeyName[32];

    // The keys are "Values.<index>.Key" (until one is missing), each value "Values.<index>.Value".
    do
    {
        sprintf(txnKeyName, "Values.%d.Key", index);
        exists = mTransaction->GetString(txnKeyName, foundKeyName, sizeof(foundKeyName));

        // (Keys are compared exactly.)
        if (strcmp(foundKeyName, name) == 0)
        {
            // Found: copy the value.
            sprintf(txnKeyName, "Values.%d.Value", index);

            // (bufSize as the caller gives it.)
            exists = mTransaction->GetString(txnKeyName, valueBuffer, bufSize);
            rval = true;

            // Done.
            break;
        }
        index++;
    } while (exists);

    return rval;
}
// 0x83236BA0
RecordGetRecordAsMapResult::RecordGetRecordAsMapResult(Transaction *ft)
{
    mTransaction = ft;
    mTransaction->GetString("LastModified", mLastModified, sizeof(mLastModified));
    mState = mTransaction->GetInt("State", 0);
    mTTL = mTransaction->GetInt("TTL", 0);
    mRecordAttributes = new TransactionAttributeMap(mTransaction, "values.{", "}");
}
// 0x83236CA0
RecordGetRecordAsMapResult::~RecordGetRecordAsMapResult()
{
    delete mRecordAttributes;
}

} // namespace Fesl
