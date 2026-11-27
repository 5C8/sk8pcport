// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Asset stream helpers: collection ID hashing and the file extensions of the Xenon stream files.

#ifndef ASSMANEX_ASSETSTREAM_H
#define ASSMANEX_ASSETSTREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assmanex/platformfileext.h"
#include "rw/core/hash/hash.h"

namespace assman {

/// The ID of no collection (set at start-up, in assetstream.cpp, to the hash of "InvalidStringHash").
extern unsigned __int64 kInvalidCollectionID;

// 0x831F80A0
/**
  \brief Hashes a collection name into its 64-bit collection ID.
  \param s  Collection name.
  \return   rw::RwHash64String of the name, seeded with rw::RWHASH64_INIT.
*/
inline unsigned __int64 CollectionIDHashName(const char *s)
{
    return rw::RwHash64String(s, rw::RWHASH64_INIT);
}

// File extensions of the Xenon stream files: stream file, map, space, table and mini map (on PC the
// converted ones: csf, csm, css, cst, cmm; assmanex/platformfileext.h).

// 0x8287F240
inline const char *XenonStreamFileExt()
{
    return ASSMANEX_STREAM_FILE_EXT;
}

// 0x8287F250
inline const char *XenonStreamMapExt()
{
    return ASSMANEX_STREAM_MAP_EXT;
}

// 0x8287F260
inline const char *XenonStreamSpaceExt()
{
    return ASSMANEX_STREAM_SPACE_EXT;
}

// 0x8287F270
inline const char *XenonStreamTableExt()
{
    return ASSMANEX_STREAM_TABLE_EXT;
}

// 0x8287F280
inline const char *XenonStreamMiniMapExt()
{
    return ASSMANEX_STREAM_MINIMAP_EXT;
}

} // namespace assman

#endif // ASSMANEX_ASSETSTREAM_H
