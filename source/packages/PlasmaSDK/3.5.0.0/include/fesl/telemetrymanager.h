// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TelemetryManager: interface of PlasmaSDK's telemetry manager, and the TelemetryHelperLog* functions.

#ifndef FESL_TELEMETRYMANAGER_H
#define FESL_TELEMETRYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "manager.h"

namespace Fesl {

class ServiceHubImpl;

/// Whether the user allows telemetry.
enum TelemetryPermissionType
{
    TELEMETRY_PERMISSION_NEVER = 0,
    TELEMETRY_PERMISSION_ALWAYS = 1,
    TELEMETRY_PERMISSION_OPT_OUT = 2,
};

/// Interface of the telemetry manager (4 bytes, vtable only): LogEvent sends a telemetry event of a module and
/// group, Enable switches telemetry on or off and GetPermissionType says whether the user allows it
/// (TelemetryPermissionType).
class TelemetryManager : public Manager
{
public:
    virtual int LogEvent(unsigned int, unsigned int, const char *) = 0;

    virtual void Enable(bool) = 0;

    virtual TelemetryPermissionType GetPermissionType() const = 0;
};

Manager *CreateTelemetryManager(ServiceHubImpl *serviceHubImpl);

int TelemetryHelperLogEvent(unsigned int module, unsigned int group, const char *telemetryEvent);

int TelemetryHelperLogIntEvent(unsigned int module, unsigned int group, int telemetryEvent);

int TelemetryHelperLogFloatEvent(unsigned int module, unsigned int group, float telemetryEvent);

} // namespace Fesl

#endif // FESL_TELEMETRYMANAGER_H
