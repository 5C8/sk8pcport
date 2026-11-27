// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FilloutProtoTunnelInfo: fills the DirtySock tunnel description of a remote game manager peer.

#ifndef FESL_GAMEMANAGER_GAMEMANAGERUTIL_H
#define FESL_GAMEMANAGER_GAMEMANAGERUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

struct ProtoTunnelInfoT;

namespace Fesl {

void FilloutProtoTunnelInfo(ProtoTunnelInfoT *info, unsigned int remoteAddr, unsigned short remotePort, unsigned int remoteClientId);

} // namespace Fesl

#endif // FESL_GAMEMANAGER_GAMEMANAGERUTIL_H
