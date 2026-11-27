// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online protocol versions: the game's network version number and the version strings of the
/// game, upload (file server) and adidas protocols ("Skate-%d", "Upload-%d", "Adidas-%d").

#ifndef NETVERSION_H
#define NETVERSION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Net {

int GetVersion();

const char *GetProtocolVersion();

const char *GetFileServerProtocolVersion();

const char *GetAdidasProtocolVersion();

} // namespace Net
} // namespace Sk8

#endif // NETVERSION_H
