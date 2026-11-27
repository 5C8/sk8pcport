// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PadConfigManager: the Juice processor for the server's pad tools (pad monkey, auto-script,
/// front-end navigation recording).

#ifndef JUICEPAD_JUICEPADCONFIGMANAGER_H
#define JUICEPAD_JUICEPADCONFIGMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

/// Singleton processor that applies the server's pad monkey settings to JuiceMonkey, and, while the
/// server has them switched on, sends auto-script commands and front-end navigation button
/// presses back to the server.
class PadConfigManager : public Processor
{
public:
    static PadConfigManager *(*Activate)();
private:
    bool mAutoScriptEnabled;
    bool mFeNavRecordEnabled;

public:
    static PadConfigManager *InstanceFunction();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Disable();

    virtual void SendAutoScriptCommand(int command);

    virtual void SendFeNavButtons(tJuicePad *maxValues);

    virtual bool IsFeNavRecording();

    void ActivateAutoScript(bool flag);

    void ActivateFeRecord(bool flag);

private:
    PadConfigManager();

    virtual ~PadConfigManager()
    {
    }
};

} // namespace Juice

#endif // JUICEPAD_JUICEPADCONFIGMANAGER_H
