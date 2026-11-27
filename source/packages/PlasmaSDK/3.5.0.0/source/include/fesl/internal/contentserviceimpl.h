// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ContentIdImpl (the content id CreateContentId makes) and Fesl::ContentServiceImpl (the content service).

#ifndef FESL_INTERNAL_CONTENTSERVICEIMPL_H
#define FESL_INTERNAL_CONTENTSERVICEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/contentservice.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"
namespace Fesl {
/// A content id: domain, sub domain, content string (HeapStrings) and version; laid out on the binary's lines.
class ContentIdImpl : public ContentId, public HeapStore
{
public:
    ContentIdImpl();

    // 0x8325FC78
    virtual ~ContentIdImpl() {}

    // 0x8325FDA0
    static void *operator new(unsigned int size) { return HeapStore::newObject(size, "ContentIdImpl"); }
    static void *operator new(unsigned int, void *);
    static void *operator new[](unsigned int);
    virtual const char *GetDomain() const { return mDomain.Get(); }             // 0x8325FA40
    virtual void SetDomain(const char *domain) { mDomain.Set(domain); }         // 0x8325FAA8
    virtual const char *GetSubDomain() const { return mSubDomain.Get(); }       // 0x8325FAE0
    virtual void SetSubDomain(const char *subDomain) { mSubDomain.Set(subDomain); } // 0x8325FB18
    virtual const char *GetContentStr() const { return mContentStr.Get(); }     // 0x8325FB50
    virtual void SetContentStr(const char *str) { mContentStr.Set(str); }       // 0x8325FB88
    virtual int GetVersion() const { return mVersion; }                         // 0x8325FBC0
    virtual void SetVersion(int version) { mVersion = version; }                // 0x8325FBF0

    virtual bool operator==(const ContentId &rhs) const;

    virtual bool operator<(const ContentId &rhs) const;

    virtual const ContentId &operator=(const ContentId &rhs);

    virtual bool ToString(char *buf, unsigned int &size) const;

    virtual void FromString(const char *buf);

private:
    HeapString mDomain;
    HeapString mSubDomain;
    HeapString mPartitionKey;
    HeapString mContentStr;
    int mVersion;
};

/// The content service ("fcms"): builds its requests; CreateContentService makes it.
class ContentServiceImpl : private ContentService, private ServiceImpl
{
    friend Service *CreateContentService(ServiceHubImpl *shi);

    static bool mInitialized;

    ContentServiceImpl(ServiceHubImpl *shi);

    void Init();

    void InitTxn(Transaction *ft, const char *txnType);

    virtual void EncodeContentDefinitions(Transaction *ft, const ContentId *cids[], int count);

    virtual void GetContentDefinitions(Transaction *ft, const ContentId *cids[], int count);

    virtual void GetAvailableContent(Transaction *ft, const ContentId *cids[], int count);

    virtual void GetDownloadToken(Transaction *ft, const ContentId *cids[], int count);

    virtual void GetDecryptKey(Transaction *ft, const char *token[], int count);

    virtual Transactor *GetTransactor();

    virtual const TransactionKind *GetTransactionKind(const Transaction *ft);
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONTENTSERVICEIMPL_H
