// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The library's version record and its checks.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions; the PPMalloc 1.23.04 reference has the same file).

#include "ppmalloc/version.h"

namespace EA {
namespace Allocator {

// 0x82268130 (internal linkage: no symbol in the map)
const Version gVersion =
{
    PPMALLOC_VERSION_MAJOR,
    PPMALLOC_VERSION_MINOR,
    PPMALLOC_VERSION_PATCH
};

/**
  \brief The version the library was built as.
  \return      The library's version record.
*/
// 0x830CD958
const Version *GetVersion()
{
    return &gVersion;
}

/**
  \brief Checks that the linked library is the version the caller's headers describe.
  \param majorVersion  The caller's PPMALLOC_VERSION_MAJOR.
  \param minorVersion  The caller's PPMALLOC_VERSION_MINOR.
  \param patchVersion  The caller's PPMALLOC_VERSION_PATCH.
  \return              True if all three match the library's.
*/
// 0x830CD968
bool CheckVersion(int majorVersion, int minorVersion, int patchVersion)
{
    return majorVersion == PPMALLOC_VERSION_MAJOR &&
           minorVersion == PPMALLOC_VERSION_MINOR &&
           patchVersion == PPMALLOC_VERSION_PATCH;
}

} // namespace Allocator
} // namespace EA
