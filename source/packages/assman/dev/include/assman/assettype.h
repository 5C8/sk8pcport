// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetType: an asset type's identifier, the 32-bit hash of its name ("Texture", ...).

#ifndef ASSMAN_ASSETTYPE_H
#define ASSMAN_ASSETTYPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/functional.h"
#include "rw/core/hash/hash.h"

namespace assman {

/// The type of no asset (set at start-up, in assettypes.cpp, to the hash of "InvalidStringHash").
extern unsigned int kInvalidAssetType;

/**
  \brief Identifies an asset type by the 32-bit FNV-1 hash of its name (rw::RwHash32String).
*/
class cAssetType
{
    unsigned int mType;

public:
    // 0x8287F170
    cAssetType() : mType(kInvalidAssetType) { }

    // 0x8287F188
    cAssetType(unsigned int assetType) : mType(assetType) { }

    // 0x8287F198
    cAssetType(const char *assetTypeName) : mType(rw::RwHash32String(assetTypeName, rw::RWHASH32_INIT)) { }

    /// \return  The hash.
    // 0x8287F1F0
    operator unsigned int() const
    {
        return mType;
    }
};

} // namespace assman

namespace eastl {

/// Asset types hash (for hash_map and hash_set) to their own value.
template <>
struct hash<assman::cAssetType>
{
    // 0x8287F200
    size_t operator()(assman::cAssetType val) const
    {
        return (size_t)(unsigned int)val;
    }
};

} // namespace eastl

#endif // ASSMAN_ASSETTYPE_H
