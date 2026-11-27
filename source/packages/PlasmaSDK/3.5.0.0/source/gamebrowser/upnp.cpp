// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::UpnpFirewallDetector: UPnP firewall detection, which the Xenon build does not support (stubs).

#include "fesl/debug.h"
#include "fesl/internal/gamebrowser/upnpimpl.h"

namespace Fesl {

/**
  \brief Creates the detector. UPnP is not supported on Xenon: this only fails a Fesl verify, and
         the firewall type stays FIREWALL_TYPE_UNKNOWN.
*/
// 0x832C78F8
UpnpFirewallDetector::UpnpFirewallDetector()
    : mUpnpRef(NULL),
      mOpenFirewallPortFinished(false),
      mDeviceDescribed(false),
      mFirewallType(FIREWALL_TYPE_UNKNOWN)
{
    // The UPnP implementation (DirtySock ProtoUpnp) is compiled out of the Xenon build, so
    // mUpnpRef is never created.
    FESL_VERIFY(false && "Error: UpnpFirewallDetector is not supported on Xenon!");
}

/**
  \brief Destroys the detector (nothing to release on Xenon).
*/
// 0x832C79B0
UpnpFirewallDetector::~UpnpFirewallDetector()
{
}

/**
  \brief Would open a port in the firewall through UPnP; not supported on Xenon.
  \param port       The port to open.
  \param timeoutMS  How long the attempt may take.
  \return           Always false.
*/
// 0x832C79D0
bool UpnpFirewallDetector::OpenFirewallPort(int port, unsigned long timeoutMS)
{
    return false;
}

// 0x832C7A08
GameBrowserFirewallType UpnpFirewallDetector::GetFirewallType() const
{
    return mFirewallType;
}

/**
  \brief Would advance a pending UPnP request; nothing to do on Xenon.
  \param curMillis  The current time in milliseconds.
*/
// 0x832C7A38
void UpnpFirewallDetector::Idle(unsigned long curMillis)
{
}

} // namespace Fesl
