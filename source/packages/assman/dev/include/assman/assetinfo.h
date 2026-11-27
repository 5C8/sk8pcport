// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetInfo: the type of an asset and the resource descriptor of its loaded data.

#ifndef ASSMAN_ASSETINFO_H
#define ASSMAN_ASSETINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assettype.h"
#include "rw/core/resource/resourcetarget.h"

namespace assman {

/// What the asset manager knows of an asset before loading it: its type and the sizes and
/// alignments of the memory its data needs.
class cAssetInfo
{
    cAssetType mAssetType;
    rw::ResourceDescriptor mAssetResourceDescriptor;

public:
    /**
      \brief Copies an asset info (the members are default constructed first, then assigned).
      \param src  The asset info to copy.
    */
    // 0x831F9E68
    cAssetInfo(const cAssetInfo &src)
    {
        mAssetType = src.mAssetType;
        mAssetResourceDescriptor = src.mAssetResourceDescriptor;
    }

    /**
      \brief Makes the info of an asset of the given type and resource descriptor.
      \param assetType                The asset's type.
      \param assetResourceDescriptor  The memory the asset's data needs.
    */
    // 0x82898A10
    cAssetInfo(cAssetType assetType, const rw::ResourceDescriptor &assetResourceDescriptor)
    {
        mAssetType = assetType;
        mAssetResourceDescriptor = assetResourceDescriptor;
    }

    /**
      \brief Makes an empty info: invalid asset type, empty resource descriptor.
    */
    // 0x828989B0
    cAssetInfo()
    {
    }

    // 0x831F80E0
    cAssetInfo &operator=(const cAssetInfo &src)
    {
        mAssetType = src.mAssetType;
        mAssetResourceDescriptor = src.mAssetResourceDescriptor;
        return *this;
    }

    // 0x831F80D0
    cAssetType AssetType() const
    {
        return mAssetType;
    }

    // 0x8287F230
    const rw::ResourceDescriptor &AssetResourceDescriptor() const
    {
        return mAssetResourceDescriptor;
    }

    /**
      \brief Size of the asset's data: its main memory, disposable and physical parts.
      \return  The size in bytes.
    */
    // 0x828888E8
    int AssetSize() const
    {
        return mAssetResourceDescriptor.GetMemoryResourceDescriptor().GetSize()
             + mAssetResourceDescriptor.GetDisposableResourceDescriptor().GetSize()
             + (rw::BASERESOURCE_PHYSICAL_IS_SEPARATE ? mAssetResourceDescriptor.Xbox2GetPhysicalResourceDescriptor().GetSize() : 0);
    }

    void SetResourceDescriptor(const rw::ResourceDescriptor &);
};

} // namespace assman

#endif // ASSMAN_ASSETINFO_H
