// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ICommandReceiver: interface of the objects that commands are sent to.

#ifndef INTERFACES_ICOMMANDRECEIVER_H
#define INTERFACES_ICOMMANDRECEIVER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class Command;

/// Receiver of commands (Sk8::Command): the command system delivers each command to the receiver whose
/// GetReceiverID matches the command's receiver (the SkaterManager, the game input, ...).
class ICommandReceiver
{
public:
    // 0x82A3A618
    virtual ~ICommandReceiver()
    {
    }

    virtual void OnCommand(const Command &command) = 0;

    virtual unsigned int GetReceiverID() const = 0;
};

} // namespace Sk8

#endif // INTERFACES_ICOMMANDRECEIVER_H
