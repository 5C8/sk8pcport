// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAssetID: an asset's identifier, the 64-bit hash of its name.

#ifndef ASSMAN_ASSETID_H
#define ASSMAN_ASSETID_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/functional.h"
#include "rw/core/hash/hash.h"
// Every file of the binary that has kNullAssetID's start-up initializer has those of assettypes.h
// (kAssetType_Arena, kAssetType_Collection) and assetutils.h (kInvalidHashID, kNullHashedID) just
// before it (58 of 58), so this header includes both first.
#include "assmanex/assettypes.h"
#include "assman/assetutils.h"

namespace assman {

/// The ID of no asset (set at start-up, in assettypes.cpp, to the hash of "InvalidStringHash").
extern unsigned __int64 kInvalidAssetID;

/**
  \brief Identifies an asset by the 64-bit FNV-1 hash of its name (rw::RwHash64String).
*/
class cAssetID
{
    unsigned __int64 mID;

public:
    // 0x827EC1C0
    cAssetID() : mID(kInvalidAssetID) { }

    // 0x827EC1D8
    cAssetID(unsigned __int64 assetID) : mID(assetID) { }

    // 0x827A7C40
    cAssetID(const char *assetName) : mID(rw::RwHash64String(assetName, rw::RWHASH64_INIT)) { }

    /// \return  The hash.
    operator unsigned __int64() const
    {
        return mID;
    }
};

// Every file that includes this header gets its own copy (and start-up initializer) of this.
static cAssetID kNullAssetID("Null Asset ID");

} // namespace assman

namespace eastl {

/// Asset IDs hash (for hash_map and hash_set) to the sum of the two halves of the 64-bit ID.
template <>
struct hash<assman::cAssetID>
{
    // 0x8287F150
    size_t operator()(assman::cAssetID val) const
    {
        return (size_t)(val >> 32) + (size_t)val;
    }
};

} // namespace eastl

#endif // ASSMAN_ASSETID_H
