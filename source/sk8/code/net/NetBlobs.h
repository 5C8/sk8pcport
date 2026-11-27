// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The blob transactions of the online layer: posting, getting, listing, rating and deleting the
/// user content (screenshots, replays, videos, Adidas keys and their thumbnails) kept as Plasma blobs.

#ifndef NET_NETBLOBS_H
#define NET_NETBLOBS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nettransactions.h"
#include "EASTL/fixed_vector.h"
#include "fesl/blobservice.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "net/netachievements.h"
// The asserting members sit on the lines the binary reports (#line).

namespace Sk8 {
namespace Net {

class ITransaction;
const __int64 INVALID_BLOBID = 0;   // blob id of no blob (Skate 1 PDB constant)
/// What the blob server reports about one blob: owner, ids of the blob and its thumbnail, creator,
/// content type, downloads, rating and reviews, the owner's slot and the content size.
struct BlobInfo
{
    __int64 userId;
    __int64 blobId;
    __int64 thumbnailId;
    char creatorName[32];
    ContentType contentType;
    int downloadCount;
    float rating;
    int reviewCount;
    int slot;
    unsigned int contentSize;

    BlobInfo(Fesl::BlobGetBlobInfoResult &info);

    BlobInfo();
};

/// Sort orders of a blob list (each one puts the greatest first).
struct SortBlobInfo
{
    // 0x82C1BE78
    static bool ByBlobId(const BlobInfo &info1, const BlobInfo &info2)
    {
        return info1.blobId > info2.blobId;
    }

    // 0x82C1BEA0
    static bool ByRating(const BlobInfo &info1, const BlobInfo &info2)
    {
        return info2.rating < info1.rating;
    }

    // 0x82C1BEC8
    static bool ByDownloads(const BlobInfo &info1, const BlobInfo &info2)
    {
        return info2.downloadCount < info1.downloadCount;
    }
};

/// Base of the blob transactions: they all run on the blob transactor.
class Transaction_BlobBase : public TransactionBase
{
protected:
    virtual Fesl::Transactor *GetTransactor();
};

/// Deletes one blob by id.
class Transaction_DeleteBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_DeleteBlob> Ptr;
    typedef CastPtr<Transaction_DeleteBlob> CastPtr;
    __int64 mBlobId;

public:
    static Transaction_DeleteBlob *Cast(ITransaction *);

    virtual unsigned int GetType() const;

    Transaction_DeleteBlob(__int64);

private:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *);

public:
    virtual ~Transaction_DeleteBlob();
};

/// Deletes the player's content of a type in a slot: finds its blobs (content and thumbnail), then
/// deletes them one transaction at a time until mBlobIds is empty.
class Transaction_DeleteContentBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_DeleteContentBlob> Ptr;
    typedef CastPtr<Transaction_DeleteContentBlob> CastPtr;
    typedef eastl::fixed_vector<__int64,2,1,eastl::allocator> BlobCont;
    ContentType mType;
    int mSlot;
    eastl::fixed_vector<__int64,2,1,eastl::allocator> mBlobIds;

public:
    // 0x82C1C0D8
    static Transaction_DeleteContentBlob *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 23)
            return NULL;
        return static_cast<Transaction_DeleteContentBlob *>(trans);
    }

    // 0x82C5E908
    virtual unsigned int GetType() const
    {
        return 23;
    }

    // 0x82C5E868
    Transaction_DeleteContentBlob(ContentType type, int slot)
        : mType(type),
          mSlot(slot)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);

    // 0x82C5E938
    virtual bool IsEndOfTransactionChain()
    {
        return mBlobIds.empty();
    }
};

/// Base of the blob queries: collects up to 32 BlobInfo results and sorts them with mSort.
class Transaction_ListBlobBase : public Transaction_BlobBase
{
    typedef bool (*SortBlobFunction)(const BlobInfo &, const BlobInfo &);
    typedef eastl::fixed_vector<BlobInfo,32,1,eastl::allocator> BlobInfoCont;
protected:
    eastl::fixed_vector<BlobInfo,32,1,eastl::allocator> mBlobs;
    bool (*mSort)(const BlobInfo &, const BlobInfo &);

public:
    // 0x82C32ED0
    unsigned int GetBlobInfoCount() const
    {
        return mBlobs.size();
    }

    // 0x82C32F08 (the assert reports line 212 of the original header)
    const BlobInfo &GetBlobInfo(unsigned int i) const
    {
#line 212
        XCORE_ASSERT(i<GetBlobInfoCount());
        return mBlobs[i];
    }

    // 0x82C5EA48
    Transaction_ListBlobBase(bool (*sortFunction)(const BlobInfo &, const BlobInfo &))
        : mSort(sortFunction)
    {
    }

protected:
    virtual void GetResults(Fesl::Transaction *ft);
};

