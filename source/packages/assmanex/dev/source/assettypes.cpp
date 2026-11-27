// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The invalid asset ID and asset type, and the hashed asset TOC types of the textures (all computed at start-up).

#include "assmanex/assettypes.h"

#include "assman/assetid.h"
#include "assman/assettype.h"
#include "rw/core/hash/hash.h"

namespace assman {

// The invalid IDs are hashes of a name no asset or type has.
unsigned __int64 kInvalidAssetID = AssetIDHashName("InvalidStringHash");
unsigned int kInvalidAssetType = AssetTypeHashName("InvalidStringHash");

// The asset types of the texture TOC entries.
unsigned int kAssetTocType_Texture = AssetTypeHashName(AssetTocType_Texture());
unsigned int kAssetTocType_MiniMapTexture = AssetTypeHashName(AssetTocType_MiniMapTexture());
unsigned int kAssetTocType_CubeMapTexture = AssetTypeHashName(AssetTocType_CubeMapTexture());

} // namespace assman
