// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TelemetryManagerImpl: the telemetry manager's implementation (telemetrymanager.cpp).

#ifndef FESL_INTERNAL_TELEMETRYMANAGERIMPL_H
#define FESL_INTERNAL_TELEMETRYMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "idler.h"
#include "telemetryapi.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/telemetrymanager.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// The telemetry manager (28 bytes): a TelemetryApi module that the connection subsystem connects once the account
/// service gives a telemetry token; logs events (LogEvent, Int/Float forms) and the console's hardware settings.
class TelemetryManagerImpl : public TelemetryManager, private Idler, public HeapStore, private ConnSubSystemListener
{
    TelemetryApiRefT *mTelemetryRef;
    ConnSubSystemState mSubSystemState;
    int mSubSystemError;
    TelemetryPermissionType mPermissionType;

public:
    TelemetryManagerImpl(ServiceHubImpl *serviceHub);
    virtual ~TelemetryManagerImpl();
    virtual void Idle(unsigned long curMill);
    virtual void Enable(bool enable);
    virtual TelemetryPermissionType GetPermissionType() const;
    virtual int LogEvent(unsigned int module, unsigned int group, const char *telemetryEvent);
    int LogIntEvent(unsigned int module, unsigned int group, int telemetryEvent);
    int LogFloatEvent(unsigned int module, unsigned int group, float telemetryEvent);
    virtual void OnSubSystemInit();
    virtual void OnSubSystemConnect();
    virtual void OnSubSystemDisconnect();
    virtual ConnSubSystemState GetSubSystemState();
    virtual ConnSubSystemState GetLANSubSystemState();
    virtual int GetSubSystemError();
    virtual int GetLANSubSystemError();




    virtual void OnSubSystemSwitchActiveUserIndex(int index) {}  // 0x83270378
    virtual void OnSubSystemXb360SigninChanged() {}  // 0x832703A0
    virtual void OnSubSystemLANConnect() {}  // 0x832703C0
    virtual void OnSubSystemDestroy() {}  // 0x832703E0
    virtual void OnSubSystemConnIdle(unsigned long curMillis) {}  // 0x83270400

    void OnGetTelemetryToken(Transaction *fn, void *);

    void LogInitialHardwareHooks();

    void LogConnectedHardwareHooks();

private:
    const char *GetNATString(GameBrowserFirewallType type);

    const char *GetOSVersion();

    float GetFreeHardDriveSpace();

    bool UsingWireless();

    bool IsStaticIP();

    const char *GetEthernetSpeedString();

    bool IsFullDuplex();

    bool IsPPPoE();

    int GetMTU();

    bool UsingProxyServer();

    bool IsWideScreen();

    const char *GetConsoleResolution();

    const char *GetConsoleAudioSetting();

    const char *GetConsoleLanguage();

    void Log360FamilySettings();
};

} // namespace Fesl

#endif // FESL_INTERNAL_TELEMETRYMANAGERIMPL_H
