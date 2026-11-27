// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MonitorManager and MonitoredVariable: Juice's variable monitor. Game variables registered here
/// are shown on the server, which can enable, refresh and modify them; a variable's address is its
/// id in the messages.

#include "juicecore/juicecom.h"
#include "juicecore/juicemsgreader.h"
#include "juicecore/juicemsgwriter.h"
#include "monitoring/juicemonitoring.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

MonitorManager *(*MonitorManager::Activate)() = MonitorManager::InstanceFunction;

/**
  \brief Returns the monitor manager, constructing it on first use.
*/
// 0x8370B2D0
MonitorManager *MonitorManager::InstanceFunction()
{
    static MonitorManager monitoringManagerInstance;

    return &monitoringManagerInstance;
}

/**
  \brief Adds a variable to the monitor and, while the monitor is enabled, announces it to the
         server (MONITORING_VARIABLE). The table is not bounds checked against kMaxVariables.
  \param variable   The variable (its address is its id).
  \param name       Name shown on the server.
  \param type       Value type, sent as a char.
  \param frame      Refresh interval in frames.
  \param writeable  Whether the server may modify it.
*/
// 0x8370B340
void MonitorManager::Register(MonitoredVariable *variable, const char *name, int type, int frame, bool writeable)
{
    mMonitoredVariables[mNextVariable++] = variable;

    if (mEnabled)
    {
        mCom->NewMsg(MONITORING_VARIABLE);
        mCom->PutInt(reinterpret_cast<int>(variable));
        mCom->PutString(name);
        mCom->PutChar(static_cast<char>(type));
        mCom->PutInt(frame);
        mCom->PutChar(writeable);
        mCom->EndMsg();
    }
}

/**
  \brief Reads an int of the message being processed (for MonitoredVariable::ModifyValue).
  \return  The int.
*/
// 0x8370B428
int MonitorManager::GetInt()
{
    return mCom->GetInt();
}

/**
  \brief Reads a float of the message being processed (for MonitoredVariable::ModifyValue).
  \return  The float.
*/
// 0x8370B458
float MonitorManager::GetFloat()
{
    return mCom->GetFloat();
}

/**
  \brief Reads a string of the message being processed (for MonitoredVariable::ModifyValue).
  \return  The string.
*/
// 0x8370B488
const char *MonitorManager::GetString()
{
    return mCom->GetString();
}

/**
  \brief Queues an int value of a variable for the server (MONITORING_UPDATE).
  \param variable  The variable.
  \param val       Its value.
*/
// 0x8370B4B8
void MonitorManager::SendInt(MonitoredVariable *variable, int val)
{
    mCom->NewMsg(MONITORING_UPDATE);
    mCom->PutInt(reinterpret_cast<int>(variable));
    mCom->PutInt(val);
    mCom->EndMsg();
}

/**
  \brief Queues a float value of a variable for the server (MONITORING_UPDATE).
  \param variable  The variable.
  \param val       Its value.
*/
// 0x8370B520
void MonitorManager::SendFloat(MonitoredVariable *variable, float val)
{
    mCom->NewMsg(MONITORING_UPDATE);
    mCom->PutInt(reinterpret_cast<int>(variable));
    mCom->PutFloat(val);
    mCom->EndMsg();
}

/**
  \brief Queues a string value of a variable for the server (MONITORING_UPDATE).
  \param variable  The variable.
  \param val       Its value.
*/
// 0x8370B588
void MonitorManager::SendString(MonitoredVariable *variable, const char *val)
{
    mCom->NewMsg(MONITORING_UPDATE);
    mCom->PutInt(reinterpret_cast<int>(variable));
    mCom->PutString(val);
    mCom->EndMsg();
}

/**
  \brief Handles a message from the server. Each command starts with the id (address) of the
         variable it applies to: MONITORING_ENABLE / MONITORING_DISABLE switch it, MONITORING_REFRESH
         makes it send its value, MONITORING_MODIFY_VALUE and MONITORING_MODIFY_FRAME read a new
         value or refresh interval from the rest of the message.
  \param message  A Command of the monitoring block.
*/
// 0x8370B5F0
void MonitorManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case MONITORING_ENABLE:
            reinterpret_cast<MonitoredVariable *>(mCom->GetInt())->mEnabled = true;
            break;

        case MONITORING_DISABLE:
            reinterpret_cast<MonitoredVariable *>(mCom->GetInt())->mEnabled = false;
            break;

        case MONITORING_REFRESH:
            reinterpret_cast<MonitoredVariable *>(mCom->GetInt())->RefreshValue();
            break;

        case MONITORING_MODIFY_VALUE:
            reinterpret_cast<MonitoredVariable *>(mCom->GetInt())->ModifyValue();
            break;

        case MONITORING_MODIFY_FRAME:
            reinterpret_cast<MonitoredVariable *>(mCom->GetInt())->ModifyFrame();
            break;

        default:
            // 137 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(137, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Monitor Manager.");
            break;
    }
}

/**
  \brief Does nothing (the variables send their own values).
*/
// 0x8370B738
void MonitorManager::Update()
{
}

/**
  \brief Does nothing.
*/
// 0x8370B740
void MonitorManager::Disable()
{
}

/**
  \brief Starts with an empty variable table and registers itself in JuiceMgrAccess.
*/
// 0x8370B748
MonitorManager::MonitorManager()
: mNextVariable(0)
{
    for (int i = 0; i < kMaxVariables; ++i)
        mMonitoredVariables[i] = NULL;

    JuiceMgrAccess::pJuiceMonitorMgr = this;
}

/**
  \brief Creates an enabled monitored variable.
  \param address  Address of the game variable.
  \param frame    Refresh interval in frames.
*/
// 0x8370B7E0
MonitoredVariable::MonitoredVariable(void *address, int frame)
: mRawAddress(address),
  mEnabled(true),
  mFrame(frame)
{
}

/**
  \brief Reads the new refresh interval from the message being processed.
*/
// 0x8370B828
void MonitoredVariable::ModifyFrame()
{
    mFrame = MonitorManager::InstanceFunction()->GetInt();
}

} // namespace Juice
