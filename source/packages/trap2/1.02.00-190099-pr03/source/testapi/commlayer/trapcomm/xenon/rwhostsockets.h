// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon host declarations of the trap2 socket layer: the start-up parameters of rw::Socket::StartupLib.
///
/// The trap2 library shipped without debug info, so this header was rebuilt from the binary (layout from
/// the Skate 2 PDB, which the Skate 1 code matches; which declarations this header held is a
/// reconstruction).

#ifndef TRAPCOMM_XENON_RWHOSTSOCKETS_H
#define TRAPCOMM_XENON_RWHOSTSOCKETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "private_hostsockets.h"

namespace rw {

/// What rw::Socket::StartupLib passes to XNetStartup and WSAStartup (the winsock version and the
/// network parameters); NULL there starts with the defaults (security bypassed, winsock 2.2).
struct StartupData
{
    short version;
    XNetStartupParams xnetStartupParams;
    WSAData wsaData;
};

} // namespace rw

#endif // TRAPCOMM_XENON_RWHOSTSOCKETS_H
