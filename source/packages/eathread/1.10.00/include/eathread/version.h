// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EAThread version: as macros for compile-time checks, and as data from the library
/// (GetVersion, CheckVersion; source/version.cpp) to check what was linked.

#ifndef EATHREAD_VERSION_H
#define EATHREAD_VERSION_H

#if defined _MSC_VER
    #pragma once
#endif

/// The library's version numbers. The package is 1.10.00, but its version data still says
/// 1.9.0: the binary's GetVersion data is { 1, 9, 0 } and CheckVersion compares with 1, 9, 0.
#define EATHREAD_VERSION_MAJOR 1
#define EATHREAD_VERSION_MINOR 9
#define EATHREAD_VERSION_PATCH 0

/// One number for a version, to compare against EATHREAD_VERSION:
///     #if EATHREAD_VERSION >= EATHREAD_CREATE_VERSION_NUMBER(1, 9, 0)
#define EATHREAD_CREATE_VERSION_NUMBER(majorVersion, minorVersion, patchVersion) \
    ((majorVersion) * 1000000 + (minorVersion) * 1000 + (patchVersion))

/// The library's version as one number.
#define EATHREAD_VERSION \
    EATHREAD_CREATE_VERSION_NUMBER(EATHREAD_VERSION_MAJOR, EATHREAD_VERSION_MINOR, EATHREAD_VERSION_PATCH)

namespace EA {
namespace Thread {

/// A version of the library.
struct Version
{
    int mMajor;
    int mMinor;
    int mPatch;
};

/**
  \brief Gets the version of the library linked in.
  \return  The version (static data).
*/
const Version *GetVersion();

/**
  \brief Checks that the library linked in is the given version.
  \param majorVersion  Major version number.
  \param minorVersion  Minor version number.
  \param patchVersion  Patch version number.
  \return              Whether all three match the library's.
*/
bool CheckVersion(int majorVersion, int minorVersion, int patchVersion);

} // namespace Thread
} // namespace EA

#endif // EATHREAD_VERSION_H
