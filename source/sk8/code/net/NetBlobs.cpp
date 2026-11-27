// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net blob transactions (upload, list, download, rate, delete user content); names "<userId>-<type>-<slot>[-<thumbnail type>]".

#include "NetBlobs.h"
#include "netconn.h"
#include "NetUtil.h"
#include "debug/manager.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "fesl/blobservice.h"
#include "fesl/feslgeneral.h"
#include <stdio.h>

namespace Sk8 {
namespace Net {
const char *kBlobDescription = "SKATE Content Blob";
const char *kBlobDescriptionThumb = "SKATE Content Blob";

// 0x82CC4428
void GetBlobName(char *buffer, unsigned int bufferSize, __int64 userId, ContentType type, int slot, bool thumbnail)
{
    if (thumbnail)
        _snprintf(buffer, bufferSize, "%I64d-%s-%d-%s", userId, GetContentName(type), slot, GetContentName(CT_Thumbnail));
    else
        _snprintf(buffer, bufferSize, "%I64d-%s-%d", userId, GetContentName(type), slot);
}

// 0x82CC44F0
void GetBlobNameForUsedAdidasKey(char *buffer, unsigned int bufferSize, int slot)
{
    const char *addr = NetConnMAC();
    XCORE_ASSERT(addr && *addr);
    _snprintf(buffer, bufferSize, "Used-%s-%d", addr, slot);
}

/**
  \brief Constructs an empty blob info: no user, blob or thumbnail, slot -1.
*/
// 0x82CC4580
BlobInfo::BlobInfo()
: userId(-1),
  blobId(0),
  thumbnailId(0),
  contentType(CT_Unknown),
  downloadCount(0),
  rating(0.0f),
  reviewCount(0),
  slot(-1),
  contentSize(0)
{
    creatorName[0] = '\0';
}

/**
  \brief Constructs the info of a listed blob.
  \param info  The blob's info from the blob service; its slot and size attributes are read when present.
*/
// 0x82CC45D0
BlobInfo::BlobInfo(Fesl::BlobGetBlobInfoResult &info)
: userId(info.GetOwner()->GetId()),
  blobId(info.GetBlobId()),
  thumbnailId(info.GetThumbnailBlobId())
{
    contentType = GetContentType(info.GetBlobType());
    downloadCount = info.GetDownloadCount();
    rating = info.GetRating();
    reviewCount = info.GetReviewCount();
    slot = -1;
    contentSize = 0;
    rating = rw::math::Clamp(rating, 0.0f, 10.0f);

    char value[32];
    const char *slotName = GetContentAttrib(CA_Slot);
    if (info.GetBlobAttributeByName(slotName, strlen(slotName), value, sizeof(value)))
        slot = rw::core::stdc::ConvertAToI(value);

    // The size attribute's name is passed with its terminator counted (unlike the slot's).
    const char *sizeName = GetContentAttrib(CA_Size);
    if (info.GetBlobAttributeByName(sizeName, strlen(sizeName) + 1, value, sizeof(value)))
        contentSize = rw::core::stdc::ConvertAToI(value);

    strcpy(creatorName, info.GetCreator());
}

/**
  \brief The transactor of the blob service.
*/
// 0x82CC47B0
Fesl::Transactor *Transaction_BlobBase::GetTransactor()
{
    return GetBlobService()->GetTransactor();
}

/**
  \brief Reads the listed blobs into mBlobs, sorted by mSort.
  \param ft  The finished list transaction.
*/
// 0x82CF5A60
void Transaction_ListBlobBase::GetResults(Fesl::Transaction *ft)
{
    Fesl::BlobListBlobInfoResult result(ft);
    Fesl::BlobGetBlobInfoResult blobInfo;

    while (result.GetNextBlobGetBlobInfoResultObject(&blobInfo))
        {
        BlobInfo info(blobInfo);
        mBlobs.push_back(info);
    }

    eastl::quick_sort(mBlobs.begin(), mBlobs.end(), mSort);
}

/**
  \brief Uploads the content blob, named for the local user, type and slot, with its slot, size and game version
         attributes and mThumbnail as thumbnail.
  \param ft  The transaction to fill.
*/
// 0x82CD9270
void Transaction_PostContentBlob::FillTransaction(Fesl::Transaction *ft)
{
    const Fesl::PlasmaUser *user = GetUserManager()->GetLocalUser();

    char userId[32];
    _snprintf(userId, sizeof(userId), "%I64d", user->GetUserId());

    char blobName[32];
    if (mType == CT_AdidasKeyUsed)
        GetBlobNameForUsedAdidasKey(blobName, sizeof(blobName), mSlot);
    else
        GetBlobName(blobName, sizeof(blobName), user->GetUserId(), mType, mSlot, false);

    char blobSlot[32];
    char blobSize[32];
    _snprintf(blobSlot, sizeof(blobSlot), "%d", mSlot);
    _snprintf(blobSize, sizeof(blobSize), "%d", mSize);

    Fesl::NameValuePair<const char *> attribs[CA_Count];
    attribs[CA_Slot].Set(GetContentAttrib(CA_Slot), blobSlot);
    attribs[CA_Size].Set(GetContentAttrib(CA_Size), blobSize);
    attribs[CA_GameVersion].Set(GetContentAttrib(CA_GameVersion), GetGameVersionString());

    const Fesl::BlobInfoObject blobInfo(GetBlobFormat(mType), mThumbnail, userId, blobName, kBlobDescription,
                                        kBlobDescription, Fesl::FeslLocale::ENGLISH_US, attribs, CA_Count, "1.0");
    Fesl::Owner owner(user);

    GetBlobService()->AddBlob(ft, &owner, GetBlobType(mType), mContent, mContentSize, &blobInfo);
}

/**
  \brief Reads the id of the uploaded blob.
  \param ft  The finished transaction.
*/
// 0x82CC4850
void Transaction_PostContentBlob::GetResults(Fesl::Transaction *ft)
{
    mBlobId = ft->GetInt64("blobId", 0);
}

/**
  \brief Uploads the thumbnail (JPEG) of a content slot, as Transaction_PostContentBlob does the content.
  \param ft  The transaction to fill.
*/
// 0x82CD9538
void Transaction_PostThumbnailBlob::FillTransaction(Fesl::Transaction *ft)
{
    const Fesl::PlasmaUser *user = GetUserManager()->GetLocalUser();

    char userId[32];
    _snprintf(userId, sizeof(userId), "%I64d", user->GetUserId());

    char blobName[32];
    GetBlobName(blobName, sizeof(blobName), user->GetUserId(), mType, mSlot, true);

    char blobSlot[32];
    char blobSize[32];
    _snprintf(blobSlot, sizeof(blobSlot), "%d", mSlot);
    _snprintf(blobSize, sizeof(blobSize), "%d", mJpgSize);

    Fesl::NameValuePair<const char *> attribs[CA_Count];
    attribs[CA_Slot].Set(GetContentAttrib(CA_Slot), blobSlot);
    attribs[CA_Size].Set(GetContentAttrib(CA_Size), blobSize);
    attribs[CA_GameVersion].Set(GetContentAttrib(CA_GameVersion), GetGameVersionString());

    // A thumbnail has no thumbnail of its own.
    const Fesl::BlobInfoObject blobInfo(GetBlobFormat(CT_Thumbnail), 0, userId, blobName, kBlobDescriptionThumb,
                                        kBlobDescriptionThumb, Fesl::FeslLocale::ENGLISH_US, attribs, CA_Count, "1.0");
    Fesl::Owner owner(user);

    GetBlobService()->AddBlob(ft, &owner, GetBlobType(CT_Thumbnail), mJpgData, mJpgSize, &blobInfo);
}

/**
  \brief Reads the id of the uploaded thumbnail.
  \param ft  The finished transaction.
*/
// 0x82CC48A0
void Transaction_PostThumbnailBlob::GetResults(Fesl::Transaction *ft)
{
    mBlobId = ft->GetInt64("blobId", 0);
}

/**
  \brief Lists the content blobs of an owner (the local user when mOwner is -1; any owner for adidas content),
         of mType unless CT_Unknown, in mSlot unless -1.
  \param ft  The transaction to fill.
*/
// 0x82CD97D8
void Transaction_ListContentBlobs::FillTransaction(Fesl::Transaction *ft)
{
    char slotName[32];
    rw::core::stdc::Snprintf(slotName, sizeof(slotName), "%d", mSlot);

    Fesl::NameValuePair<const char *> slotPair;
    slotPair.Set(GetContentAttrib(CA_Slot), slotName);
    Fesl::QueryElement slotQuery(&slotPair, Fesl::COMPARE_EQUAL);

    const __int64 ownerId = (mOwner != -1) ? mOwner : GetLocalPeerID();
    Fesl::Owner owner(ownerId, Fesl::kOwnerTypeUser);

    Fesl::BlobQueryObject queryObject;
    if (mType != CT_Adidas)
        queryObject.SetOwner(&owner);
    if (mType != CT_Unknown)
        queryObject.SetBlobType(GetBlobType(mType));
    if (mSlot != -1)
        queryObject.SetCustomAttributeQueryArray(&slotQuery, 1);

    GetBlobService()->ListBlobInfo(ft, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER,
                                   Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN, 0, &queryObject);
}

/**
  \brief Lists the newest blobs of mType (at most BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN).
  \param ft  The transaction to fill.
*/
// 0x82CC48F0
void Transaction_ListNewestContentBlobs::FillTransaction(Fesl::Transaction *ft)
{
    GetBlobService()->ListNewestBlobInfo(ft, GetBlobType(mType), eastl::min_alt(mN, Fesl::BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN));
}

/**
  \brief Frees the downloaded content.
*/
// 0x82CD99B0
Transaction_GetContentBlob::~Transaction_GetContentBlob()
{
    if (mContent != NULL)
    {
        OnlineFree(mContent);
        mContent = NULL;
    }
}

/**
  \brief Downloads the content of blob mBlobId.
  \param ft  The transaction to fill.
*/
// 0x82CC49B8
void Transaction_GetContentBlob::FillTransaction(Fesl::Transaction *ft)
{
    GetBlobService()->GetBlobContent(ft, mBlobId);
}

/**
  \brief Copies the downloaded content into a new buffer (mContent, mSize).
  \param ft  The finished transaction.
*/
// 0x82CC4A60
void Transaction_GetContentBlob::GetResults(Fesl::Transaction *ft)
{
    Fesl::BlobGetBlobContentResult result(ft);
    mSize = result.GetBlobRealSize();
    mContent = OnlineAlloc(mSize, "Blob Content");
    result.GetBlobContent(mContent, mSize);
}

/**
  \brief Deletes blob mBlobId.
  \param ft  The transaction to fill.
*/
// 0x82CC4AD0
void Transaction_DeleteBlob::FillTransaction(Fesl::Transaction *ft)
{
    GetBlobService()->RemoveBlob(ft, mBlobId);
}

/**
  \brief A chain of transactions: first lists the local user's blobs of the content type and slot (the content
         and its thumbnail, by name with a wildcard), then deletes the listed blobs one per transaction.
  \param ft  The transaction to fill.
*/
// 0x82CD9A20
void Transaction_DeleteContentBlob::FillTransaction(Fesl::Transaction *ft)
{
    if (mBlobIds.empty())
    {
        char slotName[32];
        rw::core::stdc::Snprintf(slotName, sizeof(slotName), "%d", mSlot);

        // Room for the "*" appended below.
        char blobName[Fesl::BLOB_NAME_MAX + 2];
        if (mType == CT_AdidasKeyUsed)
            GetBlobNameForUsedAdidasKey(blobName, sizeof(blobName), mSlot);
        else
            GetBlobName(blobName, sizeof(blobName), GetLocalPeerID(), mType, mSlot, false);

        // The wildcard matches the thumbnail's name too.
        strcat(blobName, "*");

        Fesl::NameValuePair<const char *> slotPair;
        slotPair.Set(GetContentAttrib(CA_Slot), slotName);
        Fesl::QueryElement slotQuery(&slotPair, Fesl::COMPARE_EQUAL);

        // The shipped code asks for the local user id here and drops it (no owner is set on the
        // query: the name already has the user id).
        GetLocalPeerID();

        Fesl::BlobQueryObject queryObject;
        queryObject.SetBlobName(blobName);
        queryObject.SetNameWildCardStatus(true);
        queryObject.SetNameCaseSensitiveStatus(false);
        if (mSlot != -1)
            queryObject.SetCustomAttributeQueryArray(&slotQuery, 1);

        GetBlobService()->ListBlobInfo(ft, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER,
                                       Fesl::BLOB_IGNORE_PARAMETER, 25, 0, &queryObject);
    }
    else
    {
        const __int64 blobId = mBlobIds.back();
        mBlobIds.pop_back();
        GetBlobService()->RemoveBlob(ft, blobId);
    }
}

/**
  \brief Collects the ids of the listed blobs (the chain ends when all are deleted).
  \param ft  The finished transaction.
*/
// 0x82CF5B80
void Transaction_DeleteContentBlob::GetResults(Fesl::Transaction *ft)
{
    Fesl::BlobListBlobInfoResult result(ft);
    Fesl::BlobGetBlobInfoResult blobInfo;

    while (result.GetNextBlobGetBlobInfoResultObject(&blobInfo))
        mBlobIds.push_back(blobInfo.GetBlobId());

    eastl::quick_sort(mBlobIds.begin(), mBlobIds.end());
}

/**
  \brief Lists the mN best-rated blobs of mType.
  \param ft  The transaction to fill.
*/
// 0x82CC4B78
void Transaction_GetTopNRatedBlobs::FillTransaction(Fesl::Transaction *ft)
{
    Fesl::BlobQueryObject query;
    query.SetBlobType(GetBlobType(mType));

    GetBlobService()->TopNBlobRatings(ft, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER, mN,
                                      Fesl::STAT_PERIOD_INDEFINITE, 0, 0, &query);
}

/**
  \brief Lists the mN most downloaded blobs of mType.
  \param ft  The transaction to fill.
*/
// 0x82CC4C68
void Transaction_GetTopNDownloadedBlobs::FillTransaction(Fesl::Transaction *ft)
{
    Fesl::BlobQueryObject query;
    query.SetBlobType(GetBlobType(mType));

    GetBlobService()->TopNBlobDownloads(ft, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER, mN,
                                        Fesl::STAT_PERIOD_INDEFINITE, 0, 0, &query);
}

/**
  \brief Looks for the blob that marks adidas key slot mSlot of this console as used.
  \param ft  The transaction to fill.
*/
// 0x82CC4D58
void Transaction_FindUsedAdidasKey::FillTransaction(Fesl::Transaction *ft)
{
    Fesl::BlobQueryObject queryObject;
    queryObject.SetBlobType(GetBlobType(CT_AdidasKeyUsed));

    char blobName[256];
    GetBlobNameForUsedAdidasKey(blobName, sizeof(blobName), mSlot);
    queryObject.SetBlobName(blobName);

    GetBlobService()->ListBlobInfo(ft, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_IGNORE_PARAMETER,
                                   Fesl::BLOB_IGNORE_PARAMETER, Fesl::BLOB_MAX_TOPN_NEWEST_BLOB_LIST_LEN, 0, &queryObject);
}

/**
  \brief Rates blob mBlobId with mRating.
  \param ft  The transaction to fill.
*/
// 0x82CC4EA0
void Transaction_RateBlob::FillTransaction(Fesl::Transaction *ft)
{
    GetBlobService()->UpdateBlobRating(ft, mBlobId, mRating, -1);
}

} // namespace Net
} // namespace Sk8
