// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ContentServiceImpl: the Fesl downloadable content service ("fcms": content definitions, available
/// content, download tokens and decryption keys for a list of content ids), the readers of its replies and
/// ContentIdImpl, the content id ("domain/subdomain/content/version").

#include "fesl/contentservice.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/contentserviceimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Fesl {

// Names of the attributes a content definition can carry (as GetNextValue returns them).
const char *CONTENT_ATTR_DISPLAYABLE = "DISPLAYABLE";
const char *CONTENT_ATTR_REQUIRED_FOR = "REQUIRED_FOR";
const char *CONTENT_ATTR_DOWNLOAD_SIZE = "DOWNLOAD_SIZE";
const char *CONTENT_ATTR_INSTALL_SIZE = "INSTALL_SIZE";
const char *CONTENT_ATTR_DOWNLOAD_URL = "DOWNLOAD_URL";
const char *CONTENT_ATTR_DETAIL_XREF = "DETAIL_XREF";
const char *CONTENT_ATTR_DOWNLOAD_ERROR_XREF = "DOWNLOAD_ERROR_XREF";
const char *CONTENT_ATTR_INSTALL_ERROR_XREF = "INSTALL_ERROR_XREF";
const char *CONTENT_ATTR_DISPLAY_NAME = "DISPLAY_NAME";
const char *CONTENT_ATTR_FILE_NAME = "FILE_NAME";
const char *CONTENT_ATTR_SHORT_DESCRIPTION = "SHORT_DESCRIPTION";
const char *CONTENT_ATTR_LONG_DESCRIPTION = "LONG_DESCRIPTION";

// The service's name in its transaction kinds.
const char *CONTENT_SERVICE_NAME = "fcms";

// The partition key of the content this client reads (other partitions' definitions are filtered out).
const char *PK_ONLINE = "online_content";







// The partition keys ContentDefinitionBaseResult::Init accepts.
const char *PARTITION_KEYS[NUM_PARTITION_KEYS] = { PK_ONLINE };

// The service's transactions; ContentServiceImpl::Init names them.
TransactionKind CONTENT_TXN_GET_CONTENT_DEFINITIONS;
TransactionKind CONTENT_TXN_GET_AVAILABLE_CONTENT;
TransactionKind CONTENT_TXN_GET_DOWNLOAD_TOKEN;
TransactionKind CONTENT_TXN_GET_DECRYPT_KEY;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslContentServiceTxnKinds[5] =
{
    &CONTENT_TXN_GET_CONTENT_DEFINITIONS,
    &CONTENT_TXN_GET_AVAILABLE_CONTENT,
    &CONTENT_TXN_GET_DOWNLOAD_TOKEN,
    &CONTENT_TXN_GET_DECRYPT_KEY
};

// Whether the transaction kinds are initialized (Init, once for all instances).
bool ContentServiceImpl::mInitialized;










/// Creates the service and initializes its transaction kinds.
// 0x8325F0B8
ContentServiceImpl::ContentServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
{
    Init();
}
// 0x8325F128
void ContentServiceImpl::Init()
{
    if (!mInitialized)
    {
        CONTENT_TXN_GET_CONTENT_DEFINITIONS.Init(CONTENT_SERVICE_NAME, "GetContentDefinitions");
        CONTENT_TXN_GET_AVAILABLE_CONTENT.Init(CONTENT_SERVICE_NAME, "GetAvailableContent");
        CONTENT_TXN_GET_DOWNLOAD_TOKEN.Init(CONTENT_SERVICE_NAME, "InitiateContentDownload");
        CONTENT_TXN_GET_DECRYPT_KEY.Init(CONTENT_SERVICE_NAME, "RetrieveContentDecryptionKeys");
        mInitialized = true;
    }
}

