// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::BlobServiceImpl: the Fesl blob service ("blob": add, remove and update blobs, get their info and
/// content, list and rank them), the blob info and query objects passed to it and the readers of its responses.

#include "fesl/blobservice.h"
#include "fesl/date.h"
#include "fesl/debug.h"
#include "fesl/feslstats.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *BLOB_SERVICE_NAME = "blob";

// The service's transactions; BlobServiceImpl::Init names them.



TransactionKind BLOB_TXN_ADD_BLOB;
TransactionKind BLOB_TXN_REMOVE_BLOB;
TransactionKind BLOB_TXN_UPDATE_BLOB_INFO;
TransactionKind BLOB_TXN_UPDATE_BLOB_CONTENT;

TransactionKind BLOB_TXN_UPDATE_BLOB_RATING;
TransactionKind BLOB_TXN_GET_BLOB_INFO;
TransactionKind BLOB_TXN_GET_BLOB_CONTENT;
TransactionKind BLOB_TXN_LIST_BLOB_INFO;

TransactionKind BLOB_TXN_GET_TOP_N_DOWNLOADS;
TransactionKind BLOB_TXN_GET_TOP_N_RATINGS;
TransactionKind BLOB_TXN_GET_TOP_N_NEWEST;

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslBlobServiceTxnKinds[12] =
{
    &BLOB_TXN_ADD_BLOB,
    &BLOB_TXN_REMOVE_BLOB,
    &BLOB_TXN_UPDATE_BLOB_INFO,
    &BLOB_TXN_UPDATE_BLOB_CONTENT,
    &BLOB_TXN_UPDATE_BLOB_RATING,
    &BLOB_TXN_GET_BLOB_INFO,
    &BLOB_TXN_GET_BLOB_CONTENT,
    &BLOB_TXN_LIST_BLOB_INFO,
    &BLOB_TXN_GET_TOP_N_DOWNLOADS,
    &BLOB_TXN_GET_TOP_N_RATINGS,
    &BLOB_TXN_GET_TOP_N_NEWEST
};



/// Implementation of the Plasma blob service (12 bytes): starts the blob transactions (add, remove, update info,
/// content and rating, get info and content, list, top downloads, top ratings, newest) on a Transaction;
/// Base64EncodeAndUploadBlob encodes the content for the upload.
class BlobServiceImpl : private BlobService, private ServiceImpl
{
    friend Service *CreateBlobService(ServiceHubImpl *shi);
    static bool mInitialized;





