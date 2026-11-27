// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's version record and the functions that check it (defined in version.cpp).
///
/// The library shipped without debug info, so this header was rebuilt from the binary: the Skate 2
/// PPMalloc (1.13.01) file list names include/ppmalloc/version.h; the declarations follow the
/// PPMalloc 1.23.04 reference.

#ifndef PPMALLOC_VERSION_H
#define PPMALLOC_VERSION_H

#if defined _MSC_VER
    #pragma once
#endif

// The version numbers built into the library. The binary's record (0x82268130) says 1.11.0,
// although the package directory is 1.11.03.
#define PPMALLOC_VERSION_MAJOR 1
#define PPMALLOC_VERSION_MINOR 11
#define PPMALLOC_VERSION_PATCH 0

namespace EA {
namespace Allocator {

/// The version of the library when it was built; lets a user check that the linked library matches
/// the headers it was compiled with.
struct Version
{
    int mMajor;
    int mMinor;
    int mPatch;
};

/**
  \brief The version the library was built as.
  \return      The library's version record.
*/
const Version *GetVersion();

/**
  \brief Checks that the linked library is the version the caller's headers describe.
  \param majorVersion  The caller's PPMALLOC_VERSION_MAJOR.
  \param minorVersion  The caller's PPMALLOC_VERSION_MINOR.
  \param patchVersion  The caller's PPMALLOC_VERSION_PATCH.
  \return              True if all three match the library's.
*/
bool CheckVersion(int majorVersion, int minorVersion, int patchVersion);

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_VERSION_H
