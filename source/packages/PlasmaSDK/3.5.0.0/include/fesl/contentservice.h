// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ContentService: interface of the FESL downloadable content service (content definitions,
/// available content, download tokens, decrypt keys), with its content id and result types.

#ifndef FESL_CONTENTSERVICE_H
#define FESL_CONTENTSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "date.h"
#include "service.h"

namespace Fesl {

class DecryptKeyResult;
class DownloadTokenResult;
class ServiceHubImpl;
class Transaction;

// Content service limits (Skate 1 PDB S_CONSTANTs; their header is not known, placed with the content types).
const int CONTENT_DOMAIN_MAX = 64;
const int CONTENT_SUBDOMAIN_MAX = 64;
const int CONTENT_PARTITIONKEY_MAX = 64;
const int CONTENT_STR_MAX = 64;
const int CONTENT_ATTRIBUTE_MAX = 256;
const int CONTENT_AUTHTOKEN_MAX = 1024;
const int CONTENT_CIPHERKEY_MAX = 1024;
const int CONTENT_CIPHERCHAINING_MAX = 64;
const int CONTENT_FINGERPRINT_MAX = 256;
const int CONTENT_ATTRIB_NAME_MAX = 64;
const int CONTENT_ATTRIB_VALUE_MAX = 1024;
const int CONTENT_REGKEY_MAX = 32;
const int CONTENT_KIND = 'fcms';                    // Transaction kind of the content service.
const unsigned int CONTENT_MAX_TXN_NAME_LEN = 32;   // Size of a "TXN" name buffer.
const int NUM_PARTITION_KEYS = 1;                   // Number of partition keys the client accepts (PARTITION_KEYS).

/// Content service: entitlement state, priority and type of downloadable content.
enum ContentEntitlementState
{
    CONTENT_ENTITLE_UNKNOWN = 0,
    CONTENT_ENTITLE_ENTITLED_FOR_DOWNLOAD = 1,
    CONTENT_ENTITLE_SYSTEM_ERROR = 2,
    CONTENT_ENTITLE_TOO_MANY_KEY_REQUESTS = 3,
    CONTENT_ENTITLE_TOO_MANY_AUTHTOKEN_REQUESTS = 4,
    CONTENT_ENTITLE_NOT_DOWNLOADABLE_YET = 5,
    CONTENT_ENTITLE_NOT_UNLOCKABLE_YET = 6,
    CONTENT_ENTITLE_NOT_ENTITLED_FOR_DOWNLOAD = 7,
    CONTENT_ENTITLE_ENUM_MAX = 8,
};

enum ContentPriorityType
{
    CONTENT_PRIOR_UNKNOWN = -1,
    CONTENT_PRIOR_REQUIRED = 0,
    CONTENT_PRIOR_ONE = 1,
    CONTENT_PRIOR_TWO = 2,
    CONTENT_PRIOR_THREE = 3,
    CONTENT_PRIOR_FOUR = 4,
    CONTENT_PRIOR_FIVE = 5,
    CONTENT_PRIOR_ENUM_MAX = 6,
};

enum ContentType
{
    CONTENT_TYPE_UNKNOWN = 0,
    CONTENT_TYPE_PATCH = 1,
    CONTENT_TYPE_GAME = 2,
    CONTENT_TYPE_TRIAL = 3,
    CONTENT_TYPE_DEMO = 4,
    CONTENT_TYPE_ENUM_MAX = 5,
};

/// Result of initializing an item from a server response (valid, filtered out, missing).
enum InitResultFilter
{
    INIT_RESULT_VALID = 0,
    INIT_RESULT_FILTERED = 1,
    INIT_RESULT_DOES_NOT_EXIST = 2,
};

/// The definition of one piece of downloadable content in a content service result: its domain, sub
/// domain, content string and version, type, priority, encryption and download/unlock windows; also
/// iterates the definition's extra attributes (GetNextValue).
class ContentDefinitionBaseResult
{
    Transaction *mTransaction;
    char mPartitionKey[64];
    char mDomain[64];
    char mSubDomain[64];
    char mContentStr[64];
    int mVersion;
    ContentType mType;
    ContentPriorityType mPriority;
    bool mIsEncrypted;
    FeslDateTime mStartDownloadDate;
    FeslDateTime mEndDownloadDate;
    FeslDateTime mStartUnlockDate;
    FeslDateTime mEndUnlockDate;
    int mIndex;
    int mAttribIndex;

public:
    ContentDefinitionBaseResult();

    virtual ~ContentDefinitionBaseResult();

    virtual InitResultFilter Init(Transaction *, int);

    // 0x8325F9C0
    void Reset()
    {
        mAttribIndex = 0;
    }

    bool GetNextValue(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize);

    const char *GetDomain() const;

    const char *GetSubDomain() const;

    const char *GetContentStr() const;

    int GetVersion() const;

    ContentType GetType() const;

    ContentPriorityType GetPriority() const;

    bool IsEncrypted() const;

    const FeslDateTime *GetStartDownloadDate() const;

    const FeslDateTime *GetEndDownloadDate() const;

    const FeslDateTime *GetStartUnlockDate() const;

    const FeslDateTime *GetEndUnlockDate() const;
};

/// Result of a content definition lookup (the content service's base result).
class ContentDefinitionResult : public ContentDefinitionBaseResult
{
};

/// Interface of a content id (domain, sub domain, content string, version), convertible to and from a
/// string; CreateContentId makes the implementation.
class ContentId
{
public:
    // 0x8325FCE0
    virtual ~ContentId()
    {
    }

