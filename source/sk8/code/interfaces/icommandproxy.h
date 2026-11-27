// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ICommandProxy: the interface of the objects that receive and run commands for another one.

#ifndef INTERFACES_ICOMMANDPROXY_H
#define INTERFACES_ICOMMANDPROXY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class Command;

/// A command proxy (GhostProxy, RecordedGameProxy): ticked every frame, it runs the commands passed
/// to DoCommand.
class ICommandProxy
{
public:
    // 0x82A5F378
    virtual ~ICommandProxy()
    {
    }

    virtual void Tick() = 0;

    virtual void DoCommand(const Command &) = 0;
};

} // namespace Sk8

#endif // INTERFACES_ICOMMANDPROXY_H
