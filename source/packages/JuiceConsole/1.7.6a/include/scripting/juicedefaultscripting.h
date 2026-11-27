// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The default scripting commands Juice scripts call: the game pad RPCs (namespaces Ctrl and Ctrl2)
/// and the general console commands (namespace Juice).

#ifndef SCRIPTING_JUICEDEFAULTSCRIPTING_H
#define SCRIPTING_JUICEDEFAULTSCRIPTING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicescripting.h"

namespace Juice {
namespace Scripting {

/// RPC namespace "Ctrl": presses the script buttons of the JuicePad (value and duration from the
/// script) and drives JuiceMonkey.
class Controller : public IController
{
public:
    Controller();

    void RegisterRPCs();

    virtual const char *GetNamespaceName() const;

    virtual const int DpadUp(VarArgs &args);

    virtual const int DpadDown(VarArgs &args);

    virtual const int DpadLeft(VarArgs &args);

    virtual const int DpadRight(VarArgs &args);

    virtual const int LeftAnalog(VarArgs &args);

    virtual const int RightAnalog(VarArgs &args);

    virtual const int Button1(VarArgs &args);

    virtual const int Button2(VarArgs &args);

    virtual const int Button3(VarArgs &args);

    virtual const int Button4(VarArgs &args);

    virtual const int ButtonL1(VarArgs &args);

    virtual const int ButtonR1(VarArgs &args);

    virtual const int ButtonL2(VarArgs &args);

    virtual const int ButtonR2(VarArgs &args);

    virtual const int ButtonL3(VarArgs &args);

    virtual const int ButtonR3(VarArgs &args);

    virtual const int ButtonStart(VarArgs &args);

    virtual const int ButtonSelect(VarArgs &args);

    virtual const int JuiceButtonPress(VarArgs &args);

    virtual const int LeftAnalogUpDown(VarArgs &args);

    virtual const int LeftAnalogLeftRight(VarArgs &args);

    virtual const int RightAnalogUpDown(VarArgs &args);

    virtual const int RightAnalogLeftRight(VarArgs &args);

    const int JuiceMonkey(VarArgs &args);
};

/// RPC namespace "Ctrl2": the same game pad commands for any pad: sets the buttons of the JuicePad
/// game pad the script names (integer value, duration, pad number).
class Controller2 : public IController
{
public:
    Controller2();

    void RegisterRPCs();

    virtual const char *GetNamespaceName() const;

    virtual const int DpadUp(VarArgs &args);

    virtual const int DpadDown(VarArgs &args);

    virtual const int DpadLeft(VarArgs &args);

    virtual const int DpadRight(VarArgs &args);

    virtual const int LeftAnalog(VarArgs &args);

    virtual const int RightAnalog(VarArgs &args);

    virtual const int Button1(VarArgs &args);

    virtual const int Button2(VarArgs &args);

    virtual const int Button3(VarArgs &args);

    virtual const int Button4(VarArgs &args);

    virtual const int ButtonL1(VarArgs &args);

    virtual const int ButtonR1(VarArgs &args);

    virtual const int ButtonL2(VarArgs &args);

    virtual const int ButtonR2(VarArgs &args);

    virtual const int ButtonL3(VarArgs &args);

    virtual const int ButtonR3(VarArgs &args);

    virtual const int ButtonStart(VarArgs &args);

    virtual const int ButtonSelect(VarArgs &args);

    virtual const int JuiceButtonPress(VarArgs &args);

    virtual const int LeftAnalogUpDown(VarArgs &args);

    virtual const int LeftAnalogLeftRight(VarArgs &args);

    virtual const int RightAnalogUpDown(VarArgs &args);

    virtual const int RightAnalogLeftRight(VarArgs &args);
};

/// RPC namespace "Juice": general console commands (screen name, debug IP, script button delta,
/// automation reboot options, channel levels, heart beat rate).
///
/// Restored from the PDB (the generator never emitted it). The original declared it in
/// juicedefaultscripting.cpp, which JuiceConsole's unity build compiled before
/// JuiceRPCManager.cpp (the file that has the instance); declared here so both files see it.
class Commands : public ICommands
{
public:
    Commands();
    void RegisterRPCs();
    virtual const char *GetNamespaceName() const;
    const int SetLevel(VarArgs &args);
    const char *GetScreenName(VarArgs &);
    const char *GetXboxDebugIP(VarArgs &);
    const int SetScriptButtonDelta(VarArgs &args);
    const int StopScriptButtonDelta(VarArgs &);
    const int EnableAutomationCrashReboot(VarArgs &);
    const int DisableAutomationCrashReboot(VarArgs &);
    const int EnableAutomationDisconnectReboot(VarArgs &);
    const int DisableAutomationDisconnectReboot(VarArgs &);
    const int SetHeartBeatRate(VarArgs &args);
    const int GetHeartBeatRate(VarArgs &);
};

} // namespace Scripting
} // namespace Juice

#endif // SCRIPTING_JUICEDEFAULTSCRIPTING_H
