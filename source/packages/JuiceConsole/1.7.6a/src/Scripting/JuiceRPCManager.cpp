// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RemoteProcedureManager: the Juice manager for remote procedure calls. Registers the default
/// script commands (Ctrl, Ctrl2, Juice) with the server and runs the calls it sends.

#include "juicecore/juicecom.h"
#include "juicecore/juicepad.h"
#include "scripting/juicerpcmanager.h"
#include "scripting/juicescripting.h"
#include "scripting/juicedefaultscripting.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

/**
  \brief Registers the manager in JuiceMgrAccess.
*/
// 0x837061B0
RemoteProcedureManager::RemoteProcedureManager()
{
    JuiceMgrAccess::pJuiceRPCMgr = this;
}

/**
  \brief Returns the RPC manager, constructing it on first use.
*/
// 0x83706200
RemoteProcedureManager *RemoteProcedureManager::Instance()
{
    static RemoteProcedureManager remoteProcedureManagerInstance;

    return &remoteProcedureManagerInstance;
}

/**
  \brief Takes the communicator, tells the server RPCs are coming (RPC_INIT) and registers the
         default script commands: the Ctrl, Juice and Ctrl2 namespaces.
  \param communicator  The Juice communicator.
*/
// 0x83706270
void RemoteProcedureManager::Initialize(cJuiceCom *communicator)
{
    // Unlike the other managers this one neither calls Processor::Initialize nor Sends: RPC_INIT
    // and the registrations below (ICommands::SendMethod does not Send either) stay in the send
    // buffer for the communicator's next send.
    mCom = communicator;
    mCom->NewMsg(RPC_INIT);
    mCom->EndMsg();

    // The command namespaces are constructed on the first call, after RPC_INIT.
    static Scripting::Controller defaultController;
    static Scripting::Commands defaultCommands;
    static Scripting::Controller2 juicepad2;

    defaultController.RegisterRPCs();
    defaultCommands.RegisterRPCs();
    juicepad2.RegisterRPCs();
}

/**
  \brief Handles a message from the server: RPC_EXECUTE runs a script command.
  \param message  A Command of the RPC block.
*/
// 0x837063C8
void RemoteProcedureManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case RPC_EXECUTE:
            Scripting::ICommands::InvokeCommand();
            break;

        default:
            // 55 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(55, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Remote Procedure Manager.");
            break;
    }
}

/**
  \brief Does nothing.
*/
// 0x83706430
void RemoteProcedureManager::Update()
{
}

/**
  \brief Does nothing.
*/
// 0x83706438
void RemoteProcedureManager::Disable()
{
}

/**
  \brief Registers an async event with the server: when the game triggers it, the server runs
         the script.
  \param eventName    The event.
  \param eventScript  The script the server runs for it.
*/
// 0x83706440
void RemoteProcedureManager::RegisterAsyncEvent(char *eventName, char *eventScript)
{
    Scripting::ICommands::RegisterAsyncEvent(eventName, eventScript);
}

/**
  \brief Unregisters an async event from the server.
  \param eventName  The event.
*/
// 0x83706478
void RemoteProcedureManager::UnregisterAsyncEvent(char *eventName)
{
    Scripting::ICommands::UnregisterAsyncEvent(eventName);
}

/**
  \brief Triggers an async event: sends it to the server.
  \param eventName   The event.
  \param eventParam  Its parameters.
*/
// 0x837064A8
void RemoteProcedureManager::TriggerAsyncEvent(char *eventName, char *eventParam)
{
    Scripting::ICommands::SendAsyncEvent(eventName, eventParam);
}

/**
  \brief Sets the JuicePad script button delta.
  \param delta  The delta in ms.
*/
// 0x837064E0
void RemoteProcedureManager::SetScriptButtonDelta(int delta)
{
    JuicePad::Instance()->SetScriptButtonDelta(delta);
}

/**
  \brief Stops the JuicePad script button delta.
*/
// 0x83706520
void RemoteProcedureManager::StopScriptButtonDelta()
{
    JuicePad::Instance()->StopScriptButtonDelta();
}

} // namespace Juice