// 0x8325F4A0
void ContentServiceImpl::InitTxn(Transaction *ft, const char *txnType)
{
    ft->Clear();
    ft->SetKind(CONTENT_KIND);
    ft->AddString("TXN", txnType);
}
/// Adds the content ids of a request (contentIds.N.*: domain, sub domain, partition, content and version).
// 0x8325F1F0
void ContentServiceImpl::EncodeContentDefinitions(Transaction *ft, const ContentId *cids[], int count)
{
    ft->AddInt("contentIds.[]", count);
    for (int i = 0; i < count; i++)
    {
        char name[64] = "";
        sprintf(name, "contentIds.%d.domainId", i);
        ft->AddString(name, cids[i]->GetDomain());

        sprintf(name, "contentIds.%d.subdomainId", i);
        ft->AddString(name, cids[i]->GetSubDomain());

        sprintf(name, "contentIds.%d.partitionKey", i);
        ft->AddString(name, PK_ONLINE);

        sprintf(name, "contentIds.%d.contentId", i);
        ft->AddString(name, cids[i]->GetContentStr());

        sprintf(name, "contentIds.%d.version", i);
        ft->AddInt(name, cids[i]->GetVersion());
    }
}
// 0x8325F430
void ContentServiceImpl::GetContentDefinitions(Transaction *ft, const ContentId *cids[], int count)
{
    InitTxn(ft, CONTENT_TXN_GET_CONTENT_DEFINITIONS.GetTransactionName());

    EncodeContentDefinitions(ft, cids, count);
}
// 0x8325F4F8
void ContentServiceImpl::GetAvailableContent(Transaction *ft, const ContentId *cids[], int count)
{
    InitTxn(ft, CONTENT_TXN_GET_AVAILABLE_CONTENT.GetTransactionName());

    EncodeContentDefinitions(ft, cids, count);
}
// 0x8325F568
void ContentServiceImpl::GetDownloadToken(Transaction *ft, const ContentId *cids[], int count)
{
    InitTxn(ft, CONTENT_TXN_GET_DOWNLOAD_TOKEN.GetTransactionName());

    EncodeContentDefinitions(ft, cids, count);
}
// 0x8325F5D8
void ContentServiceImpl::GetDecryptKey(Transaction *ft, const char *token[], int count)
{
    InitTxn(ft, CONTENT_TXN_GET_DECRYPT_KEY.GetTransactionName());

    ft->AddInt("authTokens.[]", count);
    for (int i = 0; i < count; i++)
    {
        char name[64] = "";
        sprintf(name, "authTokens.%d", i);
        ft->AddString(name, token[i]);
    }
}
// 0x8325F6E8
Transactor *ContentServiceImpl::GetTransactor()
{
    return GetServiceHubImpl()->GetFeslConnTransactor();
}
// 0x8325F730
const TransactionKind *ContentServiceImpl::GetTransactionKind(const Transaction *ft)
{
    char txnName[CONTENT_MAX_TXN_NAME_LEN];

    if (!ft->GetString("TXN", txnName, sizeof(txnName)))
    {
        return NULL;
    }
    for (const TransactionKind *const *ftkpp = gFeslContentServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
    {
        const char *curName = (*ftkpp)->GetTransactionName();
        if (strcmp(curName, txnName) == 0)
        {
            return *ftkpp;
        }
    }
    return NULL;
}









/// Creates the content service of a service hub.
// 0x83226360
Service *CreateContentService(ServiceHubImpl *shi)
{
    return static_cast<ContentService *>(new ContentServiceImpl(shi));
}

// 0x832263D0
ContentService::~ContentService()
{
}







// 0x83226408
ContentDefinitionBaseResult::ContentDefinitionBaseResult() : mTransaction(NULL), mVersion(0), mType(CONTENT_TYPE_UNKNOWN), mPriority(CONTENT_PRIOR_UNKNOWN), mIsEncrypted(false), mIndex(0), mAttribIndex(0)
{
}
// 0x832264C8
ContentDefinitionBaseResult::~ContentDefinitionBaseResult()
{
}
// 0x83226528
InitResultFilter ContentDefinitionBaseResult::Init(Transaction *ft, int index)
{
    Reset();

    mTransaction = ft;
    mIndex = index;

    char name[64];
    sprintf(name, "contentDefinitions.%d.partitionKey", mIndex);
    if (!ft->GetString(name, mPartitionKey, sizeof(mPartitionKey)))
        return INIT_RESULT_DOES_NOT_EXIST;

    bool bFound = false;
    for (int key_idx = 0; key_idx < NUM_PARTITION_KEYS; key_idx++)
    {
        if (strcmp(mPartitionKey, PARTITION_KEYS[key_idx]) == 0)
        {
            bFound = true;
            break;
        }
    }

    if (!bFound)
        return INIT_RESULT_FILTERED;

    sprintf(name, "contentDefinitions.%d.domainId", mIndex);
    ft->GetString(name, mDomain, sizeof(mDomain));

    sprintf(name, "contentDefinitions.%d.subdomainId", mIndex);
    ft->GetString(name, mSubDomain, sizeof(mSubDomain));

    sprintf(name, "contentDefinitions.%d.contentId", mIndex);
    ft->GetString(name, mContentStr, sizeof(mContentStr));

    sprintf(name, "contentDefinitions.%d.version", mIndex);
    mVersion = ft->GetInt(name, 0);

    char tmp[64];
    sprintf(name, "contentDefinitions.%d.type", mIndex);
    ft->GetString(name, tmp, sizeof(tmp));
    if (strcmp(tmp, "PATCH") == 0) mType = CONTENT_TYPE_PATCH;
    else if (strcmp(tmp, "GAME") == 0) mType = CONTENT_TYPE_GAME;
    else if (strcmp(tmp, "TRIAL") == 0) mType = CONTENT_TYPE_TRIAL;
    else if (strcmp(tmp, "DEMO") == 0) mType = CONTENT_TYPE_DEMO;

    int priority;
    sprintf(name, "contentDefinitions.%d.priority", mIndex);
    priority = ft->GetInt(name, CONTENT_PRIOR_UNKNOWN);

    if (priority >= CONTENT_PRIOR_REQUIRED && priority <= CONTENT_PRIOR_FIVE)
    {
        mPriority = (ContentPriorityType)priority;
    }
    else
    {
        mPriority = CONTENT_PRIOR_UNKNOWN;
    }

    sprintf(name, "contentDefinitions.%d.encrypted", mIndex);
    mIsEncrypted = ft->GetBool(name, false);

    sprintf(name, "contentDefinitions.%d.startDownloadDate", mIndex);
    ft->GetString(name, tmp, sizeof(tmp));
    mStartDownloadDate.SetDate(tmp);

    sprintf(name, "contentDefinitions.%d.endDownloadDate", mIndex);
    ft->GetString(name, tmp, sizeof(tmp));
    mEndDownloadDate.SetDate(tmp);

    sprintf(name, "contentDefinitions.%d.startUnlockDate", mIndex);
    ft->GetString(name, tmp, sizeof(tmp));
    mStartUnlockDate.SetDate(tmp);

    sprintf(name, "contentDefinitions.%d.endUnlockDate", mIndex);
    ft->GetString(name, tmp, sizeof(tmp));
    mEndUnlockDate.SetDate(tmp);

    return INIT_RESULT_VALID;
}
// 0x832269B8
bool ContentDefinitionBaseResult::GetNextValue(char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize)
{
    char fname[64];

    sprintf(fname, "contentDefinitions.%d.attributes.%d.name", mIndex, mAttribIndex);
    bool exists = mTransaction->GetString(fname, nameBuffer, nameBufSize);
    if (!exists)
        return false;

    sprintf(fname, "contentDefinitions.%d.attributes.%d.value", mIndex, mAttribIndex);
    mTransaction->GetString(fname, valueBuffer, valueBufSize);

    mAttribIndex++;

    return true;
}


// 0x83226AC8
ContentGetContentDefinitionsResult::ContentGetContentDefinitionsResult(Transaction *ft) : mTransaction(ft), mIndex(0)
{
}
// 0x83226B10
void ContentGetContentDefinitionsResult::GetNext(ContentDefinitionResult *def, InitResultFilter &result)
{
    result = def->Init(mTransaction, mIndex);
    mIndex++;
}
// 0x83226B80
const FeslDateTime *ContentDefinitionBaseResult::GetStartDownloadDate() const
{
    return &mStartDownloadDate;
}
// 0x83226BB0
const FeslDateTime *ContentDefinitionBaseResult::GetEndDownloadDate() const
{
    return &mEndDownloadDate;
}
// 0x83226BE0
const FeslDateTime *ContentDefinitionBaseResult::GetStartUnlockDate() const
{
    return &mStartUnlockDate;
}
// 0x83226C10
const FeslDateTime *ContentDefinitionBaseResult::GetEndUnlockDate() const
{
    return &mEndUnlockDate;
}

// 0x83226C40
ContentAvailableResult::ContentAvailableResult() : mEntitlementState(CONTENT_ENTITLE_UNKNOWN)
{
}
// 0x83226C90
ContentAvailableResult::~ContentAvailableResult()
{
}
// 0x83226CC8
ContentEntitlementState DecodeEntitlementState(int reasonCode)
{
    switch (reasonCode)
    {
        case ERR_OK:                                    return CONTENT_ENTITLE_ENTITLED_FOR_DOWNLOAD;
        case ERR_SYSTEM_ERROR:                          return CONTENT_ENTITLE_SYSTEM_ERROR;
        case CONTENT_ERR_TOO_MANY_KEY_REQUESTS:         return CONTENT_ENTITLE_TOO_MANY_KEY_REQUESTS;
        case CONTENT_ERR_TOO_MANY_AUTHTOKEN_REQUESTS:   return CONTENT_ENTITLE_TOO_MANY_AUTHTOKEN_REQUESTS;
        case CONTENT_ERR_NOT_DOWNLOADABLE_YET:          return CONTENT_ENTITLE_NOT_DOWNLOADABLE_YET;
        case CONTENT_ERR_NOT_UNLOCKABLE_YET:            return CONTENT_ENTITLE_NOT_UNLOCKABLE_YET;
        case CONTENT_ERR_NOT_ENTITLED_FOR_DOWNLOAD:     return CONTENT_ENTITLE_NOT_ENTITLED_FOR_DOWNLOAD;
    }

    return CONTENT_ENTITLE_UNKNOWN;
}
// 0x83226DA8
InitResultFilter ContentAvailableResult::Init(Transaction *ft, int index)
{
    InitResultFilter result = ContentDefinitionBaseResult::Init(ft, index);
    if (result != INIT_RESULT_VALID)
        return result;

    char name[64];
    sprintf(name, "contentDefinitions.%d.reasonCode", index);
    mEntitlementState = DecodeEntitlementState(ft->GetInt(name, ERR_SYSTEM_ERROR));

    return result;
}


// 0x83226E68
ContentGetAvailableContentResult::ContentGetAvailableContentResult(Transaction *ft) : mTransaction(ft), mIndex(0)
{
}
// 0x83226EB0
void ContentGetAvailableContentResult::GetNext(ContentAvailableResult *def, InitResultFilter &result)
{
    result = def->Init(mTransaction, mIndex);
    mIndex++;
}

// 0x83226F20
DownloadTokenResult::DownloadTokenResult() { }
// 0x83226F50
bool DownloadTokenResult::Init(Transaction *ft, int index)
{
    mTransaction = ft;
    mIndex = index;

    char name[64];
    sprintf(name, "contentDownloadResults.%d.domainId", mIndex);
    if (!ft->GetString(name, mDomain, sizeof(mDomain)))
        return false;

    sprintf(name, "contentDownloadResults.%d.subdomainId", mIndex);
    ft->GetString(name, mSubDomain, sizeof(mSubDomain));

    sprintf(name, "contentDownloadResults.%d.contentId", mIndex);
    ft->GetString(name, mContentStr, sizeof(mContentStr));

    sprintf(name, "contentDownloadResults.%d.version", mIndex);
    mVersion = ft->GetInt(name, 0);

    sprintf(name, "contentDownloadResults.%d.reasonCode", mIndex);
    mEntitlementState = DecodeEntitlementState(ft->GetInt(name, ERR_SYSTEM_ERROR));

    sprintf(name, "contentDownloadResults.%d.authToken", mIndex);
    ft->GetString(name, mDownloadToken, sizeof(mDownloadToken));

    sprintf(name, "contentDownloadResults.%d.regKey", mIndex);
    ft->GetString(name, mRegistryKey, sizeof(mRegistryKey));

    return true;
}



// 0x83227138
ContentGetDownloadTokenResult::ContentGetDownloadTokenResult(Transaction *ft) : mTransaction(ft), mIndex(0)
{
}
// 0x83227180
bool ContentGetDownloadTokenResult::GetNext(DownloadTokenResult *token)
{
    bool exists = token->Init(mTransaction, mIndex);
    if (!exists)
        return false;

    mIndex++;

    return true;
}
// 0x83227200
DecryptKeyResult::DecryptKeyResult()
{
}
// 0x83227230
bool DecryptKeyResult::Init(Transaction *ft, int index)
{
    mTransaction = ft;
    mIndex = index;

    char name[64];
    sprintf(name, "decryptionKeyResults.%d.domainId", mIndex);
    if (!ft->GetString(name, mDomain, sizeof(mDomain)))
        return false;

    sprintf(name, "decryptionKeyResults.%d.subdomainId", mIndex);
    ft->GetString(name, mSubDomain, sizeof(mSubDomain));

    sprintf(name, "decryptionKeyResults.%d.contentId", mIndex);
    ft->GetString(name, mContentStr, sizeof(mContentStr));

    sprintf(name, "decryptionKeyResults.%d.version", mIndex);
    mVersion = ft->GetInt(name, 0);

    sprintf(name, "decryptionKeyResults.%d.reasonCode", mIndex);
    mEntitlementState = DecodeEntitlementState(ft->GetInt(name, ERR_SYSTEM_ERROR));

    sprintf(name, "decryptionKeyResults.%d.cipherKey", mIndex);
    ft->GetString(name, mCipherKey, sizeof(mCipherKey));

    sprintf(name, "decryptionKeyResults.%d.cipherType", mIndex);
    ft->GetString(name, mCipherType, sizeof(mCipherType));

    sprintf(name, "decryptionKeyResults.%d.cipherChaining", mIndex);
    ft->GetString(name, mCipherChaining, sizeof(mCipherChaining));

    sprintf(name, "decryptionKeyResults.%d.saltSize", mIndex);
    mSaltSize = ft->GetInt(name, 0);

    sprintf(name, "decryptionKeyResults.%d.decryptChunkSize", mIndex);
    mDecryptChunkSize = ft->GetInt64(name, 0);

    sprintf(name, "decryptionKeyResults.%d.decryptFileSize", mIndex);
    mDecryptFileSize = ft->GetInt64(name, 0);

    sprintf(name, "decryptionKeyResults.%d.reasonCode", mIndex);
    mReasonCode = ft->GetInt(name, 0);

    // The fingerprint (mFingerPrint, mFingerPrintOffset) is not read from the reply.







    return true;
}


// 0x83227508
ContentGetDecryptKeyResult::ContentGetDecryptKeyResult(Transaction *ft) : mTransaction(ft), mIndex(0)
{
}
// 0x83227550
bool ContentGetDecryptKeyResult::GetNext(DecryptKeyResult *key)
{
    bool exists = key->Init(mTransaction, mIndex);
    if (!exists)
        return false;

    mIndex++;

    return true;
}

// 0x832275D0
ContentIdImpl::ContentIdImpl() : mVersion(1)
{

    mDomain.Set("");
    mSubDomain.Set("");
    mContentStr.Set("");
}
// 0x83227690
bool ContentIdImpl::operator==(const ContentId &rhs) const
{
    // Ids are equal when domain, sub domain and content string match (case-insensitively); the version is
    // not compared.
    if (stricmp(GetDomain(), rhs.GetDomain()) == 0 && stricmp(GetSubDomain(), rhs.GetSubDomain()) == 0 && stricmp(GetContentStr(), rhs.GetContentStr()) == 0)
    {
        return true;
    }

    return false;
}
// 0x832277A0
bool ContentIdImpl::operator<(const ContentId &rhs) const
{
    return true;
}
// 0x832277D0
const ContentId &ContentIdImpl::operator=(const ContentId &rhs)
{
    SetDomain(rhs.GetDomain());
    SetSubDomain(rhs.GetSubDomain());
    SetContentStr(rhs.GetContentStr());
    SetVersion(rhs.GetVersion());

    return *this;
}
// 0x832278D0
bool ContentIdImpl::ToString(char *buf, unsigned int &size) const
{
    const char *CID_TOKEN_SEP = "/";


    unsigned int cursor = 0;
    cursor += strlen(GetDomain());
    cursor += strlen(CID_TOKEN_SEP);
    cursor += strlen(GetSubDomain());
    cursor += strlen(CID_TOKEN_SEP);
    cursor += strlen(GetContentStr());
    cursor += strlen(CID_TOKEN_SEP);
    char version_buf[32];
    cursor += sprintf(version_buf, "%d", GetVersion());
    cursor += 1;

    if (buf == NULL)
    {
        size = cursor;
        return true;
    }

    if (cursor < size)  // as the binary: reversed, a buffer the string fits in is refused
    {
        size = cursor;
        return false;
    }

    cursor = 0;
    strcpy(buf + cursor, GetDomain());
    cursor += strlen(GetDomain());

    strcpy(buf + cursor, CID_TOKEN_SEP);
    cursor += strlen(CID_TOKEN_SEP);

    strcpy(buf + cursor, GetSubDomain());
    cursor += strlen(GetSubDomain());

    strcpy(buf + cursor, CID_TOKEN_SEP);
    cursor += strlen(CID_TOKEN_SEP);

    strcpy(buf + cursor, GetContentStr());
    cursor += strlen(GetContentStr());

    strcpy(buf + cursor, CID_TOKEN_SEP);
    cursor += strlen(CID_TOKEN_SEP);

    sprintf(buf + cursor, "%d", GetVersion());

    return true;
}
// 0x83227C40
void ContentIdImpl::FromString(const char *buf)
{
    const char *CID_TOKEN_SEP = "/";
    char local_buf[256];
    char *tok = local_buf;

    strncpy(tok, buf, sizeof(local_buf));

    tok = strtok(tok, CID_TOKEN_SEP);
    if (tok == NULL) return;
    SetDomain(tok);

    tok = strtok(NULL, CID_TOKEN_SEP);
    if (tok == NULL) return;
    SetSubDomain(tok);

    tok = strtok(NULL, CID_TOKEN_SEP);
    if (tok == NULL) return;
    SetContentStr(tok);

    tok = strtok(NULL, CID_TOKEN_SEP);
    if (tok == NULL) return;
    SetVersion(atoi(tok));
}
// 0x83227DB0
ContentId *CreateContentId() { return new ContentIdImpl; }

} // namespace Fesl
