// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Scripting::JuiceUtilScripting: the "Utility" script commands of the game.

#ifndef JUICE_JUICEUTILSCRIPTING_H
#define JUICE_JUICEUTILSCRIPTING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scripting/juicescripting.h"

namespace Juice {
namespace Scripting {

/// The script commands of the "Utility" namespace (GetNamespaceName): write a message to the TTY (up to 1000 characters) or
/// to a file (returns the number of bytes written, capped at 1000), enable or disable every TTY channel that is off by
/// default, and enable or disable the Juice and Anim TTY channels. AutoRegister registers each command with ICommands under
/// its name and a help text of its arguments.
class JuiceUtilScripting : public ICommands
{
public:
    JuiceUtilScripting();

    virtual ~JuiceUtilScripting();

    const int WriteToTTY(VarArgs &args);

    const int WriteToFile(VarArgs &args);

    const int EnableAllTTYChannels(VarArgs &args);

    const int DisableAllTTYChannels(VarArgs &args);

    const int EnableJuiceTTYChannel(VarArgs &args);

    const int DisableJuiceTTYChannel(VarArgs &args);

    const int DisableAnimTTYChannel(VarArgs &args);

protected:
    virtual void AutoRegister() const;

    virtual const char *GetNamespaceName() const;
};

} // namespace Scripting
} // namespace Juice

#endif // JUICE_JUICEUTILSCRIPTING_H