    /// Creates the service and initializes its transaction kinds.
    // 0x8325A568
    BlobServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x8325A5D8
    void Init()
    {
        if (!mInitialized)
        {
            BLOB_TXN_ADD_BLOB.Init(BLOB_SERVICE_NAME, "AddBlob");
            BLOB_TXN_REMOVE_BLOB.Init(BLOB_SERVICE_NAME, "RemoveBlob");
            BLOB_TXN_UPDATE_BLOB_INFO.Init(BLOB_SERVICE_NAME, "UpdateBlobInfo");
            BLOB_TXN_UPDATE_BLOB_CONTENT.Init(BLOB_SERVICE_NAME, "UpdateBlobContent");

            BLOB_TXN_UPDATE_BLOB_RATING.Init(BLOB_SERVICE_NAME, "UpdateBlobRating");
            BLOB_TXN_GET_BLOB_INFO.Init(BLOB_SERVICE_NAME, "GetBlobInfo");
            BLOB_TXN_GET_BLOB_CONTENT.Init(BLOB_SERVICE_NAME, "GetBlobContent");
            BLOB_TXN_LIST_BLOB_INFO.Init(BLOB_SERVICE_NAME, "ListBlobInfo");

            BLOB_TXN_GET_TOP_N_DOWNLOADS.Init(BLOB_SERVICE_NAME, "TopNBlobDownloads");
            BLOB_TXN_GET_TOP_N_RATINGS.Init(BLOB_SERVICE_NAME, "TopNBlobRatings");
            BLOB_TXN_GET_TOP_N_NEWEST.Init(BLOB_SERVICE_NAME, "ListNewestBlobInfo");
            mInitialized = true;
        }
    }
    // 0x8325AB38
    void InitTxn(Transaction *ft, const char *txnType) const
    {
        ft->Clear();
        ft->SetKind(BLOB_KIND);
        ft->AddString("TXN", txnType);
    }
    /// Fills an AddBlob transaction: owner, type, the info's fields, the Base64 content and the attributes.
    // 0x8325A780
    virtual void AddBlob(Transaction *ft, Owner *owner, BlobType type, const void *blobContent, unsigned int contentSize, const BlobInfoObject *blobInfo)
    {
        InitTxn(ft, BLOB_TXN_ADD_BLOB.GetTransactionName());


        FESL_VERIFY(owner != NULL && "owner pointer passed to AddBlob is NULL");
        if (owner != NULL)
        {
            ft->AddInt64("ownerId", owner->GetId());
            ft->AddInt("ownerType", owner->GetType());
        }

        ft->AddInt("type", type);

        FESL_VERIFY(blobInfo != NULL && "blobInfo pointer passed to AddBlob is NULL");
        if (blobInfo != NULL)
        {
            ft->AddInt("formatType", blobInfo->GetBlobFormat());
            ft->AddInt64("iconId", blobInfo->GetBlobThumbnailId());
            ft->AddString("creator", blobInfo->GetCreatorName());
            ft->AddString("name", blobInfo->GetBlobName());
            ft->AddString("version", blobInfo->GetVersion());
            ft->AddString("shortDescription", blobInfo->GetShortDescription());
            ft->AddString("longDescription", blobInfo->GetLongDescription());
            ft->AddString("locale", blobInfo->GetLocale());

            Base64EncodeAndUploadBlob(ft, blobContent, contentSize);

            ft->AddInt("attributes.[]", blobInfo->GetAttributesCount());
            for (unsigned int i = 0; i < blobInfo->GetAttributesCount() && i < BLOB_MAX_BLOB_SEARCH_ATTRIBUTES; ++i)
            {
                char name[64] = "";

                sprintf(name, "attributes.%d.name", i);
                ft->AddString(name, blobInfo->GetAttributes()[i].GetName());
                sprintf(name, "attributes.%d.type", i);
                ft->AddInt(name, 0);
                sprintf(name, "attributes.%d.value", i);
                ft->AddString(name, blobInfo->GetAttributes()[i].GetValue());
            }
        }
    }
    // 0x8325AB90
    virtual void RemoveBlob(Transaction *ft, __int64 blobId)
    {
        InitTxn(ft, BLOB_TXN_REMOVE_BLOB.GetTransactionName());
        ft->AddInt64("blobId", blobId);
    }
    /// Fills an UpdateBlobInfo transaction: the info fields that are set, the attributes and the attribute keys to remove.
    // 0x8325ABE8
    virtual void UpdateBlobInfo(Transaction *ft, __int64 blobId, bool resetDownload, const char *removeAttributeKeys[], unsigned int removeAttributeCount, const BlobInfoObject *blobInfo)
    {
        InitTxn(ft, BLOB_TXN_UPDATE_BLOB_INFO.GetTransactionName());
        unsigned int i;
        ft->AddInt64("blobId", blobId);
        if (blobInfo->GetBlobFormat() > BLOB_FORMAT_IGNORE) ft->AddInt("formatType", blobInfo->GetBlobFormat());
        if (blobInfo->GetBlobThumbnailId() > BLOB_IGNORE_PARAMETER) ft->AddInt64("iconId", blobInfo->GetBlobThumbnailId());
        if (blobInfo->GetCreatorName() != NULL) ft->AddString("creator", blobInfo->GetCreatorName());
        if (blobInfo->GetBlobName() != NULL) ft->AddString("name", blobInfo->GetBlobName());
        if (blobInfo->GetVersion() != NULL) ft->AddString("version", blobInfo->GetVersion());
        if (blobInfo->GetShortDescription() != NULL) ft->AddString("shortDescription", blobInfo->GetShortDescription());
        if (blobInfo->GetLongDescription() != NULL) ft->AddString("longDescription", blobInfo->GetLongDescription());
        if (blobInfo->GetLocale() != NULL) ft->AddString("locale", blobInfo->GetLocale());
        if (resetDownload) ft->AddInt("downloadCount", 0);

        ft->AddInt("attributes.[]", blobInfo->GetAttributesCount());

        for (i = 0; i < blobInfo->GetAttributesCount(); ++i)
        {
            char name[64] = "";

            sprintf(name, "attributes.%d.name", i);
            ft->AddString(name, blobInfo->GetAttributes()[i].GetName());
            sprintf(name, "attributes.%d.type", i);
            ft->AddInt(name, 0);
            sprintf(name, "attributes.%d.value", i);
            ft->AddString(name, blobInfo->GetAttributes()[i].GetValue());
        }

        ft->AddInt("removeAttributes.[]", removeAttributeCount);
        for (i = 0; i < removeAttributeCount; ++i)
        {
            char name[64] = "";

            sprintf(name, "removeAttributes.%d", i);
            ft->AddString(name, removeAttributeKeys[i]);
        }

    }

