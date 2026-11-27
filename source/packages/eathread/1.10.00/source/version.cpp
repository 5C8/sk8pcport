// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The EAThread version data (GetVersion, CheckVersion), to check at run time which version of the
/// library is linked in.

#include "eathread/version.h"

namespace EA {
namespace Thread {

/// The library's version (read-only data; the binary has it in .rdata).
const Version gVersion =
{
    EATHREAD_VERSION_MAJOR,
    EATHREAD_VERSION_MINOR,
    EATHREAD_VERSION_PATCH
};

/**
  \brief Gets the version of the library linked in.
  \return  The version data.
*/
// 0x831FE868
const Version *GetVersion()
{
    return &gVersion;
}

/**
  \brief Checks that the library linked in is the given version.
  \param majorVersion  Major version number.
  \param minorVersion  Minor version number.
  \param patchVersion  Patch version number.
  \return              Whether all three match the library's (1, 9, 0).
*/
// 0x831FE878
bool CheckVersion(int majorVersion, int minorVersion, int patchVersion)
{
    return (majorVersion == EATHREAD_VERSION_MAJOR) && (minorVersion == EATHREAD_VERSION_MINOR) &&
           (patchVersion == EATHREAD_VERSION_PATCH);
}

} // namespace Thread
} // namespace EA
