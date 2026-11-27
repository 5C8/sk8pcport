// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MonitorManager and MonitoredVariable: game variables watched (and optionally written) from the
/// Juice server.

#ifndef MONITORING_JUICEMONITORING_H
#define MONITORING_JUICEMONITORING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class MonitoredVariable;

/// Singleton processor for the server's variable monitor: registers MonitoredVariables with the
/// server, sends their values, and handles the server's enable, disable, refresh, modify and
/// refresh-frame commands for them.
class MonitorManager : public Processor
{
public:
    static MonitorManager *(*Activate)();
private:
    static const int kMaxVariables = 50;
    int mNextVariable;
    MonitoredVariable *mMonitoredVariables[kMaxVariables];

public:
    static MonitorManager *InstanceFunction();

    void Register(MonitoredVariable *variable, const char *name, int type, int frame, bool writeable);

    int GetInt();

    float GetFloat();

    const char *GetString();

    void SendInt(MonitoredVariable *variable, int val);

    void SendFloat(MonitoredVariable *variable, float val);

    void SendString(MonitoredVariable *variable, const char *val);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

private:
    MonitorManager();

    virtual ~MonitorManager()
    {
    }
};

/// A game variable registered with the MonitorManager: its address, whether the server has it
/// enabled and the frame interval it is refreshed at; derived classes send (RefreshValue) and
/// write (ModifyValue) the value for their type.
class MonitoredVariable
{
    friend class MonitorManager;

protected:
    void *mRawAddress;
    bool mEnabled;
private:
    int mFrame;

public:
    MonitoredVariable(void *address, int frame);

    virtual ~MonitoredVariable()
    {
    }

protected:
    virtual void RefreshValue() = 0;

    virtual void ModifyValue() = 0;

private:
    void ModifyFrame();
};

} // namespace Juice

#endif // MONITORING_JUICEMONITORING_H