/// Lists the blobs that mark an Adidas key as used (CT_AdidasKeyUsed) for a slot.
class Transaction_FindUsedAdidasKey : public Transaction_ListBlobBase
{
    typedef Ptr<Transaction_FindUsedAdidasKey> Ptr;
    typedef CastPtr<Transaction_FindUsedAdidasKey> CastPtr;
    int mSlot;

public:
    // 0x82C1C2E0
    static Transaction_FindUsedAdidasKey *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 29)
            return NULL;
        return static_cast<Transaction_FindUsedAdidasKey *>(trans);
    }

    // 0x82C5F308
    virtual unsigned int GetType() const
    {
        return 29;
    }

    // 0x82C5F260
    Transaction_FindUsedAdidasKey(int slot)
        : Transaction_ListBlobBase(SortBlobInfo::ByBlobId),
          mSlot(slot)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);
};

/// Downloads one blob's content (mContent, mSize bytes, allocated by the transaction).
class Transaction_GetContentBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_GetContentBlob> Ptr;
    typedef CastPtr<Transaction_GetContentBlob> CastPtr;
    __int64 mBlobId;
    void *mContent;
    unsigned int mSize;

public:
    // 0x82C1C050
    static Transaction_GetContentBlob *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 21)
            return NULL;
        return static_cast<Transaction_GetContentBlob *>(trans);
    }

    // 0x82C4C5D0
    virtual unsigned int GetType() const
    {
        return 21;
    }

    // 0x82C4C560
    Transaction_GetContentBlob(__int64 blobId)
        : mBlobId(blobId),
          mContent(NULL),
          mSize(0)
    {
    }

    virtual ~Transaction_GetContentBlob();

    __int64 GetBlobId() const;

    // 0x82C1C0B8
    const void *GetContent() const
    {
        return mContent;
    }

    // 0x82C1C0C8
    unsigned int GetContentSize() const
    {
        return mSize;
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Lists the mN most downloaded blobs of a content type, most downloaded first.
class Transaction_GetTopNDownloadedBlobs : public Transaction_ListBlobBase
{
    typedef Ptr<Transaction_GetTopNDownloadedBlobs> Ptr;
    typedef CastPtr<Transaction_GetTopNDownloadedBlobs> CastPtr;
    ContentType mType;
    int mN;

public:
    // 0x82C1C278
    static Transaction_GetTopNDownloadedBlobs *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 28)
            return NULL;
        return static_cast<Transaction_GetTopNDownloadedBlobs *>(trans);
    }

    // 0x82C5F160
    virtual unsigned int GetType() const
    {
        return 28;
    }

    // 0x82C5F0A8
    Transaction_GetTopNDownloadedBlobs(ContentType type, int n)
        : Transaction_ListBlobBase(SortBlobInfo::ByDownloads),
          mType(type),
          mN(n)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);
};

/// Lists the mN best rated blobs of a content type, best first.
class Transaction_GetTopNRatedBlobs : public Transaction_ListBlobBase
{
    typedef Ptr<Transaction_GetTopNRatedBlobs> Ptr;
    typedef CastPtr<Transaction_GetTopNRatedBlobs> CastPtr;
    ContentType mType;
    int mN;

public:
    // 0x82C1C210
    static Transaction_GetTopNRatedBlobs *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 27)
            return NULL;
        return static_cast<Transaction_GetTopNRatedBlobs *>(trans);
    }

    // 0x82C5EFA8
    virtual unsigned int GetType() const
    {
        return 27;
    }

    // 0x82C5EEF0
    Transaction_GetTopNRatedBlobs(ContentType type, int n)
        : Transaction_ListBlobBase(SortBlobInfo::ByRating),
          mType(type),
          mN(n)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);
};

/// Lists an owner's blobs of a content type in a slot.
class Transaction_ListContentBlobs : public Transaction_ListBlobBase
{
    typedef Ptr<Transaction_ListContentBlobs> Ptr;
    typedef CastPtr<Transaction_ListContentBlobs> CastPtr;
    ContentType mType;
    int mSlot;
    __int64 mOwner;

public:
    // 0x82C1C140
    static Transaction_ListContentBlobs *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 25)
            return NULL;
        return static_cast<Transaction_ListContentBlobs *>(trans);
    }

    // 0x82C5EC38
    virtual unsigned int GetType() const
    {
        return 25;
    }

    // 0x82C5EB70
    Transaction_ListContentBlobs(ContentType type, int slot, __int64 owner)
        : Transaction_ListBlobBase(SortBlobInfo::ByBlobId),
          mType(type),
          mSlot(slot),
          mOwner(owner)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);
};

/// Lists the mN newest blobs of a content type (greatest blob id first).
class Transaction_ListNewestContentBlobs : public Transaction_ListBlobBase
{
    typedef Ptr<Transaction_ListNewestContentBlobs> Ptr;
    typedef CastPtr<Transaction_ListNewestContentBlobs> CastPtr;
    ContentType mType;
    int mN;

public:
    // 0x82C1C1A8
    static Transaction_ListNewestContentBlobs *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 26)
            return NULL;
        return static_cast<Transaction_ListNewestContentBlobs *>(trans);
    }

    // 0x82C5EDF0
    virtual unsigned int GetType() const
    {
        return 26;
    }

    // 0x82C5ED38
    Transaction_ListNewestContentBlobs(ContentType type, int n)
        : Transaction_ListBlobBase(SortBlobInfo::ByBlobId),
          mType(type),
          mN(n)
    {
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);
};