    // 0x8325AFB0
    virtual void UpdateBlobContent(Transaction *ft, __int64 blobId, const void *blobContent, unsigned int contentSize, const char *version)
    {
        InitTxn(ft, BLOB_TXN_UPDATE_BLOB_CONTENT.GetTransactionName());
        ft->AddInt64("blobId", blobId);
        Base64EncodeAndUploadBlob(ft, blobContent, contentSize);
        ft->AddString("version", version);
    }

    // 0x8325B040
    virtual void UpdateBlobRating(Transaction *ft, __int64 blobId, int rating, __int64 userId)
    {
        InitTxn(ft, BLOB_TXN_UPDATE_BLOB_RATING.GetTransactionName());
        ft->AddInt64("blobId", blobId);
        ft->AddInt("rating", rating);

        if (userId != BLOB_IGNORE_PARAMETER)
            ft->AddInt64("userId", userId);
    }
    // 0x8325B0D8
    virtual void GetBlobInfo(Transaction *ft, __int64 blobId)
    {
        InitTxn(ft, BLOB_TXN_GET_BLOB_INFO.GetTransactionName());
        ft->AddInt64("blobId", blobId);
    }
    // 0x8325B130
    virtual void GetBlobContent(Transaction *ft, __int64 blobId)
    {
        InitTxn(ft, BLOB_TXN_GET_BLOB_CONTENT.GetTransactionName());
        ft->AddInt64("blobId", blobId);
    }

    // 0x8325B188
    virtual void ListBlobInfo(Transaction *ft, int minRating, int maxRating, int minDownload, int maxDownload, int maxRecord, int chunkCount, BlobQueryObject *queryInfo)
    {
        InitTxn(ft, BLOB_TXN_LIST_BLOB_INFO.GetTransactionName());
        SetUpListAndTopNTransactions(ft, maxRecord, chunkCount, queryInfo);


        if (minRating > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("ratingMin", minRating);
        }
        if (maxRating > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("ratingMax", maxRating);
        }

        if (minDownload > BLOB_IGNORE_PARAMETER)
            ft->AddInt("downloadMin", minDownload);
        if (maxDownload > BLOB_IGNORE_PARAMETER)
            ft->AddInt("downloadMax", maxDownload);

    }

