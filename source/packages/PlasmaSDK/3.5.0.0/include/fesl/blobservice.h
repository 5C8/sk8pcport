// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::BlobService, the interface of the Plasma blob service (user content such as images, maps and
/// replays stored on the server with descriptive info, ratings and download counts), and its results.

#ifndef FESL_BLOBSERVICE_H
#define FESL_BLOBSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "date.h"
#include "feslstats.h"
#include "service.h"
#include "transaction.h"

namespace Fesl {

class BlobInfoObject;
class BlobQueryObject;
class Owner;
class QueryElement;
class ServiceHubImpl;

// Blob service limits and defaults (Skate 1 PDB S_CONSTANTs; their header is not known, placed here with the
// service's other public declarations).
const int BLOB_IGNORE_PARAMETER = -1;           // An int or id parameter the request leaves out.
const int BLOB_KEY_MAX = 32;
const int BLOB_VALUE_MAX = 255;
const int BLOB_DATE_MAX = 32;                   // Size of a date string buffer.
const int BLOB_NAME_MAX = 32;
const int BLOB_CREATOR_LEN_MAX = 32;
const int BLOB_VERSION_MAX = 32;
const int BLOB_SHORT_DESC_MAX = 80;
const int BLOB_LONG_DESC_MAX = 255;
const int BLOB_LOCALE_MAX = 32;
const int BLOB_MAX_BLOB_SEARCH_ATTRIBUTES = 20; // Attributes of a blob info and search attributes of a query.
const int BLOB_MAX_BLOB_SIZE = 102400;
const int BLOB_MAX_BLOB_LIST_LEN = 20000;       // maxRecords of a list query that sets no limit.
const int BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN = 50;
const int BLOB_KIND = 'blob';                   // Transaction kind of the blob service.
const unsigned int BLOB_MAX_TXN_NAME_LEN = 32;  // Size of a "TXN" name buffer.

/// Formats of the blobs (images, files) the blob service stores.
enum BlobFormat
{
    BLOB_FORMAT_IGNORE = -1,
    BLOB_FORMAT_UNKNOWN = 0,
    BLOB_FORMAT_GIF = 1,
    BLOB_FORMAT_JPEG = 2,
    BLOB_FORMAT_TEXT = 3,
    BLOB_FORMAT_HTML = 4,
    BLOB_FORMAT_XML = 5,
    BLOB_FORMAT_TSFP_MAP = 6,
    BLOB_FORMAT_TSFP_REPLAY = 7,
    BLOB_FORMAT_PJPEG = 8,
    BLOB_FORMAT_PNG = 9,
    BLOB_FORMAT_TGA = 10,
    BLOB_FORMAT_STUDIO_01 = 11,
    BLOB_FORMAT_STUDIO_02 = 12,
    BLOB_FORMAT_STUDIO_03 = 13,
    BLOB_FORMAT_STUDIO_04 = 14,
    BLOB_FORMAT_STUDIO_05 = 15,
    BLOB_FORMAT_STUDIO_06 = 16,
    BLOB_FORMAT_STUDIO_07 = 17,
    BLOB_FORMAT_STUDIO_08 = 18,
    BLOB_FORMAT_STUDIO_09 = 19,
    BLOB_FORMAT_STUDIO_10 = 20,
};

/// Kinds of blob the blob service stores.
enum BlobType
{
    BLOB_TYPE_IGNORE = -1,
    BLOB_TYPE_MASS_MESSAGE = 1,
    BLOB_TYPE_MAP = 2,
    BLOB_TYPE_ARMBAND_GRAPHIC = 3,
    BLOB_TYPE_STUDIO_01 = 11,
    BLOB_TYPE_STUDIO_02 = 12,
    BLOB_TYPE_STUDIO_03 = 13,
    BLOB_TYPE_STUDIO_04 = 14,
    BLOB_TYPE_STUDIO_05 = 15,
    BLOB_TYPE_STUDIO_06 = 16,
    BLOB_TYPE_STUDIO_07 = 17,
    BLOB_TYPE_STUDIO_08 = 18,
    BLOB_TYPE_STUDIO_09 = 19,
    BLOB_TYPE_STUDIO_10 = 20,
};

/// Description of a blob (648 bytes): format, thumbnail id, creator name, blob name, version, short and long
/// description, locale and up to 20 name/value attributes. Passed to AddBlob and UpdateBlobInfo.
class BlobInfoObject
{
    BlobFormat mFormat;
    __int64 mThumbnail;
    char mCreatorName[32];
    char mBlobName[32];
    char mVersion[32];
    char mShortDescription[80];
    char mLongDescription[255];
    char mLocale[32];
    NameValuePair<char const *> mAttributes[20];
    unsigned int mAttributeCount;

public:
    BlobInfoObject(BlobFormat, __int64, const char *, const char *, const char *, const char *, const char *, const NameValuePair<char const *> [], unsigned int, const char *);

