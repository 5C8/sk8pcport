// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::INetwork: the network the game simulation sends and receives its commands through.

#ifndef INTERFACES_INETWORK_H
#define INTERFACES_INETWORK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Command/Command.h"
#include "EASTL/fixed_vector.h"
#include "util/menu/menuitem/vector.h"
namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// The network of the game simulation (JuiceXNet, Net::DevNetwork): commands sent and received per simulation
/// frame, sync and catch-up state.
class INetwork
{
public:
    // 0x82CC16D8
    virtual ~INetwork()
    {
    }

    virtual void Update() = 0;

    // 0x82CC16F0
    virtual void Input(Input::InputSK8 *input)
    {
    }

    virtual bool SendCommands(unsigned int, const eastl::fixed_vector<Command,10,1,eastl::allocator> &) = 0;

    virtual bool GetCommands(unsigned int, eastl::fixed_vector<Command,10,1,eastl::allocator> &, bool) = 0;

    virtual void OnSimulate(unsigned int) = 0;

    virtual bool HasUpdate() const = 0;

    virtual bool IsInSync() const = 0;

    virtual void OnReset() = 0;

    // 0x82CC16F8
    virtual bool ShouldCatchup() const
    {
        return false;
    }
};

} // namespace Sk8

#endif // INTERFACES_INETWORK_H
