// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360GameManagerDemangler: the Xbox 360 NAT demangler of the Fesl game manager.

#ifndef FESL_INTERNAL_GAMEMANAGER_XB360DEMANGLER_H
#define FESL_INTERNAL_GAMEMANAGER_XB360DEMANGLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "gamemanagerdemangler.h"
#include "fesl/internal/gamemanager/gamemanagerdemangler.h"

#include <xtl.h>        // winsockx.h needs the Xbox 360 system headers first.
#include <winsockx.h>

struct HostentT;

/// One entry of DirtySock's name remap table (SocketInfo / NetConnControl 'xnam'; dirtynetxenon.c's own type, which
/// DirtySock keeps private): host names matching strDnsName resolve to uRemap, or through an XLSP query for strRemap
/// while uRemap is zero.
struct SocketNameMapT
{
    char strDnsName[64];
    char strRemap[32];
    unsigned int uRemap;
    unsigned short uSrcPort;
    unsigned short uDstPort;
};

namespace Fesl {

class Address;
class Xb360Session;

/// Demangling session of the Xbox 360: the local user index, the peer's address (in_addr and XNADDR), the Xbox connect
/// progress flags and the Xbox 360 session or host lookup in use.
struct Xb360DemanglerSession : public DemanglerSession
{
    int mUserIndex;
    in_addr mInAddr;
    XNADDR mXnAddr;
    bool mStartXboxConnect;
    bool mWaitForXboxConnect;
    Xb360Session *mXb360Session;
    HostentT *mHostLookup;

    Xb360DemanglerSession();

    virtual ~Xb360DemanglerSession();
};

/// Game manager demangler of the Xbox 360: resolves a peer's address from its XUID, session id (SID), XLSP, XNADDR or
/// Xbox 360 session, one DemangleXxx function per kind.
class Xb360GameManagerDemangler : public GameManagerDemangler
{
public:
    Xb360GameManagerDemangler();

    virtual ~Xb360GameManagerDemangler();

    virtual int StartDemangling(GameManagerDemangler::DemangleArguments *args);

    virtual void Idle(unsigned long curMillis);

    void OnJoinSession(int err);

protected:
    int DemangleXuid(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session);

    int DemangleSID(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session);

    int DemangleXLSP(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session);

    int DemangleXnaddr(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session);

    int DemangleXb360Session(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle, Xb360Session *xb360session, bool usesPresence);

    virtual DemanglerSession *CreateSession();
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_XB360DEMANGLER_H
