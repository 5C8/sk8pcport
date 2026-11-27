// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetRefCounter: reference counts of assets by asset ID.

#ifndef ASSMAN_ASSETREFCOUNTER_H
#define ASSMAN_ASSETREFCOUNTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "assman/assetid.h"
#include "xcore/impl/assert.h"

namespace assman {

/// Reference count of each asset ID, kept in a fixed hash map of N nodes and M buckets (the asset activation
/// manager uses <1024, 512>, the presentation thread <4096, 2048>). Every reference must be removed before
/// it is destroyed.
template <int N, int M>
class cAssetRefCounter
{
    typedef eastl::fixed_hash_map<cAssetID,unsigned int,N,M,1,eastl::hash<cAssetID>,eastl::equal_to<cAssetID>,0,eastl::allocator> AssetMap;
    AssetMap mAssetMap;

public:
    // The asserts pass __LINE__: #line puts each member on its line in the shipped header.

    // 0x828AE4B0: cAssetRefCounter<1024,512>
    // 0x82CBB368: cAssetRefCounter<4096,2048>
#line 17
    cAssetRefCounter() {}

    // 0x82834488: cAssetRefCounter<1024,512>
    // 0x82CBB3B0: cAssetRefCounter<4096,2048>
#line 18
    ~cAssetRefCounter() { XCORE_ASSERT(mAssetMap.empty()); }

    /**
      \brief Adds a reference to an asset.
      \param assetID  The asset.
      \return         1 when this is the asset's first reference (a new entry), else 0.
    */
    // 0x828A7610: cAssetRefCounter<1024,512>
    // 0x82CB9E88: cAssetRefCounter<4096,2048>
    int AddAsset(cAssetID assetID)
#line 22
    {
        typename AssetMap::iterator it = mAssetMap.find(assetID);
        if (it != mAssetMap.end())
        {
            ++it->second;
            return 0;
        }
        mAssetMap.insert(typename AssetMap::value_type(assetID, 1));
        return 1;
    }

    /**
      \brief Removes a reference to an asset, which must have one.
      \param assetID  The asset.
      \return         1 when that was the asset's last reference (its entry is erased), else 0.
    */
    // 0x828A1388: cAssetRefCounter<1024,512>
    // 0x82CB7288: cAssetRefCounter<4096,2048>
    int RemAsset(cAssetID assetID)
#line 36
    {
        typename AssetMap::iterator it = mAssetMap.find(assetID);
        XCORE_ASSERT(it != mAssetMap.end());
        // The count is decremented either way; the entry goes with the last reference.
        if (it->second-- != 1)
            return 0;
        mAssetMap.erase(it);
        return 1;
    }
};

} // namespace assman

#endif // ASSMAN_ASSETREFCOUNTER_H
