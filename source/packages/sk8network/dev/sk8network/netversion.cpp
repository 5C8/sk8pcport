// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online protocol versions: the game's network version number and the version strings of the
/// game, upload (file server) and adidas protocols, built from it on first use.

#include "netversion.h"

#include <stdio.h>

namespace Sk8 {
namespace Net {

/// The network version of this build (the number in the protocol version strings).
enum { kNetworkVersion = 68 };

/**
  \brief Gets the network version of this build.
  \return  The version number (68).
*/
// 0x833B2510
int GetVersion()
{
    return kNetworkVersion;
}

/**
  \brief Gets the version string of the game protocol.
  \return  "Skate-<version>", built on the first call.
*/
// 0x833B2518
const char *GetProtocolVersion()
{
    static const char *sProcName = NULL;
    static char sBuffer[256];

    if (sProcName == NULL)
    {
        sprintf(sBuffer, "Skate-%d", GetVersion());
        sProcName = sBuffer;
    }

    return sProcName;
}

/**
  \brief Gets the version string of the upload (file server) protocol.
  \return  "Upload-<version>", built on the first call.
*/
// 0x833B2578
const char *GetFileServerProtocolVersion()
{
    static const char *sProcName = NULL;
    static char sBuffer[256];

    if (sProcName == NULL)
    {
        sprintf(sBuffer, "Upload-%d", GetVersion());
        sProcName = sBuffer;
    }

    return sProcName;
}

/**
  \brief Gets the version string of the adidas protocol.
  \return  "Adidas-<version>", built on the first call.
*/
// 0x833B25D8
const char *GetAdidasProtocolVersion()
{
    static const char *sProcName = NULL;
    static char sBuffer[256];

    if (sProcName == NULL)
    {
        sprintf(sBuffer, "Adidas-%d", GetVersion());
        sProcName = sBuffer;
    }

    return sProcName;
}

} // namespace Net
} // namespace Sk8
