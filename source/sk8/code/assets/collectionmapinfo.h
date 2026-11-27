// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Where one asset collection lives in a stream: stream ID, byte offset, asset count, size and format.
#ifndef ASSETS_COLLECTIONMAPINFO_H
#define ASSETS_COLLECTIONMAPINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetutils.h"
#include "collectionrequest.h"

namespace assman {

/// Stream map entry for one collection: which stream holds it, at what offset, and how it is stored.
class cCollectionMapInfo
{
    cAssetID mCollectionID;
    cHashedID mStreamID;
    unsigned __int64 mOffset;
    int mNumAssets;
    int mSize;
    eStreamFormat mFormat;

public:
    cCollectionMapInfo();

    cCollectionMapInfo(cAssetID collectionID, cHashedID streamID, unsigned __int64 offset, int numAssets, int size, eStreamFormat format)
        : mCollectionID(collectionID)
    {
        // mStreamID is default-constructed (kInvalidHashID) first, then assigned: the binary keeps both stores.
        mStreamID = streamID;
        mOffset = offset;
        mNumAssets = numAssets;
        mSize = size;
        mFormat = format;
    }

    ~cCollectionMapInfo()
    {
    }

    cHashedID getStreamID() const
    {
        return mStreamID;
    }

    unsigned __int64 GetOffset() const
    {
        return mOffset;
    }

    int GetNumAssets() const
    {
        return mNumAssets;
    }

    int GetSize() const
    {
        return mSize;
    }

    eStreamFormat GetFormat() const
    {
        return mFormat;
    }

    void SetStreamID(cHashedID streamID)
    {
        mStreamID = streamID;
    }

    void SetOffset(unsigned __int64 offset)
    {
        mOffset = offset;
    }

    void SetNumAssets(int numAssets)
    {
        mNumAssets = numAssets;
    }

    void SetSize(int size)
    {
        mSize = size;
    }

    void SetFormat(eStreamFormat format)
    {
        mFormat = format;
    }
};

} // namespace assman

#endif // ASSETS_COLLECTIONMAPINFO_H
