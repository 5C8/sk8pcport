// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::RecordService, the interface of the Plasma record service (named key/value records stored on
/// the server for an owner), and the result of a record lookup.

#ifndef FESL_RECORDSERVICE_H
#define FESL_RECORDSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "namevaluepair.h"
#include "service.h"
#include "transaction.h"

namespace Fesl {

class AttributeMap;
class Owner;
class ServiceHubImpl;

/// State of a stored record.
enum RecordState
{
    RECORD_UNKNOWN = -1,
    RECORD_ACTIVE = 0,
    RECORD_INACTIVE = 1,
};

/// Result of a record lookup: last modification date, state and time to live of the record, and access
/// to its values through the transaction.
class RecordGetRecordResult
{
    Transaction *mTransaction;
    char mLastModified[32];
    int mState;
    unsigned long mTTL;

















































































































































































































public:
    // 0x82CBDBA0
    RecordGetRecordResult(Transaction *ft)
    : mTransaction(ft)
    {
        mTransaction->GetString("LastModified", mLastModified, sizeof(mLastModified));
        mState = mTransaction->GetInt("State", 0);
        mTTL = mTransaction->GetInt("TTL", 0);
    }

    const char *GetLastModified();

    RecordState GetState();

    unsigned long GetTTL();

    bool GetValueByKeyName(const char *name, char *valueBuffer, unsigned int bufSize);
};

/// Reader of the GetRecordAsMap response (48 bytes): the record attributes (the destructor deletes the AttributeMap),
/// the last modified time, the TTL and the record state.
class RecordGetRecordAsMapResult
{
    Transaction *mTransaction;
    AttributeMap *mRecordAttributes;
    char mLastModified[32];
    int mState;
    unsigned long mTTL;

public:
    RecordGetRecordAsMapResult(Transaction *ft);

    ~RecordGetRecordAsMapResult();

    const AttributeMap *GetAttributes() const;

    const char *GetLastModified() const;

    unsigned long GetTTL() const;

    RecordState GetState() const;
};

/// The record service interface (implemented by RecordServiceImpl): add, get and update an owner's
/// records, from name/value pairs or attribute maps.
class RecordService : public Service
{
public:
    virtual ~RecordService();

    virtual void AddRecord(Transaction *, Owner *, const char *, NameValuePair<char const *> *, unsigned int, unsigned long) = 0;

    virtual void GetRecord(Transaction *, Owner *, const char *) = 0;

    virtual void UpdateRecord(Transaction *, Owner *, const char *, NameValuePair<char const *> *, unsigned int, unsigned long, const char **, unsigned int) = 0;

    virtual void AddRecordAsMap(Transaction *, Owner *, const char *, const AttributeMap *, unsigned long) = 0;

    virtual void GetRecordAsMap(Transaction *, Owner *, const char *) = 0;

    virtual void UpdateRecordAsMap(Transaction *, Owner *, const char *, const AttributeMap *, unsigned long, const char **, unsigned int) = 0;
};

Service *CreateRecordService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_RECORDSERVICE_H