/// Uploads content as a blob (with its thumbnail's blob id); the content is copied into the online
/// heap and freed with the transaction.
class Transaction_PostContentBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_PostContentBlob> Ptr;
    typedef CastPtr<Transaction_PostContentBlob> CastPtr;
    ContentType mType;
    void *mContent;
    unsigned int mContentSize;
    int mSlot;
    unsigned int mSize;
    __int64 mThumbnail;
    __int64 mBlobId;

public:
    // 0x82C1BEF0
    static Transaction_PostContentBlob *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 19)
            return NULL;
        return static_cast<Transaction_PostContentBlob *>(trans);
    }

    // 0x82C5E660
    virtual unsigned int GetType() const
    {
        return 19;
    }

    // A string (with its terminator) as the content of a slot.
    // 0x82C5E750
    Transaction_PostContentBlob(ContentType type, const char *contentStr, int slot, unsigned int fileSize, __int64 thumbnail)
        : mType(type),
          mContent(NULL),
          mSlot(slot),
          mSize(fileSize),
          mThumbnail(thumbnail),
          mBlobId(0)
    {
        SetContent(contentStr, strlen(contentStr) + 1);
    }

    // contentSize bytes of content, in no slot (-1).
    // 0x82C5E570
    Transaction_PostContentBlob(ContentType type, const void *content, unsigned int contentSize, __int64 thumbnail)
        : mType(type),
          mContent(NULL),
          mSlot(-1),
          mSize(contentSize),
          mThumbnail(thumbnail),
          mBlobId(0)
    {
        SetContent(content, contentSize);
    }

    // 0x82C5E670
    virtual ~Transaction_PostContentBlob()
    {
        OnlineFree(mContent);
    }

    // 0x82C1BF58
    __int64 GetBlobId() const
    {
        return mBlobId;
    }

private:
    // 0x82C1BF68
    void SetContent(const void *content, unsigned int contentSize)
    {
        mContentSize = contentSize;
        mContent = OnlineAlloc(contentSize, "PostContentBlob");
        rw::core::stdc::MemCopy(mContent, content, mContentSize);
    }

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Uploads a JPEG thumbnail as a blob (the caller keeps the data); its blob id goes with the content.
class Transaction_PostThumbnailBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_PostThumbnailBlob> Ptr;
    typedef CastPtr<Transaction_PostThumbnailBlob> CastPtr;
    ContentType mType;
    void *mJpgData;
    unsigned int mJpgSize;
    int mSlot;
    __int64 mBlobId;

public:
    // 0x82C1BFD8
    static Transaction_PostThumbnailBlob *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 20)
            return NULL;
        return static_cast<Transaction_PostThumbnailBlob *>(trans);
    }

    // 0x82C4C4E0
    virtual unsigned int GetType() const
    {
        return 20;
    }

    // 0x82C4C458
    Transaction_PostThumbnailBlob(ContentType type, void *jpgData, unsigned int jpgSize, int slot)
        : mType(type),
          mJpgData(jpgData),
          mJpgSize(jpgSize),
          mSlot(slot),
          mBlobId(0)
    {
    }

    // 0x82C1C040
    __int64 GetBlobId() const
    {
        return mBlobId;
    }

private:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Rates a blob (1 to 10).
class Transaction_RateBlob : public Transaction_BlobBase
{
    typedef Ptr<Transaction_RateBlob> Ptr;
    typedef CastPtr<Transaction_RateBlob> CastPtr;
    __int64 mBlobId;
    int mRating;

public:
    static Transaction_RateBlob *Cast(ITransaction *);

    // 0x82C4C7F8
    virtual unsigned int GetType() const
    {
        return 24;
    }

    // 0x82C4C708 (the asserts report lines 328 and 329 of the original header)
    Transaction_RateBlob(__int64 blobId, int rating)
        : mBlobId(blobId),
          mRating(rating)
    {
#line 328
        XCORE_ASSERT_MSG(rating > 0, "Rating must be greater than zero!\n");
        XCORE_ASSERT_MSG(rating <= 10, "Rating must be less than 10!\n");
    }

private:
    // 0x82C4C808
    virtual void GetResults(Fesl::Transaction *result)
    {
    }

    virtual void FillTransaction(Fesl::Transaction *ft);
};

void GetBlobName(char *buffer, unsigned int bufferSize, __int64 userId, ContentType type, int slot, bool thumbnail);

void GetBlobNameForUsedAdidasKey(char *buffer, unsigned int bufferSize, int slot);

extern const char *kBlobDescription;
extern const char *kBlobDescriptionThumb;

} // namespace Net
} // namespace Sk8

#endif // NET_NETBLOBS_H