    virtual const char *GetDomain() const = 0;

    virtual void SetDomain(const char *) = 0;

    virtual const char *GetSubDomain() const = 0;

    virtual void SetSubDomain(const char *) = 0;

    virtual const char *GetContentStr() const = 0;

    virtual void SetContentStr(const char *) = 0;

    virtual int GetVersion() const = 0;

    virtual void SetVersion(int) = 0;

    virtual bool operator==(const ContentId &) const = 0;

    virtual const ContentId &operator=(const ContentId &) = 0;

    virtual bool ToString(char *, unsigned int &) const = 0;

    virtual void FromString(const char *) = 0;
};

/// One entry of an available-content response: the content definition plus the entitlement state decoded
/// from contentDefinitions.N.reasonCode.
class ContentAvailableResult : public ContentDefinitionBaseResult
{
    ContentEntitlementState mEntitlementState;

public:
    ContentAvailableResult();

    virtual ~ContentAvailableResult();

    virtual InitResultFilter Init(Transaction *ft, int index);

    ContentEntitlementState GetEntitlementState() const;
};

/// Cursor over the entries of a GetAvailableContent response: GetNext fills the next ContentAvailableResult
/// from the transaction and reports its InitResultFilter.
class ContentGetAvailableContentResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    ContentGetAvailableContentResult(Transaction *ft);

    void GetNext(ContentAvailableResult *def, InitResultFilter &result);
};

/// Cursor over the entries of a GetContentDefinitions response: GetNext fills the next
/// ContentDefinitionResult and reports its InitResultFilter.
class ContentGetContentDefinitionsResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    ContentGetContentDefinitionsResult(Transaction *ft);

    void GetNext(ContentDefinitionResult *def, InitResultFilter &result);
};

/// Cursor over the entries of a GetDecryptKey response: GetNext fills the next DecryptKeyResult, false when
/// the entry is missing.
class ContentGetDecryptKeyResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    ContentGetDecryptKeyResult(Transaction *ft);

    bool GetNext(DecryptKeyResult *key);
};

/// Cursor over the entries of a GetDownloadToken response: GetNext fills the next DownloadTokenResult, false
/// when the entry is missing.
class ContentGetDownloadTokenResult
{
    Transaction *mTransaction;
    int mIndex;

public:
    ContentGetDownloadTokenResult(Transaction *ft);

    bool GetNext(DownloadTokenResult *token);
};

/// One decryption key of a GetDecryptKey response (decryptionKeyResults.N.*): content id and version, reason
/// code, cipher key, type and chaining, salt and chunk sizes, fingerprint.
class DecryptKeyResult
{
    Transaction *mTransaction;
    char mDomain[64];
    char mSubDomain[64];
    char mContentStr[64];
    int mVersion;
    ContentEntitlementState mEntitlementState;
    char mCipherKey[1024];
    char mCipherType[64];
    char mCipherChaining[64];
    int mSaltSize;
    __int64 mDecryptChunkSize;
    __int64 mDecryptFileSize;
    int mReasonCode;
    char mFingerPrint[256];
    __int64 mFingerPrintOffset;
    int mIndex;

public:
    DecryptKeyResult();

    bool Init(Transaction *ft, int index);

    const char *GetDomain() const;

    const char *GetSubDomain() const;

    const char *GetContentStr() const;

    int GetVersion() const;

    ContentEntitlementState GetEntitlementState() const;

    const char *GetCipherKey() const;

    const char *GetCipherType() const;

    const char *GetCipherChaining() const;

    int GetSaltSize() const;

    __int64 GetDecryptChunkSize() const;

    __int64 GetDecryptFileSize() const;

    int GetReasonCode() const;

    bool IsInError() const;

    const char *GetFingerPrint() const;

    __int64 GetFingerPrintOffset() const;
};

/// One download token of a GetDownloadToken response (contentDownloadResults.N.*): content id and version,
/// entitlement state, authorization token and registry key.
class DownloadTokenResult
{
    Transaction *mTransaction;
    ContentEntitlementState mEntitlementState;
    char mDomain[64];
    char mSubDomain[64];
    char mContentStr[64];
    int mVersion;
    char mDownloadToken[1024];
    char mRegistryKey[32];
    int mIndex;

public:
    DownloadTokenResult();

    bool Init(Transaction *ft, int index);

    const char *GetDomain() const;

    const char *GetSubDomain() const;

    const char *GetContentStr() const;

    const char *GetRegKey() const;

    int GetVersion() const;

    ContentEntitlementState GetEntitlementState() const;

    const char *GetDownloadToken() const;
};

/// Interface of the FESL content service: gets the definitions and the available content for content ids,
/// download tokens and decrypt keys.
class ContentService : public Service
{
public:
    virtual ~ContentService();

    virtual void GetContentDefinitions(Transaction *, const ContentId **, int) = 0;

    virtual void GetAvailableContent(Transaction *, const ContentId **, int) = 0;

    virtual void GetDownloadToken(Transaction *, const ContentId **, int) = 0;

    virtual void GetDecryptKey(Transaction *, const char **, int) = 0;
};

Service *CreateContentService(ServiceHubImpl *shi);

ContentEntitlementState DecodeEntitlementState(int reasonCode);

ContentId *CreateContentId();

} // namespace Fesl

#endif // FESL_CONTENTSERVICE_H