    BlobInfoObject();

    void SetBlobFormat(BlobFormat);

    BlobFormat GetBlobFormat() const;

    void SetBlobThumbnailId(__int64);

    __int64 GetBlobThumbnailId() const;

    void SetCreatorName(const char *creatorName);

    const char *GetCreatorName() const;

    void SetBlobName(const char *blobName);

    const char *GetBlobName() const;

    void SetVersion(const char *version);

    const char *GetVersion() const;

    void SetShortDescription(const char *description);

    const char *GetShortDescription() const;

    void SetLongDescription(const char *description);

    const char *GetLongDescription() const;

    void SetLocale(const char *locale);

    const char *GetLocale() const;

    void SetAttributes(const NameValuePair<char const *> attributes[], unsigned int count);

    const NameValuePair<char const *> *GetAttributes() const;

    unsigned int GetAttributesCount() const;
};

/// Result of an add-blob request: the id of the new blob.
class BlobAddBlobResult
{
    __int64 mBlobId;

public:
    // 0x82CBDA70
    BlobAddBlobResult(Transaction *ft)
    {
        mBlobId = ft->GetInt64("blobId", 0);
    }

    // 0x82CBDAD0
    __int64 GetBlobId() const
    {
        return mBlobId;
    }
};

/// Result of a get-blob-content request: blob id and sizes; the content is copied out of the transaction.
class BlobGetBlobContentResult
{
    Transaction *mTransaction;
    __int64 mBlobId;
    int mBlobSize;
    int mRealSize;

public:
    BlobGetBlobContentResult(Transaction *ft);

    __int64 GetBlobId() const;

    int GetBlobSize() const;

    // 0x82CBDB60
    int GetBlobRealSize() const
    {
        return mRealSize;
    }

    bool GetBlobContent(void *buffer, unsigned int bufSize) const;
};

/// Info of one blob: id, owner, type and format, thumbnail blob, dates, creator and name, download count,
/// rating, version, descriptions and locale; also an element of a blob info list.
class BlobGetBlobInfoResult
{
    Transaction *mTransaction;
    __int64 mBlobId;
    Owner mOwner;
    BlobType mType;
    BlobFormat mFormat;
    __int64 mThumbnail;
    FeslDateTime mCreateDate;
    FeslDateTime mUpdateDate;
    char mCreator[32];
    char mBlobName[32];
    int mDownloadCount;
    float mRating;
    int mReviewCount;
    char mVersion[32];
    char mShortDescription[80];
    char mLongDescription[255];
    char mLocale[32];
    int mListBlobIndex;

    // The list result fills its elements' members directly (GetNextBlobGetBlobInfoResultObject).
    friend class BlobListBlobInfoResult;

public:
    BlobGetBlobInfoResult();

    BlobGetBlobInfoResult(Transaction *ft);

    // 0x82CBDAE0
    __int64 GetBlobId() const
    {
        return mBlobId;
    }

    // 0x82CBDAF0
    const Owner *GetOwner() const
    {
        return &mOwner;
    }

    // 0x82CBDB00
    BlobType GetBlobType() const
    {
        return mType;
    }

    BlobFormat GetBlobFormat() const;

    // 0x82CBDB10
    __int64 GetThumbnailBlobId() const
    {
        return mThumbnail;
    }

    const FeslDateTime *GetCreateDate() const;

    const FeslDateTime *GetUpdateDate() const;

    // 0x82CBDB20
    const char *GetCreator() const
    {
        return mCreator;
    }

    const char *GetBlobName() const;

    // 0x82CBDB30
    int GetDownloadCount() const
    {
        return mDownloadCount;
    }

    // 0x82CBDB40
    float GetRating() const
    {
        return mRating;
    }

    // 0x82CBDB50
    int GetReviewCount() const
    {
        return mReviewCount;
    }

    const char *GetVersion() const;

    const char *GetShortDescription() const;

    const char *GetLongDescription() const;

    const char *GetLocale() const;

