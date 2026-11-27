// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::UpnpFirewallDetector: the game browser's UPnP firewall detector (not supported on Xenon).

#ifndef FESL_INTERNAL_GAMEBROWSER_UPNPIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_UPNPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/theaterservice.h"

// DirtySock's UPnP module state (protoupnp.h, not part of the Xenon build).
typedef struct ProtoUpnpRefT ProtoUpnpRefT;

namespace Fesl {

/// Detects the firewall type and opens firewall ports through UPnP; on Xenon only stubs (the
/// constructor fails a Fesl verify).
class UpnpFirewallDetector : public HeapStore
{
public:
    static const unsigned int UPNP_DEFAULT_TIMEOUT_MS = 4000;
private:
    static UpnpFirewallDetector *mSingleton;
    ProtoUpnpRefT *mUpnpRef;
    unsigned long mTimeoutTimeMS;
    bool mOpenFirewallPortFinished;
    bool mDeviceDescribed;
    GameBrowserFirewallType mFirewallType;

public:
    UpnpFirewallDetector();

    ~UpnpFirewallDetector();

    void Idle(unsigned long curMillis);

    bool OpenFirewallPort(int port, unsigned long timeoutMS);

    bool IsOpenFirewallPortFinished() const
    {
        return mOpenFirewallPortFinished;
    }

    GameBrowserFirewallType GetFirewallType() const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_UPNPIMPL_H