    // 0x8325B278
    virtual void TopNBlobDownloads(Transaction *ft, int minRating, int maxRating, int n, StatPeriodType periodType, int periodPast, int chunkCount, BlobQueryObject *queryInfo)
    {
        InitTxn(ft, BLOB_TXN_GET_TOP_N_DOWNLOADS.GetTransactionName());
        SetUpListAndTopNTransactions(ft, n, chunkCount, queryInfo);

        if (minRating > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("ratingMin", minRating);
        }
        if (maxRating > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("ratingMax", maxRating);
        }

        if (n > 0) ft->AddInt("topN", n);
        ft->AddInt("periodType", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
        ft->AddInt("periodsPast", periodPast);
    }

    // 0x8325B378
    virtual void TopNBlobRatings(Transaction *ft, int minDownload, int maxDownload, int n, StatPeriodType periodType, int periodPast, int chunkCount, BlobQueryObject *queryInfo)
    {
        InitTxn(ft, BLOB_TXN_GET_TOP_N_RATINGS.GetTransactionName());

        SetUpListAndTopNTransactions(ft, n, chunkCount, queryInfo);

        if (minDownload > BLOB_IGNORE_PARAMETER) ft->AddInt("downloadMin", minDownload);
        if (maxDownload > BLOB_IGNORE_PARAMETER) ft->AddInt("downloadMax", maxDownload);
        if (n > BLOB_IGNORE_PARAMETER) ft->AddInt("topN", n);
        ft->AddInt("periodType", FeslStatsImpl::GetServerPeriodTypeValue(periodType));
        ft->AddInt("periodsPast", periodPast);
    }
    // 0x8325B478
    virtual void ListNewestBlobInfo(Transaction *ft, BlobType type, int n)
    {
        InitTxn(ft, BLOB_TXN_GET_TOP_N_NEWEST.GetTransactionName());
        ft->AddInt("type", type);
        if (n < BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN) ft->AddInt("maxRecords", n);
    }
    // 0x8325B4F8
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    // 0x8325B540
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[BLOB_MAX_TXN_NAME_LEN];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gFeslBlobServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
    // 0x8325B630
    void SetUpListAndTopNTransactions(Transaction *ft, int numRecords, int chunkCount, const BlobQueryObject *queryInfo) const
    {
        if (queryInfo->GetOwner() != NULL)
        {
            ft->AddInt64("ownerId", queryInfo->GetOwner()->GetId());
            ft->AddInt("ownerType", queryInfo->GetOwner()->GetType());
        }

        ft->AddInt("chunkSize", chunkCount);

        if (queryInfo->GetBlobType() > BLOB_TYPE_IGNORE) ft->AddInt("type", queryInfo->GetBlobType());

        char date[BLOB_DATE_MAX] = { 0 };

        if (queryInfo->GetCreateStartDate() != NULL)
        {
            queryInfo->GetCreateStartDate()->ToString(date, sizeof(date));
            ft->AddString("createDateStart", date);
        }

        if (queryInfo->GetCreateEndDate() != NULL)
        {
            queryInfo->GetCreateEndDate()->ToString(date, sizeof(date));
            ft->AddString("createDateEnd", date);
        }

        if (queryInfo->GetUpdateStartDate() != NULL)
        {
            queryInfo->GetUpdateStartDate()->ToString(date, sizeof(date));
            ft->AddString("updateDateStart", date);
        }

        if (queryInfo->GetUpdateEndDate() != NULL)
        {
            queryInfo->GetUpdateEndDate()->ToString(date, sizeof(date));
            ft->AddString("updateDateEnd", date);
        }

        if (queryInfo->GetBlobName() != NULL) ft->AddString("name", queryInfo->GetBlobName());

        ft->AddBool("nameCaseSensitive", queryInfo->GetNameCaseSensitiveStatus());
        ft->AddBool("nameWildcardMatch", queryInfo->GetNameWildCardStatus());

        if (queryInfo->GetMinSize() > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("sizeMin", queryInfo->GetMinSize());
        }

        if (queryInfo->GetMaxSize() > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("sizeMax", queryInfo->GetMaxSize());
        }

        if (numRecords > BLOB_IGNORE_PARAMETER)
        {
            ft->AddInt("maxRecords", numRecords);
        }
        else
        {
            ft->AddInt("maxRecords", BLOB_MAX_BLOB_LIST_LEN);
        }

        ft->AddInt("searchAttributes.[]", queryInfo->GetCustomAttributeQueryCount());
        unsigned int i;
        for (i = 0; i < queryInfo->GetCustomAttributeQueryCount(); ++i)
        {
            char name[64] = "";

            sprintf(name, "searchAttributes.%d.name", i);
            ft->AddString(name, queryInfo->GetCustomAttributeQueryArray()[i].GetNameValuePair()->GetName());


            sprintf(name, "searchAttributes.%d.value", i);
            ft->AddString(name, queryInfo->GetCustomAttributeQueryArray()[i].GetNameValuePair()->GetValue());

            sprintf(name, "searchAttributes.%d.type", i);
            ft->AddInt(name, queryInfo->GetCustomAttributeQueryArray()[i].GetCompareOperator());
        }

    }
    // 0x8325BB00
    void Base64EncodeAndUploadBlob(Transaction *ft, const void *blobContent, unsigned int contentSize) const
    {
        ft->AddInt("size", contentSize);
        ft->AddBase64Content("content", blobContent, contentSize);
    }
};

bool BlobServiceImpl::mInitialized;  // Whether the transaction kinds are initialized (Init, once for all instances).








/// Creates the blob service of a service hub.

// 0x83223100
Service *CreateBlobService(ServiceHubImpl *shi)
{
    return static_cast<BlobService *>(new BlobServiceImpl(shi));
}

// 0x83223170
BlobService::~BlobService()
{
}
BlobGetBlobInfoResult::BlobGetBlobInfoResult() // 0x832231A8
{
    mTransaction = NULL;
    mBlobId = BLOB_IGNORE_PARAMETER;
    mOwner.SetId(BLOB_IGNORE_PARAMETER);
    mOwner.SetType(kOwnerTypeUser);
    mType = BLOB_TYPE_IGNORE;
    mFormat = BLOB_FORMAT_IGNORE;
    mThumbnail = BLOB_IGNORE_PARAMETER;
    mCreator[0] = 0;
    mBlobName[0] = 0;
    mDownloadCount = 0;
    mRating = -1.0f;
    mReviewCount = BLOB_IGNORE_PARAMETER;
    mVersion[0] = 0;
    mShortDescription[0] = 0;
    mLongDescription[0] = 0;
    mLocale[0] = 0;
    mListBlobIndex = -1;
}
// 0x832232D8
BlobGetBlobInfoResult::BlobGetBlobInfoResult(Transaction *ft)
{
    mTransaction = ft;
    mBlobId = mTransaction->GetInt64("blobId", BLOB_IGNORE_PARAMETER);
    mOwner.SetId(mTransaction->GetInt64("ownerId", BLOB_IGNORE_PARAMETER));
    mOwner.SetType(mTransaction->GetInt("ownerType", BLOB_IGNORE_PARAMETER));
    mType = (BlobType)mTransaction->GetInt("type", BLOB_TYPE_IGNORE);
    mFormat = (BlobFormat)mTransaction->GetInt("formatType", BLOB_FORMAT_IGNORE);
    mThumbnail = mTransaction->GetInt64("iconId", BLOB_IGNORE_PARAMETER);
    char dateBuffer[BLOB_DATE_MAX];
    dateBuffer[0] = 0;

    mTransaction->GetString("createDate", dateBuffer, sizeof(dateBuffer));
    mCreateDate.SetDate(dateBuffer);

    mTransaction->GetString("updateDate", dateBuffer, sizeof(dateBuffer));
    mUpdateDate.SetDate(dateBuffer);

    mTransaction->GetString("creator", mCreator, sizeof(mCreator));
    mTransaction->GetString("name", mBlobName, sizeof(mBlobName));
    mDownloadCount = mTransaction->GetInt("downloadCount", BLOB_IGNORE_PARAMETER);
    char ratingStr[64]; // The rating comes as a decimal string.
    mTransaction->GetString("rating", ratingStr, sizeof(ratingStr));
    sscanf(ratingStr, "%f", &mRating);
    mReviewCount = mTransaction->GetInt("reviewCount", BLOB_IGNORE_PARAMETER);
    mTransaction->GetString("version", mVersion, sizeof(mVersion));
    mTransaction->GetString("shortDescription", mShortDescription, sizeof(mShortDescription));
    mTransaction->GetString("longDescription", mLongDescription, sizeof(mLongDescription));
    mTransaction->GetString("locale", mLocale, sizeof(mLocale));
    mListBlobIndex = -1;
}

/// Copies the value of the attribute named nameBuffer (of this blob, or of this element of a blob list) into
/// valueBuffer; false when the transaction has no such attribute.
// 0x83223600
bool BlobGetBlobInfoResult::GetBlobAttributeByName(const char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize)
{
    AllocNamePusher tempMemPusher("BlobGetBlobInfoResult::GetBlobAttributeByName");

    bool rval = false;

    if (mTransaction != NULL)
    {
        char fname[64];
        char basename[32];
        int loop_index = 0;
        char *found_name = NULL;
        bool exists = false;

        // A list element's attributes are under its "blobs.<index>." prefix.
        if (mListBlobIndex > -1)
        {
            sprintf(basename, "blobs.%d.attributes", mListBlobIndex);
        }
        else
        {
            sprintf(basename, "attributes");
        }

        // Each attribute name is read into a temporary buffer as large as the value buffer.
        found_name = (char *)AllocatorImpl::InternalInstance()->Alloc(valueBufSize, ALLOCATION_TYPE_TEMPORARY_USE);

        do
        {
            sprintf(fname, "%s.%d.name", basename, loop_index);
            exists = mTransaction->GetString(fname, found_name, valueBufSize);
            if (exists == true)
            {
                if (strcmp(found_name, nameBuffer) == 0)
                {

                    sprintf(fname, "%s.%d.value", basename, loop_index);

                    rval = mTransaction->GetString(fname, valueBuffer, valueBufSize);
                    break;
                }
            }
            loop_index++;
        } while (exists);

        AllocatorImpl::InternalInstance()->Free(found_name, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    return rval;
}

// 0x832237F8
BlobGetBlobContentResult::BlobGetBlobContentResult(Transaction *ft)
{
    mTransaction = ft;
    mBlobId = mTransaction->GetInt64("blobId", BLOB_IGNORE_PARAMETER);
    mBlobSize = mTransaction->GetInt("size", BLOB_IGNORE_PARAMETER) / 4 * 3; // Base64: 4 characters per 3 bytes.
    mRealSize = mTransaction->GetInt("unencodedSize", mBlobSize);
}
// 0x832238A8
bool BlobGetBlobContentResult::GetBlobContent(void *buffer, unsigned int bufSize) const
{
    return mTransaction->GetBase64Content("content", buffer, bufSize);
}
// 0x832238F8
BlobListBlobInfoResult::BlobListBlobInfoResult(Transaction *ft)
{
    mTransaction = ft;
    mNextChunk = mTransaction->GetBool("nextChunkFlag", false);
    Reset();
}
// 0x83223960
bool BlobListBlobInfoResult::GetNextBlobGetBlobInfoResultObject(BlobGetBlobInfoResult *result)
{
    char fname[64];

    sprintf(fname, "blobs.%d.blobId", mIndex);
    result->mBlobId = mTransaction->GetInt64(fname, BLOB_IGNORE_PARAMETER);
    if (result->mBlobId == BLOB_IGNORE_PARAMETER)
        return false;

    sprintf(fname, "blobs.%d.ownerId", mIndex);
    result->mOwner.SetId(mTransaction->GetInt64(fname, BLOB_IGNORE_PARAMETER));

    sprintf(fname, "blobs.%d.ownerType", mIndex);
    result->mOwner.SetType(mTransaction->GetInt("ownerType", BLOB_IGNORE_PARAMETER)); // Not fname: the plain key.

    sprintf(fname, "blobs.%d.type", mIndex);
    result->mType = (BlobType)mTransaction->GetInt(fname, BLOB_TYPE_IGNORE);

    sprintf(fname, "blobs.%d.formatType", mIndex);
    result->mFormat = (BlobFormat)mTransaction->GetInt(fname, BLOB_FORMAT_IGNORE);

    sprintf(fname, "blobs.%d.iconId", mIndex);
    result->mThumbnail = mTransaction->GetInt64(fname, BLOB_IGNORE_PARAMETER);

    char dateBuffer[BLOB_DATE_MAX];
    dateBuffer[0] = 0;

    sprintf(fname, "blobs.%d.createDate", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    result->mCreateDate.SetDate(dateBuffer);

    sprintf(fname, "blobs.%d.updateDate", mIndex);
    mTransaction->GetString(fname, dateBuffer, sizeof(dateBuffer));
    result->mUpdateDate.SetDate(dateBuffer);

    sprintf(fname, "blobs.%d.creator", mIndex);
    mTransaction->GetString(fname, result->mCreator, sizeof(result->mCreator));

    sprintf(fname, "blobs.%d.name", mIndex);
    mTransaction->GetString(fname, result->mBlobName, sizeof(result->mBlobName));

    sprintf(fname, "blobs.%d.downloadCount", mIndex);
    result->mDownloadCount = mTransaction->GetInt(fname, BLOB_IGNORE_PARAMETER);

    sprintf(fname, "blobs.%d.rating", mIndex);
    char floatStr[64];
    float f;
    mTransaction->GetString(fname, floatStr, sizeof(floatStr));
    sscanf(floatStr, "%f", &f);
    result->mRating = f;

    sprintf(fname, "blobs.%d.reviewCount", mIndex);
    result->mReviewCount = mTransaction->GetInt(fname, BLOB_IGNORE_PARAMETER);

    sprintf(fname, "blobs.%d.version", mIndex);
    mTransaction->GetString(fname, result->mVersion, sizeof(result->mVersion));

    sprintf(fname, "blobs.%d.shortDescription", mIndex);
    mTransaction->GetString(fname, result->mShortDescription, sizeof(result->mShortDescription));

    sprintf(fname, "blobs.%d.longDescription", mIndex);
    mTransaction->GetString(fname, result->mLongDescription, sizeof(result->mLongDescription));

    sprintf(fname, "blobs.%d.locale", mIndex);
    mTransaction->GetString(fname, result->mLocale, sizeof(result->mLocale));

    result->mTransaction = mTransaction;
    result->mListBlobIndex = mIndex;

    mIndex++;

    return true;

}
// 0x83223DF8
BlobInfoObject::BlobInfoObject()
{
    mFormat = BLOB_FORMAT_UNKNOWN;
    mThumbnail = BLOB_IGNORE_PARAMETER;
    mCreatorName[0] = 0;
    mBlobName[0] = 0;
    mVersion[0] = 0;
    mShortDescription[0] = 0;
    mLongDescription[0] = 0;
    mLocale[0] = 0;
    mAttributeCount = 0;
}

/// Creates a blob info from all its fields.
// 0x83223E90
BlobInfoObject::BlobInfoObject(BlobFormat format, __int64 thumbnail, const char *creatorName, const char *blobName, const char *shortDescription, const char *longDescription, const char *locale, const NameValuePair<char const *> attributes[], unsigned int attributeCount, const char *version)
{
    SetBlobFormat(format);
    SetBlobThumbnailId(thumbnail);
    SetCreatorName(creatorName);
    SetBlobName(blobName);
    SetVersion(version);
    SetShortDescription(shortDescription);
    SetLongDescription(longDescription);
    SetLocale(locale);
    SetAttributes(attributes, attributeCount);
}
// 0x83223F48
void BlobInfoObject::SetBlobFormat(BlobFormat format)
{
    mFormat = format;
}
// 0x83223F78
BlobFormat BlobInfoObject::GetBlobFormat() const
{
    return mFormat;
}
// 0x83223FA8
void BlobInfoObject::SetBlobThumbnailId(__int64 thumbnail)
{
    mThumbnail = thumbnail;
}
// 0x83223FD8
__int64 BlobInfoObject::GetBlobThumbnailId() const
{
    return mThumbnail;
}
// 0x83224008
void BlobInfoObject::SetCreatorName(const char *creatorName)
{
    Utilities::StringCopy(mCreatorName, sizeof(mCreatorName), creatorName);
}
// 0x83224040
const char *BlobInfoObject::GetCreatorName() const
{
    return mCreatorName;
}
// 0x83224070
void BlobInfoObject::SetBlobName(const char *blobName)
{
    Utilities::StringCopy(mBlobName, sizeof(mBlobName), blobName);
}
// 0x832240A8
const char *BlobInfoObject::GetBlobName() const
{
    return mBlobName;
}
// 0x832240D8
void BlobInfoObject::SetVersion(const char *version)
{
    Utilities::StringCopy(mVersion, sizeof(mVersion), version);
}
// 0x83224110
const char *BlobInfoObject::GetVersion() const
{
    return mVersion;
}
// 0x83224140
void BlobInfoObject::SetShortDescription(const char *description)
{
    Utilities::StringCopy(mShortDescription, sizeof(mShortDescription), description);
}
// 0x83224178
const char *BlobInfoObject::GetShortDescription() const
{
    return mShortDescription;
}
// 0x832241A8
void BlobInfoObject::SetLongDescription(const char *description)
{
    Utilities::StringCopy(mLongDescription, sizeof(mLongDescription), description);
}
// 0x832241E0
const char *BlobInfoObject::GetLongDescription() const
{
    return mLongDescription;
}
// 0x83224210
void BlobInfoObject::SetLocale(const char *locale)
{
    Utilities::StringCopy(mLocale, sizeof(mLocale), locale);
}
// 0x83224248
const char *BlobInfoObject::GetLocale() const
{
    return mLocale;
}
// 0x83224278
void BlobInfoObject::SetAttributes(const NameValuePair<char const *> attributes[], unsigned int count)
{
    FESL_VERIFY(count <= (size_t) BLOB_MAX_BLOB_SEARCH_ATTRIBUTES && "Setting too many blob attributes");

    if (count > (size_t) BLOB_MAX_BLOB_SEARCH_ATTRIBUTES)
    {
        count = BLOB_MAX_BLOB_SEARCH_ATTRIBUTES;
    }
    memcpy(mAttributes, attributes, count * sizeof(NameValuePair<char const *>));
    mAttributeCount = count;
}
// 0x83224348
const NameValuePair<char const *> *BlobInfoObject::GetAttributes() const
{
    return mAttributes;
}
// 0x83224378
unsigned int BlobInfoObject::GetAttributesCount() const
{
    return mAttributeCount;
}
// 0x832243A8
BlobQueryObject::BlobQueryObject()
{
    mOwner = NULL;
    mType = BLOB_TYPE_IGNORE;
    mCreateStartDate = NULL;
    mCreateEndDate = NULL;
    mUpdateStartDate = NULL;
    mUpdateEndDate = NULL;
    mBlobName = NULL;
    mNameCaseSensitive = true;
    mNameWildCard = false;
    mMinSize = BLOB_IGNORE_PARAMETER;
    mMaxSize = BLOB_IGNORE_PARAMETER;
    mCustomAttributeQuery = NULL;
    mCustomAttributeQueryCount = 0;

}


/// Creates a query from all its criteria.
// 0x83224470
BlobQueryObject::BlobQueryObject(const Owner *owner, BlobType type, const FeslDateTime *createStartDate, const FeslDateTime *createEndDate, const FeslDateTime *updateStartDate, const FeslDateTime *updateEndDate, const char *blobName, bool nameCaseSensitive, bool nameWildcardMatch, int minSize, int maxSize, const QueryElement customAttributeQuery[], unsigned int queryCount)
{
    SetOwner(owner);
    SetBlobType(type);
    SetCreateStartDate(createStartDate);
    SetCreateEndDate(createEndDate);
    SetUpdateStartDate(updateStartDate);
    SetUpdateEndDate(updateEndDate);
    SetBlobName(blobName);
    SetNameCaseSensitiveStatus(nameCaseSensitive);
    SetNameWildCardStatus(nameWildcardMatch);
    SetMinSize(minSize);
    SetMaxSize(maxSize);
    SetCustomAttributeQueryArray(customAttributeQuery, queryCount);
}
// 0x83224550
void BlobQueryObject::SetOwner(const Owner *owner)
{
    mOwner = owner;
}
// 0x83224580
const Owner *BlobQueryObject::GetOwner() const
{
    return mOwner;
}
// 0x832245B0
void BlobQueryObject::SetBlobType(BlobType type)
{
    mType = type;
}
// 0x832245E0
BlobType BlobQueryObject::GetBlobType() const
{
    return mType;
}
// 0x83224610
void BlobQueryObject::SetCreateStartDate(const FeslDateTime *date)
{
    mCreateStartDate = date;
}
// 0x83224640
const FeslDateTime *BlobQueryObject::GetCreateStartDate() const
{
    return mCreateStartDate;
}
// 0x83224670
void BlobQueryObject::SetCreateEndDate(const FeslDateTime *date)
{
    mCreateEndDate = date;
}
// 0x832246A0
const FeslDateTime *BlobQueryObject::GetCreateEndDate() const
{
    return mCreateEndDate;
}
// 0x832246D0
void BlobQueryObject::SetUpdateStartDate(const FeslDateTime *date)
{
    mUpdateStartDate = date;
}
// 0x83224700
const FeslDateTime *BlobQueryObject::GetUpdateStartDate() const
{
    return mUpdateStartDate;
}
// 0x83224730
void BlobQueryObject::SetUpdateEndDate(const FeslDateTime *date)
{
    mUpdateEndDate = date;
}
// 0x83224760
const FeslDateTime *BlobQueryObject::GetUpdateEndDate() const
{
    return mUpdateEndDate;
}
// 0x83224790
void BlobQueryObject::SetBlobName(const char *name)
{
    mBlobName = name;
}
// 0x832247C0
const char *BlobQueryObject::GetBlobName() const
{
    return mBlobName;
}
// 0x832247F0
void BlobQueryObject::SetNameCaseSensitiveStatus(bool status)
{
    mNameCaseSensitive = status;
}
// 0x83224820
bool BlobQueryObject::GetNameCaseSensitiveStatus() const
{
    return mNameCaseSensitive;
}
// 0x83224850
void BlobQueryObject::SetNameWildCardStatus(bool status)
{
    mNameWildCard = status;
}
// 0x83224880
bool BlobQueryObject::GetNameWildCardStatus() const
{
    return mNameWildCard;
}
// 0x832248B0
void BlobQueryObject::SetMinSize(int size)
{
    mMinSize = size;
}
// 0x832248E0
int BlobQueryObject::GetMinSize() const
{
    return mMinSize;
}
// 0x83224910
void BlobQueryObject::SetMaxSize(int size)
{
    mMaxSize = size;
}
// 0x83224940
int BlobQueryObject::GetMaxSize() const
{
    return mMaxSize;
}
// 0x83224970
void BlobQueryObject::SetCustomAttributeQueryArray(const QueryElement *customAttributeQuery, unsigned int count)
{
    mCustomAttributeQuery = customAttributeQuery;
    mCustomAttributeQueryCount = count;

}
// 0x832249B0
const QueryElement *BlobQueryObject::GetCustomAttributeQueryArray() const
{
    return mCustomAttributeQuery;
}
unsigned int BlobQueryObject::GetCustomAttributeQueryCount() const // 0x832249E0
{
    return mCustomAttributeQueryCount;
}

} // namespace Fesl
