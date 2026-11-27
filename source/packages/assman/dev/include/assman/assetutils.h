// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cHashedID: a 64-bit hashed name, for identifiers that are neither assets nor asset types.

#ifndef ASSMAN_ASSETUTILS_H
#define ASSMAN_ASSETUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/functional.h"
#include "rw/core/hash/hash.h"

namespace assman {

/// The ID of nothing. A const in the header: every file that includes it has its own copy,
/// computed at start-up.
const unsigned __int64 kInvalidHashID = rw::RwHash64String("InvalidStringHash", rw::RWHASH64_INIT);

/**
  \brief An identifier made from the 64-bit FNV-1 hash of a string (rw::RwHash64String).
*/
class cHashedID
{
    unsigned __int64 mID;

public:
    // 0x8287F108
    cHashedID() : mID(kInvalidHashID) { }

    // 0x8287F120
    cHashedID(unsigned __int64 hashedID) : mID(hashedID) { }

    // 0x827A7BE8
    cHashedID(const char *s) : mID(rw::RwHash64String(s, rw::RWHASH64_INIT)) { }

    /// \return  The hash.
    // 0x8287F130
    operator unsigned __int64() const
    {
        return mID;
    }
};

// Every file that includes this header gets its own copy (and start-up initializer) of this.
static cHashedID kNullHashedID("Null Hashed ID");

} // namespace assman

namespace eastl {

/// Hashed IDs hash (for hash_map and hash_set) to the low 32 bits of the ID.
template <>
struct hash<assman::cHashedID>
{
    // 0x8287F140
    size_t operator()(assman::cHashedID val) const
    {
        return (size_t)(unsigned __int64)val;
    }
};

} // namespace eastl

#endif // ASSMAN_ASSETUTILS_H
