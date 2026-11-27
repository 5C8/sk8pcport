// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RemoteProcedureManager: runs the Juice server's remote procedure calls (script commands) in the game.

#ifndef SCRIPTING_JUICERPCMANAGER_H
#define SCRIPTING_JUICERPCMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor for the server's RPC messages: invokes the registered script commands
/// (Scripting::ICommands), keeps the async events scripts register and trigger, and forwards the
/// script button delta to JuicePad.
class RemoteProcedureManager : public Processor
{
public:
    static RemoteProcedureManager *Instance();

    virtual void Initialize(cJuiceCom *communicator);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

    virtual void RegisterAsyncEvent(char *eventName, char *eventScript);

    virtual void UnregisterAsyncEvent(char *eventName);

    virtual void TriggerAsyncEvent(char *eventName, char *eventParam);

    virtual void SetScriptButtonDelta(int delta);

    virtual void StopScriptButtonDelta();

private:
    RemoteProcedureManager();

    virtual ~RemoteProcedureManager()
    {
    }
};

} // namespace Juice

#endif // SCRIPTING_JUICERPCMANAGER_H
