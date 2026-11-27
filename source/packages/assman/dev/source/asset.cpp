// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAsset: construction and destruction of a loaded asset's registry record.

#include "assman/asset.h"

namespace assman {

/**
  \brief Records a loaded asset.
  \param assetID    The asset's ID.
  \param assetType  The asset's type.
  \param assetData  The object the type's process callback made from the loaded data.
*/
// 0x831F8118
cAsset::cAsset(cAssetID assetID, cAssetType assetType, void *assetData)
{
    // The members are default constructed first (kInvalidAssetID, kInvalidAssetType), then assigned.
    mAssetID = assetID;
    mAssetType = assetType;
    mAssetData = assetData;
}

/**
  \brief Does nothing: the asset data is freed by the asset manager, not by its record.
*/
// 0x831F8140
cAsset::~cAsset()
{
}

} // namespace assman
