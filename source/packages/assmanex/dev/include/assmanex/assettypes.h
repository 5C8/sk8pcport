// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Asset ID and asset type hashing (FNV through rw::RwHash*String), the arena and collection asset
/// types and the asset TOC type names of the textures.

#ifndef ASSMANEX_ASSETTYPES_H
#define ASSMANEX_ASSETTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/hash/hash.h"

namespace assman {

/**
  \brief Hashes an asset name to its 64-bit asset ID.
  \param s  The asset name.
  \return   rw::RwHash64String of the name from rw::RWHASH64_INIT.
*/
// 0x827A73B0
inline unsigned __int64 AssetIDHashName(const char *s)
{
    return rw::RwHash64String(s, rw::RWHASH64_INIT);
}

/**
  \brief Hashes an asset type name to its 32-bit asset type.
  \param s  The type name.
  \return   rw::RwHash32String of the name from rw::RWHASH32_INIT.
*/
// 0x827A5110
inline unsigned int AssetTypeHashName(const char *s)
{
    return rw::RwHash32String(s, rw::RWHASH32_INIT);
}

// Internal linkage: every file that includes this header hashes its own copies at startup (63 copies of
// each dynamic initializer in the binary, e.g. 0x841FCD98 and 0x841FCDD0).
const unsigned int kAssetType_Arena = AssetTypeHashName("Arena");
const unsigned int kAssetType_Collection = AssetTypeHashName("Collection");

// 0x831F8070
inline const char *AssetTocType_Texture()
{
    return "Texture";
}

// 0x831F8080
inline const char *AssetTocType_MiniMapTexture()
{
    return "MiniMapTexture";
}

// 0x831F8090
inline const char *AssetTocType_CubeMapTexture()
{
    return "CubeMapTexture";
}

// The asset types of the texture TOC entries (hashes of the names above, set at start-up in assettypes.cpp).
extern unsigned int kAssetTocType_Texture, kAssetTocType_MiniMapTexture, kAssetTocType_CubeMapTexture;

} // namespace assman

#endif // ASSMANEX_ASSETTYPES_H