    bool GetBlobAttributeByName(const char *nameBuffer, unsigned int nameBufSize, char *valueBuffer, unsigned int valueBufSize);
};

/// Result of a blob listing (list, top downloads/ratings, newest): walks the blob infos of the transaction
/// chunk by chunk.
class BlobListBlobInfoResult
{
protected:
    Transaction *mTransaction;
    int mIndex;
    bool mNextChunk;

public:
    BlobListBlobInfoResult(Transaction *ft);

    // 0x8325BCA8
    void Reset()
    {
        mIndex = 0;
    }

    bool ThereAreMoreBlobChunks();

    bool GetNextBlobGetBlobInfoResultObject(BlobGetBlobInfoResult *result);
};

/// Search criteria for the blob list and top-N queries (48 bytes): owner, blob type, created and updated date
/// ranges, name (case sensitivity, wildcard), size range and custom attribute query elements.
class BlobQueryObject
{
    const Owner *mOwner;
    BlobType mType;
    const FeslDateTime *mCreateStartDate;
    const FeslDateTime *mCreateEndDate;
    const FeslDateTime *mUpdateStartDate;
    const FeslDateTime *mUpdateEndDate;
    const char *mBlobName;
    bool mNameCaseSensitive;
    bool mNameWildCard;
    int mMinSize;
    int mMaxSize;
    const QueryElement *mCustomAttributeQuery;
    unsigned int mCustomAttributeQueryCount;

public:
    BlobQueryObject(const Owner *, BlobType, const FeslDateTime *, const FeslDateTime *, const FeslDateTime *, const FeslDateTime *, const char *, bool, bool, int, int, const QueryElement [], unsigned int);

    BlobQueryObject();

    void SetOwner(const Owner *owner);

    const Owner *GetOwner() const;

    void SetBlobType(BlobType);

    BlobType GetBlobType() const;

    void SetCreateStartDate(const FeslDateTime *date);

    const FeslDateTime *GetCreateStartDate() const;

    void SetCreateEndDate(const FeslDateTime *date);

    const FeslDateTime *GetCreateEndDate() const;

    void SetUpdateStartDate(const FeslDateTime *date);

    const FeslDateTime *GetUpdateStartDate() const;

    void SetUpdateEndDate(const FeslDateTime *date);

    const FeslDateTime *GetUpdateEndDate() const;

    void SetBlobName(const char *name);

    const char *GetBlobName() const;

    void SetNameCaseSensitiveStatus(bool status);

    bool GetNameCaseSensitiveStatus() const;

    void SetNameWildCardStatus(bool status);

    bool GetNameWildCardStatus() const;

    void SetMinSize(int size);

    int GetMinSize() const;

    void SetMaxSize(int size);

    int GetMaxSize() const;

    void SetCustomAttributeQueryArray(const QueryElement *customAttributeQuery, unsigned int count);

    const QueryElement *GetCustomAttributeQueryArray() const;

    unsigned int GetCustomAttributeQueryCount() const;
};

/// The blob service interface (implemented by BlobServiceImpl): add, remove and update blobs and their
/// info and rating, get info and content, and list blobs (by query, top downloads/ratings, newest).
class BlobService : public Service
{
public:
    virtual ~BlobService();

    virtual void AddBlob(Transaction *, Owner *, BlobType, const void *, unsigned int, const BlobInfoObject *) = 0;

    virtual void RemoveBlob(Transaction *, __int64) = 0;

    virtual void UpdateBlobInfo(Transaction *, __int64, bool, const char **, unsigned int, const BlobInfoObject *) = 0;

    virtual void UpdateBlobContent(Transaction *, __int64, const void *, unsigned int, const char *) = 0;

    virtual void UpdateBlobRating(Transaction *, __int64, int, __int64) = 0;

    virtual void GetBlobInfo(Transaction *, __int64) = 0;

    virtual void GetBlobContent(Transaction *, __int64) = 0;

    virtual void ListBlobInfo(Transaction *, int, int, int, int, int, int, BlobQueryObject *) = 0;

    virtual void TopNBlobDownloads(Transaction *, int, int, int, StatPeriodType, int, int, BlobQueryObject *) = 0;

    virtual void TopNBlobRatings(Transaction *, int, int, int, StatPeriodType, int, int, BlobQueryObject *) = 0;

    virtual void ListNewestBlobInfo(Transaction *, BlobType, int) = 0;
};

Service *CreateBlobService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_BLOBSERVICE_H
